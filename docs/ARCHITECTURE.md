# Architecture

## Separation of responsibilities

### Godot companion
Owns the 3D room, avatar, camera, navigation, station interaction, and visual interface. It must never become the real-time audio engine.

### JUCE/C++ VST3
Runs inside the DAW and owns audio processing, parameter state, host automation, and audio-thread behavior. The MixAura AT 007 codebase remains separate and is not copied into this repository.

### Local bridge (companion client implemented; JUCE endpoint planned)
A versioned loopback TCP/JSON protocol and Godot client are implemented in this repository; the JUCE/VST3 endpoint remains to be implemented in the separate MixAura project. The first implementation should prefer bounded messages and explicit parameter IDs. The audio callback must not perform socket/file I/O, wait on locks, or depend on the 3D process.

## First integration milestone

1. Define a stable protocol and parameter mapping.
2. Add a companion-side connection/status layer.
3. Add a JUCE-side message endpoint outside the audio callback.
4. Connect one harmless parameter/control first.
5. Verify host automation, state restoration, disconnect behavior, and audio-thread safety before expanding.

## Multiplayer (later)

Presence, rooms, voice, and collaboration are separate services. They must not be prerequisites for local single-player studio use.
