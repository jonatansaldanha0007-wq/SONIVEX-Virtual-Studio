# Roadmap

## Phase 1 — playable 3D foundation
- [x] Godot project and main scene
- [x] Basic third-person movement and mouse look
- [x] Keyboard interaction and initial gamepad movement
- [x] Five visible interactive station placeholders
- [x] Station information HUD
- [ ] Run the project in Godot and fix any engine-version issues

## Phase 2 — studio interaction
- [ ] Replace primitive station models with designed assets
- [ ] Add camera transitions and dedicated station workspaces
- [ ] Add user-configurable key/gamepad mappings
- [ ] Add saveable room layout and settings

## Phase 3 — FL Studio / audio integration
- [x] Specify and version the local IPC protocol
- [ ] Implement a companion bridge client
- [ ] Implement a JUCE-side bridge endpoint outside the audio callback
- [ ] Integrate one authorized MixAura AT 007 parameter as the first live station
- [ ] Validate automation, state restore, disconnect, and latency behavior

## Phase 4 — instruments and effects
- [ ] Add instrument/effect stations through supported plugin/host workflows
- [ ] Keep third-party commercial plugins under their own licenses
- [ ] Add MIDI/control surfaces and session recall

## Phase 5 — online collaboration
- [ ] Rooms and presence
- [ ] Voice chat
- [ ] Shared session state and permissions

## Release gate
Do not call the project a finished FL Studio-integrated studio until the bridge, audio behavior, and Windows builds are tested in the actual DAW.
