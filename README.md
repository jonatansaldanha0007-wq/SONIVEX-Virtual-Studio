# SONIVEX Virtual Studio

A walkable 3D music-studio companion and modular audio-engine project. Product identity: **SONIVEX** only.

## Project areas

- `/`: Godot 4.3+ 3D companion, avatar, stations, and control UI.
- `audio-engine/`: JUCE 7.0.12 C++ VST3 foundation and audio-engine smoke tests.
- `docs/`: architecture, IPC contract, implementation roadmap, source audit, and licensing gates.

## Current implementation status

### Godot companion
- Procedural 3D room and visible third-person avatar.
- Keyboard/mouse movement, jump, initial gamepad support.
- Five equipment stations and interaction HUD.
- Optional loopback TCP/JSON client (protocol v1).

### Audio engine — feature branch
The `feature/audio-engine-foundation` branch currently contains:
- SONIVEX VST3 plugin shell with stereo input/output and MIDI input.
- Internal JUCE AudioProcessorGraph.
- Stereo passthrough and a 16-voice basic sine synth.
- Master gain parameter and state serialization.
- First JUCE smoke test and Windows CI workflow.

This is an initial engineering foundation. It is not yet a finished piano/sampler, melody generator, Auto-Tune, complete mixer, or tested FL Studio integration.

## Windows setup

### 3D companion
1. Install Godot 4.3+ (standard desktop build).
2. Clone the repository and open it in Godot.
3. Run the main scene (F6/F5).

### Audio engine
Use Visual Studio 2022 with the **Desktop development with C++** workload, CMake 3.22+, Git, and internet access for the pinned JUCE source checkout. Review the version-specific licensing gate in [docs/JUCE-LICENSING.md](docs/JUCE-LICENSING.md) before distribution.

From the repository root:

```powershell
cmake -S audio-engine -B build-audio -A x64 -DSONIVEX_BUILD_TESTS=ON
cmake --build build-audio --config Release --parallel 2
ctest --test-dir build-audio -C Release --output-on-failure
```

The VST3 output is generated under the CMake/JUCE artefacts directory. The exact path is reported by the build.

## Audio architecture rules

- JUCE/C++ owns all real-time audio processing.
- Godot owns 3D rendering and sends control/status messages only.
- No network, file I/O, UI calls, blocking locks, or plugin discovery in the audio callback.
- Use bounded DSP, preallocated buffers, fixed voice pools, and measured CPU/latency.
- Do not claim zero CPU use or zero latency.
- Keep original MixAura parameter IDs, presets, state, and DSP unchanged during integration.
- External VST3 hosting is optional and must be validated in FL Studio before it is promised.

## Source integration and licensing gates

The MixAura Vocal Studio repository contains an extracted JUCE source tree using JUCE 7.0.12, but its current extracted tree references a missing `RoarPlayer.h` and does not show a complete standalone source build. The AT007 repository currently stores ZIP archives; the archive source has not yet been extracted in this branch. Source ownership, dependencies, and redistribution permissions must be confirmed before copying code or binaries.

JUCE is available under AGPLv3 or a commercial licence. Review [docs/JUCE-LICENSING.md](docs/JUCE-LICENSING.md) before distributing a closed-source commercial build.

## Validation

- Godot validation workflow: GitHub Actions.
- Audio-engine validation workflow: Windows x64 CMake/VST3 build and JUCE smoke test.
- FL Studio compatibility and live audio integration remain manual release gates.

See:
- [Audio-engine architecture](docs/AUDIO-ENGINE-ARCHITECTURE.md)
- [Plugin source audit](docs/PLUGIN-SOURCE-AUDIT.md)
- [JUCE licensing decision](docs/JUCE-LICENSING.md)
- [IPC protocol](docs/IPC-PROTOCOL.md)
- [Roadmap](docs/ROADMAP.md)
