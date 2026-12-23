# SONIVEX Virtual Studio — Roadmap

## Phase 1 — playable 3D foundation
- [x] Godot project and main scene
- [x] Basic third-person movement and mouse look
- [x] Visible procedural avatar model
- [x] Keyboard movement, jump, and initial gamepad movement/interact
- [x] Five equipment stations with 3D mockups and labels
- [x] Station ray interaction and information HUD
- [x] Versioned loopback IPC client scaffold and protocol contract
- [ ] Run in Godot 4.3+ and resolve runtime issues
- [ ] Verify controller mappings on actual hardware

## Phase 2 — modular JUCE audio-engine foundation
Implementation is on `feature/audio-engine-foundation`; all changes remain off `main`.
- [x] JUCE 7.0.12 / C++17 CMake project and VST3 shell
- [x] Internal AudioProcessorGraph with stereo passthrough and MIDI routing
- [x] Master gain with smoothing and saved state
- [x] Latest MixAura AT 007 DSP source vendored and connected
- [x] MixAura host parameters exposed in APVTS
- [x] Fixed-storage modular instrument rack connected to the main MIDI graph
- [x] Five MIDI-selectable synth patches: piano-like, electric keys, bass, pad and lead
- [x] Synthesized MIDI channel-10 drum kit prototype (kick/snare/hat-style voices)
- [x] Automated smoke tests added for instrument rack and drum MIDI
- [ ] Pass Windows VST3 compilation and automated tests after latest changes
- [ ] Produce and inspect updated VST3 artifact
- [x] Add first SFZ parser foundation (region mapping, velocity/key ranges, root key, loops and amp envelope metadata)
- [ ] Add background sample decoding and real-time-safe sample voice playback
- [ ] Add licensed sample-based acoustic piano and sampled drum kits
- [ ] Add instrument UI, patch browser and per-instrument controls
- [ ] Add MIDI melody / step sequencer with host tempo synchronization
- [ ] Add channel strips, sends, EQ, dynamics and master processing
- [ ] Add meters, bypass, module enable/disable and state recall tests

## Phase 3 — MixAura integration completion
- [x] Locate and pin latest AT007 source commit `3037b6e4fe5abe6f1f069544a3f38271053e724f`
- [x] Integrate DSP without editing upstream repository
- [ ] Expose 50 factory presets and Auto-Key detection/confirmation UI
- [ ] Compare original and integrated output and state restoration
- [ ] Confirm ownership, source and third-party asset licences
- [ ] Complete parameter automation and latency verification
- [ ] Keep MixAura Vocal Studio excluded until its missing `RoarPlayer.h/.cpp` dependency is recovered

## Phase 4 — Godot / FL Studio integration
- [x] Specify local IPC protocol v1 and Godot client scaffold
- [ ] Implement JUCE-side endpoint on a dedicated non-audio worker
- [ ] Connect safe instrument and MixAura controls to 3D stations
- [ ] Validate reconnect, shutdown and state restoration
- [ ] Validate VST3 inside FL Studio

## Phase 5 — polished studio interaction
- [ ] Replace primitive equipment with optimized 3D assets
- [ ] Add animation blending, camera transitions and station workspaces
- [ ] Add mixer/synth/drum/microphone workspaces
- [ ] Add settings, remappable controls and saveable room layout

## Release gates
- Do not call the prototype a finished studio before Godot runtime tests pass.
- Do not call the VST3 complete before Windows build and automated tests pass.
- Do not call it FL Studio-integrated before testing inside the actual DAW.
- Never put networking, blocking locks, filesystem I/O or IPC allocations in the audio callback.
- Measure CPU, memory, latency and stability; never promise zero CPU use or zero latency.
