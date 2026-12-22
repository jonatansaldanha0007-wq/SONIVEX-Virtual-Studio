# SONIVEX Virtual Studio

A 3D music-studio companion designed to work alongside FL Studio.

## What is in this repository now

- A Godot 4.3+ 3D studio prototype built from native 3D primitives (no external assets required).
- A third-person character controller with keyboard movement, mouse camera, jump, and gamepad analog movement.
- Five interactive stations: Mixer, Synth, Drums, Microphone, and SONIVEX MixAura AT 007.
- A HUD that opens a station information panel when the player interacts.
- A GitHub Actions validation workflow for headless Godot project import.
- A versioned loopback TCP/JSON bridge client scaffold for a future JUCE/VST3 endpoint.

## Run the prototype

1. Install Godot 4.3 or newer.
2. Clone this repository.
3. Open the repository folder in Godot, or run:

   `godot --editor --path .`

4. Press F6/F5 or run the main scene.

## Controls

- WASD or arrow keys: move.
- Mouse: look around.
- Space: jump.
- E: interact with a station.
- Esc: release/capture the mouse.
- Gamepad: left stick to move; the interaction action can be mapped in Godot's Input Map.

## Architecture direction

- **Godot companion:** 3D room, player, camera, interaction, and interface.
- **JUCE/C++ VST3:** real-time audio processing hosted by the DAW.
- **Local IPC bridge:** versioned communication between the companion and plugin.
- **Online services (later):** rooms, presence, voice, and collaboration.

The real-time audio callback must remain isolated from 3D rendering, networking, blocking I/O, and unnecessary memory allocation.

## Current limitations

This is an early playable foundation, not a finished studio or plugin. The station panels are prototype UI only. The local bridge client and protocol contract are present, but the matching JUCE/VST3 server is not implemented yet. There is no live audio routing, FL Studio control, MixAura integration, multiplayer, voice chat, or commercial plugin redistribution yet. The MixAura AT 007 remains a separate project; this repository only reserves a station for a future authorized integration.

See [docs/ROADMAP.md](docs/ROADMAP.md) and [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).
