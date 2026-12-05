#include "ClockEngine.h"
#include "SwingProfiles.h"
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <cstring>
#include <deque>
#include <thread>

#if JUCE_MAC
 #include <mach/mach_time.h>
 #pragma clang diagnostic ignored "-Wdeprecated-declarations" // MIDIPacketList API: deprecated, still fully supported
#elif JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #include <mmsystem.h>
 #pragma comment (lib, "winmm.lib")
#endif

namespace
{
    constexpr int64_t kMs                  = 1'000'000;
    constexpr int64_t kLookaheadNs         = 10 * kMs;   // how far ahead ticks are handed to the output
    constexpr int64_t kStaleNs             = 300 * kMs;  // no processBlock for this long = stopped
    constexpr int64_t kHostTimeToleranceNs = 200 * kMs;  // sanity window for host-supplied timestamps
    constexpr double  kRelocateMs          = 30.0;       // timeline jump bigger than this = locate/loop
    constexpr double  kPllAlpha            = 0.05;       // phase smoothing of the host timeline
    constexpr double  kShiftSlew           = 0.15;       // ms of shift change per ms of real time

   #if JUCE_MAC
    const mach_timebase_info_data_t& timebase()
    {
        static const mach_timebase_info_data_t tb = [] { mach_timebase_info_data_t t {}; mach_timebase_info (&t); return t; }();
        return tb;
    }
    int64_t  machToNs (uint64_t m) { return (int64_t) ((__uint128_t) m * timebase().numer / timebase().denom); }
    uint64_t nsToMach (int64_t ns) { return ns <= 0 ? 0 : (uint64_t) ((__uint128_t) ns * timebase().denom / timebase().numer); }
    int64_t  nowNs() { return machToNs (mach_absolute_time()); }
   #else
    int64_t nowNs()
    {
        static const double nsPerTick = 1.0e9 / (double) juce::Time::getHighResolutionTicksPerSecond();
        return (int64_t) ((double) juce::Time::getHighResolutionTicks() * nsPerTick);
    }
   #endif

    std::atomic<int> instanceCounter { 0 };
}

double ClockEngine::mulFor (int index) noexcept
{
    static constexpr double m[] { 0.5, 1.0, 2.0, 4.0 };
    return m[juce::jlimit (0, 3, index)];
}

#if ! JUCE_MAC
//==============================================================================
// Releases queued MIDI messages at their exact time (no timestamped MIDI API on Windows).
class ClockEngine::Dispatcher : public juce::Thread
{
public:
    explicit Dispatcher (ClockEngine& e) : juce::Thread ("TimeBender MIDI out"), owner (e)
    {
        startThread (juce::Thread::Priority::highest);
    }
    ~Dispatcher() override { stopThread (1000); }

    void push (const uint8_t* data, int size, int64_t t)
    {
        {
            const juce::ScopedLock sl (lock);
            Event ev;
            ev.t = t;
            ev.size = juce::jmin (size, 3);
            std::memcpy (ev.data, data, (size_t) ev.size);
            auto it = std::upper_bound (queue.begin(), queue.end(), t, [] (int64_t v, const Event& x) { return v < x.t; });
            queue.insert (it, ev);
        }
        notify();
    }

    void clear() { const juce::ScopedLock sl (lock); queue.clear(); }

    void run() override
    {
        while (! threadShouldExit())
        {
            int64_t next = -1;
            {
                const juce::ScopedLock sl (lock);
                if (! queue.empty())
                    next = queue.front().t;
            }

            if (next < 0) { wait (5); continue; }

            const int64_t ahead = next - nowNs();
            if (ahead > 2 * kMs)
            {
                wait ((int) ((ahead - 1'500'000) / kMs)); // coarse sleep, woken early by push()
                continue;
            }

            while (nowNs() < next && ! threadShouldExit())
                std::this_thread::yield();               // fine landing

            const juce::ScopedLock sl (lock);
            const auto now = nowNs();
            while (! queue.empty() && queue.front().t <= now)
            {
                owner.sendNow (queue.front().data, queue.front().size);
                queue.pop_front();
            }
        }
    }

private:
    struct Event { int64_t t = 0; uint8_t data[3] {}; int size = 0; };
    ClockEngine& owner;
    juce::CriticalSection lock;
    std::deque<Event> queue;
};

void ClockEngine::sendNow (const uint8_t* data, int size)
{
    const juce::ScopedLock sl (midiLock);
    if (output != nullptr)
        output->sendMessageNow (juce::MidiMessage (data, size));
}
#endif

//==============================================================================
ClockEngine::ClockEngine (Params p) : juce::Thread ("TimeBender clock"), params (p)
{
    virtualName = "TimeBender " + juce::String (++instanceCounter);

   #if JUCE_MAC
    MIDIClientCreate (CFSTR ("TimeBender"), nullptr, nullptr, &client);
    if (client != 0)
        MIDIOutputPortCreate (client, CFSTR ("TimeBender Out"), &outPort);
   #else
    #if JUCE_WINDOWS
     timeBeginPeriod (1); // 1 ms scheduler granularity for the dispatcher
    #endif
    dispatcher = std::make_unique<Dispatcher> (*this);
   #endif

    startThread (juce::Thread::Priority::highest);
    startTimer (1000);
}

ClockEngine::~ClockEngine()
{
    stopTimer();
    stopThread (1000);

    if (running)
    {
        flush();
       #if JUCE_MAC
        stopClock (nowNs(), params.transport->load() > 0.5f);
       #else
        if (params.transport->load() > 0.5f) { const uint8_t stop[] { 0xFC }; sendNow (stop, 1); }
        running = false;
       #endif
    }

   #if JUCE_MAC
    const juce::ScopedLock sl (midiLock);
    if (virtualSource != 0) MIDIEndpointDispose (virtualSource);
    if (outPort != 0)       MIDIPortDispose (outPort);
    if (client != 0)        MIDIClientDispose (client);
   #else
    dispatcher.reset();
    {
        const juce::ScopedLock sl (midiLock);
        output.reset();
    }
    #if JUCE_WINDOWS
     timeEndPeriod (1);
    #endif
   #endif
}

//==============================================================================
void ClockEngine::pushTransport (bool playing, double ppq, double bpm, uint64_t hostTimeNs) noexcept
{
    const auto now = nowNs();
    auto anchor = (int64_t) hostTimeNs;
    if (hostTimeNs == 0 || std::llabs (anchor - now) > kHostTimeToleranceNs)
        anchor = now;

    const auto s = snapSeq.load (std::memory_order_relaxed);
    snapSeq.store (s + 1, std::memory_order_relaxed);
    std::atomic_thread_fence (std::memory_order_release);
    snapPpq.store (ppq, std::memory_order_relaxed);
    snapBpm.store (bpm, std::memory_order_relaxed);
    snapNs.store (anchor, std::memory_order_relaxed);
    snapWall.store (now, std::memory_order_relaxed);
    snapPlaying.store (playing, std::memory_order_relaxed);
    snapSeq.store (s + 2, std::memory_order_release);
}

ClockEngine::Snapshot ClockEngine::readSnapshot() const noexcept
{
    for (;;)
    {
        const auto a = snapSeq.load (std::memory_order_acquire);
        if ((a & 1u) != 0)
            continue;

        Snapshot s {};
        s.ppq     = snapPpq.load (std::memory_order_relaxed);
        s.bpm     = snapBpm.load (std::memory_order_relaxed);
        s.ns      = snapNs.load (std::memory_order_relaxed);
        s.wallNs  = snapWall.load (std::memory_order_relaxed);
        s.playing = snapPlaying.load (std::memory_order_relaxed);
        std::atomic_thread_fence (std::memory_order_acquire);

        if (snapSeq.load (std::memory_order_relaxed) == a)
        {
            s.seq = a;
            return s;
        }
    }
}

//==============================================================================
void ClockEngine::run()
{
    while (! threadShouldExit())
    {
        service();
        wait (1);
    }
}

void ClockEngine::service()
{
    const auto now  = nowNs();
    const auto snap = readSnapshot();
    const bool active    = params.active->load() > 0.5f;
    const bool transport = params.transport->load() > 0.5f;
    const bool fresh     = snap.seq != 0 && (now - snap.wallNs) < kStaleNs;

    // Follow the host timeline with a phase-smoothing loop so block jitter never reaches the clock.
    if (snap.seq != lastSeq)
    {
        lastSeq = snap.seq;

        if (snap.playing && snap.bpm > 1.0)
        {
            if (! modelValid)
            {
                model = { snap.ns, snap.ppq, snap.bpm };
                modelValid = true;
            }
            else
            {
                const double predicted = model.ppqAt (snap.ns);
                const double err = snap.ppq - predicted;

                if (std::abs (err) * 60000.0 / snap.bpm > kRelocateMs)
                {
                    model = { snap.ns, snap.ppq, snap.bpm };
                    relocated = true;
                }
                else
                {
                    model = { snap.ns, predicted + kPllAlpha * err, snap.bpm };
                }
            }
        }
        else
        {
            modelValid = false;
        }
    }

    // Slew shift changes so turning the knob live never bursts or drops ticks.
    const double targetShift = (double) params.shiftMs->load();
    const double dtMs = lastServiceNs > 0 ? double (now - lastServiceNs) / double (kMs) : 0.0;
    lastServiceNs = now;

    if (! running)
        curShiftMs = targetShift;
    else
        curShiftMs += juce::jlimit (-dtMs * kShiftSlew, dtMs * kShiftSlew, targetShift - curShiftMs);

    const double wantTpq   = 24.0 * mulFor ((int) params.mul->load());
    const bool   shouldRun = active && fresh && snap.playing && modelValid;
    const bool   restart   = restartRequested.exchange (false);

    if (running && (! shouldRun || relocated || restart || wantTpq != tpq))
        stopClock (now, transport);

    relocated = false;

    if (! running && shouldRun)
    {
        tpq = wantTpq;
        startClock (now, transport);
    }

    if (running)
        scheduleTicks (now);

    stRunning.store (running);
    stBpm.store (snap.bpm);
    stShift.store (curShiftMs);
    stTpq.store ((int) tpq);
}

void ClockEngine::startClock (int64_t now, bool transport)
{
    const auto shiftNs = (int64_t) std::llround (curShiftMs * double (kMs));

    // Start on a grid line the receiving device can address with Song Position (its own 16ths).
    const double grid     = 0.25 / std::min (1.0, tpq / 24.0);
    const double earliest = model.ppqAt (now + 3 * kMs - shiftNs);
    const double startP   = std::ceil (earliest / grid - 1.0e-9) * grid;

    if (startP < 0.0)
        return; // host pre-roll: wait for bar 1

    const int profileIdx = (int) params.profile->load();
    activePairLen = swing::get (profileIdx).pairLen;
    activeRatio   = swing::ratioFor (profileIdx, params.shuffle->load() / 100.0);

    nextTick = (int64_t) std::llround (startP * tpq);
    const int64_t firstTick = model.timeAt (swing::warp (startP, activeRatio, activePairLen)) + shiftNs;

    if (transport)
    {
        const auto songPos = (int) std::llround (startP * 4.0 * tpq / 24.0);

        if (songPos == 0)
        {
            const uint8_t start[] { 0xFA };
            send (start, 1, std::max (now, firstTick - kMs));
        }
        else
        {
            const int sp = juce::jlimit (0, 16383, songPos);
            const uint8_t spp[]  { 0xF2, (uint8_t) (sp & 0x7F), (uint8_t) ((sp >> 7) & 0x7F) };
            const uint8_t cont[] { 0xFB };
            send (spp,  3, std::max (now, firstTick - 2 * kMs));
            send (cont, 1, std::max (now, firstTick - kMs));
        }
    }

    lastTickNs = std::max (now, firstTick - kMs);
    stTicks.store ((uint32_t) (nextTick % (int64_t) tpq));
    running = true;
}

void ClockEngine::stopClock (int64_t now, bool transport)
{
    flush();

    if (transport)
    {
        const uint8_t stop[] { 0xFC };
        send (stop, 1, now);
    }

    running = false;
}

void ClockEngine::scheduleTicks (int64_t now)
{
    const auto shiftNs = (int64_t) std::llround (curShiftMs * double (kMs));
    const int profileIdx = (int) params.profile->load();
    const double targetRatio   = swing::ratioFor (profileIdx, params.shuffle->load() / 100.0);
    const double targetPairLen = swing::get (profileIdx).pairLen;
    const uint8_t clockByte[] { 0xF8 };

    for (int guard = 0; guard < 256; ++guard)
    {
        const double p = double (nextTick) / tpq;

        // Only change swing on a pair boundary so ticks never move backwards in time.
        if (swing::onBoundary (p, activePairLen) && swing::onBoundary (p, targetPairLen))
        {
            activeRatio   = targetRatio;
            activePairLen = targetPairLen;
        }

        auto t = model.timeAt (swing::warp (p, activeRatio, activePairLen)) + shiftNs;
        if (t > now + kLookaheadNs)
            break;

        t = std::max ({ t, now, lastTickNs + 100'000 });
        send (clockByte, 1, t);
        lastTickNs = t;
        ++nextTick;
        stTicks.fetch_add (1, std::memory_order_relaxed);
    }
}

//==============================================================================
#if JUCE_MAC

void ClockEngine::send (const uint8_t* data, int size, int64_t timeNs)
{
    alignas (8) Byte buffer[128];
    auto* list   = reinterpret_cast<MIDIPacketList*> (buffer);
    auto* packet = MIDIPacketListInit (list);
    packet = MIDIPacketListAdd (list, sizeof (buffer), packet, nsToMach (timeNs), (ByteCount) size, data);
    if (packet == nullptr)
        return;

    const juce::ScopedLock sl (midiLock);
    if (useVirtual)
    {
        if (virtualSource != 0)
            MIDIReceived (virtualSource, list);
    }
    else if (dest != 0)
    {
        MIDISend (outPort, dest, list);
    }
}

void ClockEngine::flush()
{
    const juce::ScopedLock sl (midiLock);
    if (! useVirtual && dest != 0)
        MIDIFlushOutput (dest);
}

juce::Array<ClockEngine::Port> ClockEngine::listPorts()
{
    juce::Array<Port> ports;
    const auto n = MIDIGetNumberOfDestinations();

    for (ItemCount i = 0; i < n; ++i)
    {
        const auto e = MIDIGetDestination (i);
        if (e == 0)
            continue;

        SInt32 uid = 0;
        MIDIObjectGetIntegerProperty (e, kMIDIPropertyUniqueID, &uid);

        juce::String name = "Port " + juce::String ((int) i + 1);
        CFStringRef cfName = nullptr;
        if (MIDIObjectGetStringProperty (e, kMIDIPropertyDisplayName, &cfName) == noErr && cfName != nullptr)
        {
            name = juce::String::fromCFString (cfName);
            CFRelease (cfName);
        }

        ports.add ({ juce::String (uid), name });
    }

    return ports;
}

void ClockEngine::setPort (const juce::String& id, const juce::String& name)
{
    {
        const juce::ScopedLock sl (midiLock);

        // Park the device we're leaving.
        if (! useVirtual && dest != 0)
        {
            MIDIFlushOutput (dest);
            alignas (8) Byte buffer[64];
            auto* list = reinterpret_cast<MIDIPacketList*> (buffer);
            const uint8_t stop[] { 0xFC };
            MIDIPacketListAdd (list, sizeof (buffer), MIDIPacketListInit (list), 0, 1, stop);
            MIDISend (outPort, dest, list);
        }

        portId     = id;
        portName   = name;
        useVirtual = (id == virtualPortId);
        dest       = 0;

        if (useVirtual && virtualSource == 0 && client != 0)
        {
            const auto cfName = virtualName.toCFString();
            MIDISourceCreate (client, cfName, &virtualSource);
            CFRelease (cfName);
        }
    }

    resolvePort();
    restartRequested = true; // new device gets Song Position + Continue
}

bool ClockEngine::resolvePort()
{
    const juce::ScopedLock sl (midiLock);
    if (useVirtual || dest != 0 || portId.isEmpty())
        return false;

    MIDIObjectRef obj = 0;
    MIDIObjectType type {};
    if (MIDIObjectFindByUniqueID ((MIDIUniqueID) portId.getIntValue(), &obj, &type) == noErr
         && type == kMIDIObjectType_Destination)
    {
        dest = (MIDIEndpointRef) obj;
        return true;
    }
    return false;
}

void ClockEngine::checkPortStillPresent()
{
    const juce::ScopedLock sl (midiLock);
    if (! useVirtual && dest != 0)
    {
        SInt32 uid = 0;
        if (MIDIObjectGetIntegerProperty (dest, kMIDIPropertyUniqueID, &uid) != noErr)
            dest = 0; // unplugged
    }
}

bool ClockEngine::isPortConnected() const
{
    const juce::ScopedLock sl (midiLock);
    return useVirtual ? virtualSource != 0 : dest != 0;
}

#else // Windows (and anything non-Apple): JUCE MidiOutput + dispatcher

void ClockEngine::send (const uint8_t* data, int size, int64_t timeNs)
{
    if (dispatcher != nullptr)
        dispatcher->push (data, size, timeNs);
}

void ClockEngine::flush()
{
    if (dispatcher != nullptr)
        dispatcher->clear();
}

juce::Array<ClockEngine::Port> ClockEngine::listPorts()
{
    juce::Array<Port> ports;
    for (const auto& d : juce::MidiOutput::getAvailableDevices())
        ports.add ({ d.identifier, d.name });
    return ports;
}

void ClockEngine::setPort (const juce::String& id, const juce::String& name)
{
    flush();
    {
        const juce::ScopedLock sl (midiLock);
        if (output != nullptr)
        {
            output->sendMessageNow (juce::MidiMessage::midiStop()); // park the device we're leaving
            output.reset();
        }
        portId     = id == virtualPortId ? juce::String() : id;
        portName   = name;
        useVirtual = false;
    }

    resolvePort();
    restartRequested = true;
}

bool ClockEngine::resolvePort()
{
    const juce::ScopedLock sl (midiLock);
    if (output != nullptr || portId.isEmpty())
        return false;

    for (const auto& d : juce::MidiOutput::getAvailableDevices())
    {
        if (d.identifier == portId)
        {
            output = juce::MidiOutput::openDevice (d.identifier);
            return output != nullptr;
        }
    }
    return false;
}

void ClockEngine::checkPortStillPresent()
{
    const juce::ScopedLock sl (midiLock);
    if (output == nullptr)
        return;

    for (const auto& d : juce::MidiOutput::getAvailableDevices())
        if (d.identifier == portId)
            return;

    output.reset(); // unplugged
}

bool ClockEngine::isPortConnected() const
{
    const juce::ScopedLock sl (midiLock);
    return output != nullptr;
}

#endif

//==============================================================================
void ClockEngine::timerCallback()
{
    checkPortStillPresent();
    if (resolvePort())
        restartRequested = true; // replugged: resync position
}

juce::String ClockEngine::getPortId() const   { const juce::ScopedLock sl (midiLock); return portId; }
juce::String ClockEngine::getPortName() const { const juce::ScopedLock sl (midiLock); return portName; }

ClockEngine::Status ClockEngine::getStatus() const noexcept
{
    return { stRunning.load(), stBpm.load(), stShift.load(), stTicks.load(), stTpq.load() };
}
