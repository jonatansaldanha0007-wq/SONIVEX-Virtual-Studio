# SONIVEX Virtual Studio

A 3D music-studio experience designed to work alongside FL Studio.

## Foundation

- Godot 4 prototype structure for the 3D studio.
- Third-person player controller and initial gamepad support.
- Interactive station framework and HUD.
- Architecture planned for a JUCE/C++ VST3 audio engine and a versioned local bridge.

## Current status

This is a prototype foundation, not a finished plugin. It does not yet include a working VST3, FL Studio integration, real DSP, multiplayer, voice chat, or commercial plugin redistribution.

## Architecture

- Godot companion: 3D world, player, camera, interaction, and UI.
- JUCE/C++ VST3: native audio processing hosted by the DAW.
- Local IPC bridge: communication between companion and plugin.
- Online services: later rooms, presence, voice, and collaboration.

Keep rendering and networking isolated from the real-time audio callback. Avoid blocking I/O and unnecessary allocations on the audio thread.

## Requirements

Godot 4.3 or newer for the current prototype.

## Controls

- WASD / arrows: move.
- Mouse: camera look.
- E: interact.
- Gamepad: initial analog movement support.
