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
- [ ] Add robust project/session save-load foundations

## Phase 3 — native audio engine and bridge
- [x] Specify and version local IPC protocol v1
- [x] Implement optional Godot TCP client scaffold
- [ ] Audit and execute current Godot project validation
- [ ] Define native JUCE/C++ engine skeleton and build/test pipeline
- [ ] Implement JUCE-side endpoint on a dedicated non-audio worker
- [ ] Connect one safe, existing MixAura AT 007 parameter as the first live control
- [ ] Validate parameter IDs, automation, state restore, reconnect, and shutdown
- [ ] Build Windows VST3 and validate inside FL Studio

## Phase 4 — Plugin Hub and instruments
- [ ] Implement user-selected VST3 folder scanning and real metadata catalog
- [ ] Add isolated scanner/crash recovery and plugin compatibility reporting
- [ ] Host one known compatible VST3 instrument and one effect
- [ ] Add plugin state persistence and missing-plugin placeholders
- [ ] Evaluate VST2 only under applicable SDK/licensing conditions
- [ ] Define documented/authorized FL Studio native-plugin workflows
- [ ] Add MIDI input/output, transport, Piano Roll and built-in instruments
- [ ] Add mixer routing, effects and automation

## Phase 5 — vocal and pitch workflow
- [ ] Implement audio input selection and vocal monitoring
- [ ] Implement pitch analysis with confidence/voiced detection
- [ ] Add manual key/scale selection and automatic suggestion
- [ ] Add editable pitch lane and correction controls
- [ ] Test latency, artifacts, formants, vibrato and unvoiced segments
- [ ] Integrate MixAura AT 007 only through an authorized interface, preserving its separate codebase

## Phase 6 — production, export and DAW interoperability
- [ ] Add session save/load and recovery
- [ ] Record and export WAV
- [ ] Export/import MIDI
- [ ] Export stems and supported audio formats
- [ ] Add realistic FL Studio exchange workflows and validate them in the actual DAW

## Phase 7 — optional collaboration
- [ ] Rooms and presence
- [ ] Permissions and shared session state
- [ ] Voice chat

## Release gates

- Do not call the prototype a finished studio before the Godot runtime smoke test passes.
- Do not call it FL Studio-integrated before the Windows bridge endpoint is built and tested in the actual DAW.
- Do not call the Plugin Hub functional until real third-party plugins have been scanned, instantiated, processed and restored in a saved session.
- Do not call pitch correction functional until audio tests validate pitch behavior, latency and artifacts.
- Never put networking, blocking locks, or IPC allocations in the audio callback.
- Preserve the separate MixAura AT 007 DSP, parameter IDs, presets, host automation, and licensing.

## Handoff documents

- [Muse AI Engineering Handoff](MUSE-HANDOFF.md)
- [Plugin Hosting Strategy](PLUGIN-HOSTING-STRATEGY.md)
- [Implementation and QA checklist](IMPLEMENTATION-CHECKLIST.md)
