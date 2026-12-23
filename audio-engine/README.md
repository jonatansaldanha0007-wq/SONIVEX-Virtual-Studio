# SONIVEX Audio Engine

JUCE 7.0.12 / C++17 / VST3 engine for SONIVEX Virtual Studio.

## Build prerequisites (Windows)
- Visual Studio 2022 with Desktop development with C++.
- CMake 3.22 or newer.
- Git and internet access for JUCE FetchContent.
- A JUCE 7 licence tier appropriate to intended distribution; see [../../docs/JUCE-LICENSING.md](../../docs/JUCE-LICENSING.md).

## Build
```powershell
cmake -S audio-engine -B build-audio -A x64 -DSONIVEX_BUILD_TESTS=ON
cmake --build build-audio --config Release --parallel 2
ctest --test-dir build-audio -C Release --output-on-failure
```

## Implemented
- SONIVEX stereo VST3 shell with stereo audio and MIDI input.
- AudioProcessorGraph with stereo passthrough and MIDI instrument-rack routing.
- New fixed-storage 24-voice instrument rack: Piano Synth, Electric Keys, Synth Bass, Warm Pad and Lead Synth patches selected by MIDI Program Change (programs 0-4).
- Synthesized drum kit on MIDI channel 10: kick (note 36), snare (38/40), and hi-hat/cymbal-style noise voices (other notes).
- Fixed-size voice pools and no dynamic allocation, file I/O or locks in the instrument render callback.
- SFZ subset parser groundwork for key/velocity zones, sample paths, root key, loop points, volume, pan and amplitude envelope settings; parsing is explicitly off the audio thread.
- Master gain with smoothing and saved APVTS state.
- MixAura AT 007 DSP vendored from `s_tune` commit `3037b6e4fe5abe6f1f069544a3f38271053e724f`, compiled as a static library and inserted on the incoming stereo audio path.
- MixAura controls: enable, bypass, key, scale, note switches, retune speed, amount, Flex Tune, Humanize, Natural Vibrato, Tracking, Natural/Hard mode and LIVE/STUDIO quality.
- Automated smoke tests for synth output, instrument patches/drums, and MixAura DSP.

## Important limitations / next steps
- The Piano Synth patch is a synthesized piano-like tone, NOT a realistic sampled acoustic piano. A licensed SF2/SFZ sample bank and a real-time-safe sample playback layer are still required for that quality. The current SFZ parser is groundwork only; it does not yet decode or play samples.
- Instrument rack patches are currently selected by MIDI Program Change. A dedicated editor, patch selector, per-instrument controls, preset browser and station UI are pending.
- Drum voices are synthesized prototypes, not multisampled acoustic drums.
- The previous sine synth source remains in the project for regression testing but the main graph now uses the instrument rack.
- The 50 MixAura presets are preserved in source but not exposed in UI; Auto-Key confirmation UI remains pending.
- MixAura Vocal Studio is intentionally excluded until its missing `RoarPlayer.h/.cpp` dependency is recovered.
- FL Studio runtime validation, CPU profiling, listening tests, variable block-size tests and VST3 pluginval remain release gates.

## Real-time constraints
- DSP runs only in the host audio callback; UI, file I/O, network, IPC, plugin discovery and graph mutation stay off that thread.
- Host controls audio block size; SONIVEX adds no gratuitous extra buffer.
- MixAura algorithmic latency is reported to the host; zero latency is not promised.
