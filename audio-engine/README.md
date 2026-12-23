# SONIVEX Audio Engine

JUCE 7.0.12 / C++17 / VST3 foundation for the SONIVEX Virtual Studio.

## Build prerequisites (Windows)

- Visual Studio 2022 with Desktop development with C++.
- CMake 3.22 or newer.
- Git and internet access for JUCE FetchContent.
- A JUCE 7 licence tier appropriate to the intended distribution; see [../../docs/JUCE-LICENSING.md](../../docs/JUCE-LICENSING.md).

## Build

Run from the repository root:

```powershell
cmake -S audio-engine -B build-audio -A x64 -DSONIVEX_BUILD_TESTS=ON
cmake --build build-audio --config Release --parallel 2
ctest --test-dir build-audio -C Release --output-on-failure
```

## First prototype contents

- `SONIVEX_Studio`: stereo audio effect/instrument VST3 shell with MIDI input.
- `AudioProcessorGraph`: internal graph with stereo passthrough and MIDI-to-synth routing.
- `SonivexSynthProcessor`: simple 16-voice sine test instrument with fixed voice storage.
- Master gain parameter persisted through JUCE ValueTree state.
- Smoke test verifies finite, non-zero output after a MIDI note-on.

This is not a sampled piano or production-ready instrument. The sine synth exists to validate MIDI routing, graph structure, and the VST3 build pipeline before adding sample-based piano assets and more complex instruments.

## Next work

1. Confirm the Windows build and smoke test.
2. Add parameter smoothing, bypass, and meter tests.
3. Add a sample-based piano using licensed sample assets and streaming outside the audio callback.
4. Add a MIDI melody/step sequencer with deterministic timing and host tempo sync.
5. Integrate MixAura source only after the missing source files and licence are resolved.
6. Add the real-time-safe control bridge worker on a non-audio thread.
7. Validate in FL Studio with 44.1/48/96 kHz and variable block sizes.
