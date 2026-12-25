# SONIVEX Virtual Studio

A walkable 3D music-studio companion designed to evolve alongside FL Studio. The product identity is **SONIVEX**.

## Current prototype

- Godot 4.3+ project; studio room generated from native 3D geometry.
- Visible third-person avatar with a follow camera.
- Keyboard movement, mouse look, jump, and initial gamepad movement/interact.
- Five equipment stations: Mixer, Synth, Drums, Microphone/Recording, and SONIVEX MixAura AT 007.
- Station equipment mockups, labels, interaction ray, and information HUD.
- Optional loopback TCP/JSON bridge client scaffold (protocol v1).
- GitHub Actions headless import and main-scene smoke check.

This is a prototype foundation. It is not yet a finished DAW, a full plugin host, or a live FL Studio control surface.

## Run on Windows

1. Install Godot 4.3 or newer (standard build, not .NET).
2. Clone this repository:
   `git clone https://github.com/jonatansaldanha0007-wq/SONIVEX-Virtual-Studio.git`
3. Open the cloned folder in Godot, or run from PowerShell:
   `godot --editor --path .`
4. Press F6/F5 or use **Run Project**.

## Controls

| Input | Action |
|---|---|
| W/A/S/D or arrow keys | Walk |
| Mouse | Look around |
| Space / gamepad B | Jump |
| E / gamepad A | Interact with the station in the crosshair |
| Esc | Toggle mouse capture |
| Left gamepad stick | Move |

## Architecture

- **Godot companion:** room, avatar, camera, navigation, station interaction, and visual UI.
- **JUCE/C++ audio engine (planned):** audio processing, plugin hosting, routing, parameter state and export; separate from the Godot process.
- **Local IPC bridge:** versioned loopback-only communication between the companion and an authorized native endpoint.
- **Future services:** optional collaboration, rooms, presence, and voice; never prerequisites for local use.

The real-time audio callback must remain isolated from rendering, networking, blocking I/O, and unnecessary allocations.

## Integration status and limitations

The Godot bridge client and protocol contract exist, but the matching JUCE/VST3 server is not yet implemented. Station panels are currently informational mockups: no live audio routing, FL Studio control, parameter writes, plugin hosting, multiplayer, or voice chat is connected. The MixAura AT 007 remains a separate project; this repository reserves a station for a future authorized integration and must not duplicate its DSP or change its existing parameter IDs, presets, automation, or licensing.

Do not describe the project as FL Studio-integrated until the Windows bridge endpoint and real DAW behavior have been built and tested.

## Engineering handoff preparation

The `muse-handoff-prep` branch adds two implementation specifications for the next development phase:

- [Muse AI Engineering Handoff](docs/MUSE-HANDOFF.md): verified baseline, product boundaries, milestones, acceptance criteria and instructions for continuing this repository without replacing it.
- [Plugin Hosting Strategy](docs/PLUGIN-HOSTING-STRATEGY.md): VST3-first plugin scanning/hosting, conditional VST2 support, crash containment, session persistence and lawful FL Studio interoperability.

These documents are specifications, not claims that the described audio features are already implemented.

## Development checks

- Open the project in Godot and run the main scene.
- Confirm avatar movement, camera, jump, station targeting, HUD, and clean exit.
- Check the **Actions** tab in GitHub for the headless import/smoke workflow.
- Keep generated imports and local build output out of commits.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md), [docs/IPC-PROTOCOL.md](docs/IPC-PROTOCOL.md), [docs/BRIDGE-IMPLEMENTATION.md](docs/BRIDGE-IMPLEMENTATION.md), [docs/ROADMAP.md](docs/ROADMAP.md), and [docs/IMPLEMENTATION-CHECKLIST.md](docs/IMPLEMENTATION-CHECKLIST.md).
