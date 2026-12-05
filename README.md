# TimeBender: MIDI clock shift and shuffle (AU / VST3, macOS)

## Download

- **macOS** (Apple Silicon + Intel, AU + VST3): [TimeBender-macOS-universal.zip](https://github.com/raymalonemac/TimeBender/releases/latest/download/TimeBender-macOS-universal.zip)
- **Windows** (64-bit VST3): [TimeBender-Windows-x64.zip](https://github.com/raymalonemac/TimeBender/releases/latest/download/TimeBender-Windows-x64.zip)

Install steps are in `INSTALL.txt` inside each zip.


TimeBender is an audio-effect plugin that passes audio through unchanged. It reads the host transport, builds its own MIDI clock (24 PPQN × the mul setting) on a high-priority thread, and sends that clock straight to a CoreMIDI port with hardware timestamps. It also sends Start, Stop and Song Position Pointer messages, so loops and locates stay in sync.

## Build (macOS 11+, Apple Silicon or Intel)

```bash
xcode-select --install          # if the command-line tools aren't installed yet
brew install cmake
cd ~/Downloads/TimeBender       # wherever you unzipped it
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j8
```

The first configure downloads JUCE 8.0.4. When the build finishes, the plugins are copied to:

- `~/Library/Audio/Plug-Ins/Components/TimeBender.component`
- `~/Library/Audio/Plug-Ins/VST3/TimeBender.vst3`

To validate the AU:

```bash
killall -9 AudioComponentRegistrar 2>/dev/null
auval -v aufx Tmbd Rayx
```

## Use

1. Put one instance on any track for each device you want to clock. For example, one instance for the drum machine on ESI port 1 and another for the sequencer on port 2.
2. Pick that device's port in the top selector. The Virtual option creates a CoreMIDI source called "TimeBender N" for software instruments.
3. Turn off your DAW's own MIDI clock sync to that same port.
4. shift: −100 to +100 ms in 0.25 ms steps. Use the − / + buttons, which repeat if you hold them, for fine nudges. Double-click the knob to reset it to 0. Positive values make the device play later.
5. shuffle: swing amount within the selected profile. You can swing on 16ths or 8ths, using either smooth or stepped profiles.
6. mul: clock multiplier (0.5x, 1x, 2x or 4x) for devices you want running at half or double time.
7. The ☰ menu has: clock on/off, transport messages on/off, rescan ports, and show presets folder.

### Presets

- Factory presets come first in the list and are read-only.
- Save writes `~/Library/Application Support/TimeBender/Presets/<name>.timebender`. Saving under an existing name overwrites that preset.
- Delete moves a user preset to the Trash.
- ‹ › steps through all presets. A `*` after the name means you've changed something since loading it.
- Presets store shift, shuffle, mul and profile, but not the port. The port is saved with the DAW project, together with the preset name.

## Calibration tip

Loop a bar of kick on both the DAW and the device. Record the device's audio back in, then use the nudge buttons until the two transients line up. Save the result as a preset named after the device, for example `TR-8S USB`.

## Notes

- Tick times are smoothed against host block jitter (phase-locked to the host timeline). Changes to shift are slewed and changes to shuffle are applied at the next swing pair, so adjusting them live never drops ticks or sends bursts.
- The plugin only clocks while the host is calling it. A frozen, deactivated or bypassed track stops the clock.
- The stepped swing tables in `Source/SwingProfiles.h` approximate classic machine feels. Edit them to suit your own taste.
