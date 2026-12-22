# SONIVEX Virtual Studio — Roadmap

## Phase 1 — playable 3D foundation
- [x] Godot project and main scene
- [x] Basic third-person movement and mouse look
- [x] Visible procedural avatar model
- [x] Keyboard movement, jump, and initial gamepad movement/interact
- [x] Five equipment stations with 3D mockups and labels
- [x] Station ray interaction and information HUD
- [x] Versioned loopback IPC client scaffold and protocol contract
- [ ] Run in Godot 4.3+ and resolve any engine-version/runtime issues
- [ ] Verify controller mappings on actual hardware

## Phase 2 — polished studio interaction
- [ ] Replace primitive equipment with optimized authored 3D assets
- [ ] Add animation blending, footsteps, and optional avatar customization
- [ ] Add camera collision, smoothing, and station camera transitions
- [ ] Add detailed mixer/synth/drum/microphone workspaces
- [ ] Add settings, remappable controls, accessibility, and saveable room layout
- [ ] Add interaction prompts and clear focus/selection feedback

## Phase 3 — FL Studio / authorized plugin integration
- [x] Specify and version local IPC protocol v1
- [x] Implement optional Godot TCP client scaffold
- [ ] Implement JUCE-side endpoint on a dedicated non-audio worker
- [ ] Connect one safe, existing MixAura AT 007 parameter as the first live control
- [ ] Validate parameter IDs, automation, state restore, reconnect, and shutdown
- [ ] Build Windows VST3 and validate inside FL Studio

## Phase 4 — instruments and effects
- [ ] Define supported workflows for instrument/effect stations
- [ ] Add MIDI/control-surface support and session recall
- [ ] Respect third-party plugin licenses; do not redistribute commercial plugins

## Phase 5 — optional collaboration
- [ ] Rooms and presence
- [ ] Permissions and shared session state
- [ ] Voice chat

## Release gates

- Do not call the prototype a finished studio before the Godot runtime smoke test passes.
- Do not call it FL Studio-integrated before the Windows bridge endpoint is built and tested in the actual DAW.
- Never put networking, blocking locks, or IPC allocations in the audio callback.
- Preserve the separate MixAura AT 007 DSP, parameter IDs, presets, host automation, and licensing.
