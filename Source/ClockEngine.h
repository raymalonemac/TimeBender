#pragma once
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <atomic>

#if JUCE_MAC
 #include <CoreMIDI/CoreMIDI.h>
#endif

// Generates MIDI clock from the host timeline on its own high-priority thread.
//  - macOS:   sends straight to CoreMIDI with hardware timestamps (+ optional virtual source).
//  - Windows: sends through JUCE MidiOutput via a dispatcher thread that releases each
//             message at its exact time (sleep, then a short spin for the last ~1.5 ms).
class ClockEngine : private juce::Thread,
                    private juce::Timer
{
public:
    struct Params
    {
        std::atomic<float>* shiftMs   = nullptr; // -100..+100
        std::atomic<float>* shuffle   = nullptr; // 0..100
        std::atomic<float>* mul       = nullptr; // choice index
        std::atomic<float>* profile   = nullptr; // choice index
        std::atomic<float>* transport = nullptr; // bool
        std::atomic<float>* active    = nullptr; // bool
    };

    struct Port { juce::String id, name; };
    static constexpr const char* virtualPortId = "virtual";
   #if JUCE_MAC
    static constexpr bool supportsVirtualPort() noexcept { return true; }
   #else
    static constexpr bool supportsVirtualPort() noexcept { return false; }
   #endif

    explicit ClockEngine (Params);
    ~ClockEngine() override;

    // Audio thread, once per block.
    void pushTransport (bool playing, double ppq, double bpm, uint64_t hostTimeNs) noexcept;

    // Message thread.
    static juce::Array<Port> listPorts();
    void setPort (const juce::String& id, const juce::String& name);
    juce::String getPortId() const;
    juce::String getPortName() const;
    bool isPortConnected() const;
    juce::String getVirtualPortName() const { return virtualName; }

    struct Status { bool running; double bpm; double shiftMs; uint32_t ticks; int ticksPerQuarter; };
    Status getStatus() const noexcept;

    static double mulFor (int index) noexcept;

private:
    struct Snapshot { uint32_t seq; double ppq, bpm; int64_t ns, wallNs; bool playing; };

    struct Model
    {
        int64_t ns0 = 0; double ppq0 = 0.0, bpm = 120.0;
        double  ppqAt  (int64_t t) const noexcept { return ppq0 + double (t - ns0) * bpm / 60.0e9; }
        int64_t timeAt (double p)  const noexcept { return ns0 + (int64_t) std::llround ((p - ppq0) * 60.0e9 / bpm); }
    };

    void run() override;
    void timerCallback() override;

    Snapshot readSnapshot() const noexcept;
    void service();
    void startClock (int64_t now, bool sendTransport);
    void stopClock  (int64_t now, bool sendTransport);
    void scheduleTicks (int64_t now);
    void send (const uint8_t* data, int size, int64_t timeNs);
    void flush();
    bool resolvePort();
    void checkPortStillPresent();

    Params params;

    // audio thread -> clock thread (seqlock)
    std::atomic<uint32_t> snapSeq { 0 };
    std::atomic<double>   snapPpq { 0.0 }, snapBpm { 120.0 };
    std::atomic<int64_t>  snapNs { 0 }, snapWall { 0 };
    std::atomic<bool>     snapPlaying { false };

    // clock thread only
    uint32_t lastSeq = 0;
    Model model;
    bool modelValid = false, relocated = false, running = false;
    int64_t nextTick = 0;
    double tpq = 24.0;
    double activeRatio = 0.5, activePairLen = 0.5;
    double curShiftMs = 0.0;
    int64_t lastServiceNs = 0, lastTickNs = 0;
    std::atomic<bool> restartRequested { false };

    // clock thread -> GUI
    std::atomic<bool>     stRunning { false };
    std::atomic<double>   stBpm { 120.0 }, stShift { 0.0 };
    std::atomic<uint32_t> stTicks { 0 };
    std::atomic<int>      stTpq { 24 };

    // MIDI output
    mutable juce::CriticalSection midiLock;
    bool useVirtual = false;
    juce::String portId, portName, virtualName;

   #if JUCE_MAC
    MIDIClientRef   client = 0;
    MIDIPortRef     outPort = 0;
    MIDIEndpointRef dest = 0, virtualSource = 0;
   #else
    class Dispatcher;
    friend class Dispatcher;
    void sendNow (const uint8_t* data, int size);
    std::unique_ptr<juce::MidiOutput> output;
    std::unique_ptr<Dispatcher> dispatcher;
   #endif

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ClockEngine)
};
