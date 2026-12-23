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

## Phase 2 — modular JUCE audio-engine foundation
Status: implementation is on `feature/audio-engine-foundation`. The original JUCE/VST3 foundation passed Windows compilation and its initial smoke test; the new build including MixAura DSP is being validated.

- [x] Create a JUCE 7.0.12 / C++17 CMake project.
- [x] Add SONIVEX VST3 processor shell with stereo audio I/O and MIDI input.
- [x] Add internal AudioProcessorGraph with stereo passthrough and MIDI-to-synth routing.
- [x] Add initial fixed-pool 16-voice sine synth for routing and MIDI validation.
- [x] Add persistent master-gain parameter with smoothed output gain.
- [x] Add initial JUCE synth smoke test and Windows build workflow.
- [x] Pass the initial Windows VST3 compilation and automated audio-engine smoke test (before MixAura integration).
- [x] Produce the initial Windows x64 VST3 artifact.
- [x] Vendor the latest MixAura DSP engine and connect it to the SONIVEX stereo input path.
- [x] Expose the first set of MixAura parameters in the SONIVEX host parameter state.
- [ ] Pass Windows VST3 compilation and automated tests after the MixAura integration.
- [ ] Produce and inspect the updated combined VST3 artifact.
- [ ] Add sample-based piano using licensed sample assets.
- [ ] Add additional synthesizer and drum modules.
- [ ] Add MIDI melody / step sequencer with host tempo synchronization.
- [ ] Add channel strips, sends, EQ, dynamics, and master processing.
- [ ] Add meters, bypass, module enable/disable, and state recall tests.

## Phase 3 — source-level MixAura integration
- [x] Locate and audit the latest AT007 source in `jonatansaldanha0007-wq/s_tune`.
- [x] Pin and vendor DSP from upstream commit `3037b6e4fe5abe6f1f069544a3f38271053e724f`.
- [x] Compile the DSP as a separate static library and connect it to the SONIVEX audio path.
- [x] Add initial host controls for key, scale, note mask, retune, amount, Flex Tune, Humanize, Natural Vibrato, Tracking, Natural/Hard mode and LIVE/STUDIO quality.
- [ ] Expose the 50 factory presets and the complete Auto-Key detection/confirmation workflow in the SONIVEX UI.
- [ ] Compare original and integrated output and state restoration.
- [ ] Extract and audit the original AT007 source archive.
- [ ] Recover the missing `RoarPlayer.h/.cpp` dependency in the MixAura Vocal source package or obtain the complete original source.
- [ ] Confirm ownership, source licences, third-party asset licences, and redistribution rights.
- [ ] Build the original plugins independently before extracting any internal processor modules.
- [x] Integrate the upstream DSP without editing the original `s_tune` repository; record exact source provenance.
- [ ] Complete the full UI/preset/Auto-Key parity and verify parameter automation/state behavior.
- [ ] Compare original and integrated output and state restoration.

## Phase 4 — Godot / FL Studio integration
- [x] Specify and version local IPC protocol v1.
- [x] Implement optional Godot TCP client scaffold.
- [ ] Implement JUCE-side endpoint on a dedicated non-audio worker.
- [ ] Connect a safe existing MixAura parameter as the first live control.
- [ ] Validate parameter IDs, automation, state restore, reconnect, and shutdown.
- [ ] Build Windows VST3 and validate inside FL Studio.
- [ ] Connect the 3D stations to the corresponding audio-engine modules.

## Phase 5 — polished studio interaction
- [ ] Replace primitive equipment with optimized authored 3D assets.
- [ ] Add animation blending, footsteps, and optional avatar customization.
- [ ] Add camera collision, smoothing, and station camera transitions.
- [ ] Add detailed mixer/synth/drum/microphone workspaces.
- [ ] Add settings, remappable controls, accessibility, and saveable room layout.
- [ ] Add interaction prompts and clear focus/selection feedback.

## Phase 6 — optional collaboration
- [ ] Rooms and presence.
- [ ] Permissions and shared session state.
- [ ] Voice chat.

## Release gates
- Do not call the prototype a finished studio before the Godot runtime smoke test passes.
- Do not call the VST3 build complete before Windows compilation and automated tests pass.
- Do not call it FL Studio-integrated before the Windows bridge endpoint is built and tested in the actual DAW.
- Never put networking, blocking locks, filesystem I/O, or IPC allocations in the audio callback.
- Preserve the separate MixAura AT 007 DSP, parameter IDs, presets, host automation, and licensing.
- Measure CPU, memory, latency, and stability; never promise zero CPU use or zero latency.
