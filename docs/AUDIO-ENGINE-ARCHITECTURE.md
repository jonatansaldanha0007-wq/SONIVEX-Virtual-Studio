# SONIVEX Audio Engine — architecture baseline

## Product goal

Build one SONIVEX VST3 entry point for the DAW, with internal modules for instruments, MIDI composition, vocal processing, mixing, and effects. The Godot studio is a separate visual companion. It never carries or processes audio samples.

## Current implementation in this branch

- JUCE 7.0.12 CMake project, pinned to match the existing MixAura Vocal Studio source project.
- SONIVEX VST3 processor shell with stereo audio input/output and MIDI input.
- Internal JUCE AudioProcessorGraph.
- Direct stereo input-to-output path.
- Initial 16-voice, sine-wave MIDI synth with fixed voice storage and no per-sample heap allocation.
- Master output gain parameter.
- Basic JUCE smoke test for finite, non-zero synth output.
- Windows x64 CI build workflow.

This is an engineering foundation, not a finished piano, sampler, melody generator, Auto-Tune, or full mixer.

## Target module graph

- MIDI input -> instrument voices -> instrument bus.
- Audio input / vocal bus -> vocal processors (MixAura modules after source and licence audit).
- Instrument and vocal buses -> mixer channels -> effects sends -> master bus -> output.
- MIDI sequencer / melody generator -> instrument MIDI input.
- Optional external VST3 hosting is a separate compatibility feature and must be proven in FL Studio before being promised.

## Real-time rules

- Audio callback performs bounded DSP only.
- No sockets, filesystem operations, logging, UI calls, blocking mutexes, or plugin discovery in the callback.
- Preallocate all buffers and voice state in prepareToPlay.
- Parameter reads use atomics or JUCE's supported parameter mechanisms.
- Graph topology and processor construction happen off the audio thread. Publish a fully prepared graph safely; retire old graphs off the audio thread.
- Handle sample-rate changes, variable block sizes, mono/stereo layouts, silence, denormals, and plugin shutdown.
- Avoid oversampling by default; make expensive quality modes opt-in and measure them.

## CPU and latency strategy

- Start with simple built-in synthesis and bounded polyphony.
- Use a fixed voice pool and voice stealing.
- Share one engine instance per plugin instance; do not instantiate duplicate processors for each UI panel.
- Load sample libraries only when requested and release unused resources safely.
- Allow bypass/sleep for inactive modules where the algorithm permits it.
- Profile at 44.1/48/96 kHz and multiple block sizes in the target DAW.
- Track CPU, peak memory, latency, underruns, and audio glitches. Never promise zero CPU use or zero latency.

## Integration boundary

The Godot app communicates with the audio engine only for control and status messages over authenticated/validated loopback IPC. The bridge worker owns all sockets on a non-audio thread. Audio remains inside the DAW/plugin host.

## Compatibility note

A plugin-host-inside-plugin feature can be complex and host-dependent. The first release should prefer native SONIVEX modules and source-level integrations that have clear redistribution rights. External VST3 hosting is optional and requires separate validation with FL Studio and the target plugins.
