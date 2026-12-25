# SONIVEX Virtual Studio — Muse AI Engineering Handoff

Status: preparation specification for the existing repository. This document does not claim that planned audio features are implemented.

## 1. Source of truth

- Repository: https://github.com/jonatansaldanha0007-wq/SONIVEX-Virtual-Studio
- Baseline branch: main
- Preparation branch: muse-handoff-prep
- Product name: SONIVEX Virtual Studio
- Primary target: Windows 64-bit
- Current engine: Godot 4.3+ (standard desktop build)
- Current scene: scenes/main.tscn
- Current implementation language: GDScript
- Existing audio product: SONIVEX MixAura AT 007, maintained in a separate repository.

Start by inspecting the complete repository and its commit history. Preserve existing work. Do not replace the project with a new template or create a second competing project.

## 2. Verified baseline inventory

The repository currently contains:
- project.godot and scenes/main.tscn.
- scripts/main.gd: procedural room, lighting, five stations, player, HUD and bridge wiring.
- scripts/player.gd: CharacterBody3D, procedural avatar, third-person camera, keyboard/mouse and initial gamepad controls.
- scripts/station.gd: reusable station mockup with collision and labels.
- scripts/hud.gd: station information panel and bridge status.
- scripts/bridge_client.gd: optional loopback TCP client, newline-delimited JSON protocol v1, heartbeat/reconnect, parameter request helpers and message signals.
- docs/ARCHITECTURE.md, docs/IPC-PROTOCOL.md, docs/BRIDGE-IMPLEMENTATION.md, docs/ROADMAP.md and docs/IMPLEMENTATION-CHECKLIST.md.
- .github/workflows/validate-godot.yml: headless import and main-scene smoke check.

The five current station IDs are mixer, synth, drums, microphone and mixaura.

## 3. Honest current status

Implemented in the existing Godot prototype:
- Procedural 3D studio room and lighting.
- Procedural third-person avatar and camera.
- Basic movement, jump, mouse look, station ray interaction.
- Five equipment mockups and informational HUD panels.
- Optional Godot TCP bridge client and protocol v1 contract.
- CI workflow for Godot headless import and scene launch.

Not implemented or not verified as functional:
- Actual audio engine or audio routing.
- Live plugin hosting/scanning.
- JUCE-side bridge server.
- Real MixAura parameter control from this companion.
- FL Studio automation/control surface.
- Piano Roll, MIDI sequencing, instruments, mixer DSP or mastering chain.
- Pitch detection/correction engine.
- Project/session serialization for a real production session.
- Multiplayer/voice.

Never describe a planned or mocked feature as complete. First run the existing project and CI checks, record results, and fix verified defects.

## 4. Product definition

Build a standalone, local-first 3D music production environment. The 3D experience is the navigable shell for real production workspaces. Godot owns presentation and interaction; a separate native audio engine owns all real-time audio.

The user should be able to:
1. Enter and navigate the studio in third person.
2. Walk to a station and open its corresponding functional workspace.
3. Create/edit MIDI and melodies.
4. Record and monitor vocals.
5. Use built-in SONIVEX instruments and effects.
6. Scan, validate and load compatible third-party plugins already installed by the user.
7. Use a pitch editor/correction workflow with detected notes and editable scale.
8. Mix and process audio.
9. Save/reopen sessions and export audio/MIDI/stems.
10. Optionally exchange supported material and controls with FL Studio.

The product must remain usable without FL Studio and without the bridge endpoint. Local use must not require a cloud account.

## 5. Architecture boundaries

### Godot companion
Owns:
- 3D room, character, camera, navigation and station interactions.
- Menus, workspace UI, visual meters and user feedback.
- Non-real-time project orchestration.
- Bridge client and status display.

Must not:
- Host arbitrary native audio plugins in the Godot process.
- Perform DSP in GDScript.
- block or synchronously wait on audio.
- perform filesystem scans or network operations in an audio callback.

### Native audio engine
Use JUCE/C++ (or justify a technically superior compatible choice) for:
- Audio device selection and routing.
- Audio graph, mixer and buses.
- MIDI scheduling and instrument/effect processing.
- VST3 hosting, editor windows and plugin state.
- Recording/playback and export.
- Pitch analysis/correction module integration.
- Session state and plugin parameter/state persistence.

Keep all real-time callback work bounded, allocation-free where practical, and free of network/disk I/O, blocking locks and UI calls.

### Bridge
Keep the existing protocol versioned and loopback-only by default. Extend it compatibly rather than silently changing v1. Use request IDs, acknowledgements, explicit schemas, bounded payloads, validation, reconnect and graceful shutdown. The bridge is a control plane; do not stream raw audio through newline-delimited JSON.

Prefer a local IPC design with authenticated/validated local peer identity where appropriate. If TCP remains, bind only to 127.0.0.1 and validate every message. Never expose the unauthenticated control port to a LAN.

## 6. Plugin compatibility requirements

Create a dedicated Plugin Hub and a native plugin-host subsystem. See docs/PLUGIN-HOSTING-STRATEGY.md.

Minimum product behavior:
- Scan user-selected plugin folders; do not silently scan unrelated directories.
- Start with VST3 x64.
- Treat VST2 as optional and only support it where the user has a legitimate compatible installation and the required SDK/licensing conditions are satisfied.
- Store plugin metadata and scan results; never copy, redistribute, patch, or bypass licensing for third-party binaries.
- Show compatible, failed, blocked, missing-dependency and unsupported states clearly.
- Run scanning and risky plugin instantiation out of the main UI/audio process where feasible.
- Preserve plugin vendor UI when supported.
- Persist plugin identity, format, path reference, parameter state and missing-plugin placeholders in sessions.
- Do not claim that FL Studio native-only plugins can be loaded directly as VSTs. Investigate documented/authorized inter-application workflows instead.

## 7. MixAura AT 007 integration — strict preservation

MixAura AT 007 remains a separate product and source repository. Do not duplicate its DSP or copy its implementation into this repository.

Integration must use a documented, authorized interface or a small adapter added to the MixAura source repository with explicit scope. Preserve:
- Existing parameter IDs.
- DSP behavior.
- Presets and preset compatibility.
- Host automation.
- State serialization.
- Licensing and activation behavior.

Begin with one harmless parameter and prove host automation, state recall, reconnect and shutdown safety before expanding. Do not assume a control name or parameter ID; inspect the actual source and tests.

## 8. Pitch workflow

Build this as a dedicated audio-engine feature/workspace, not a visual-only pitch meter.

Required stages:
1. Input selection and monitoring.
2. Pitch/F0 analysis with confidence and voiced/unvoiced detection.
3. Scale/key selection: automatic suggestion plus explicit manual override.
4. Chromatic, major, minor and user-defined scale support.
5. Editable note lane/pitch curve.
6. Correction amount, speed, transition/smoothing and formant-preservation controls where supported.
7. A/B monitoring, latency reporting and safe bypass.
8. Recording/rendering and session recall.

Never force a guessed key silently. Show uncertainty and allow manual correction. Test latency, artifacts, octave errors, vibrato preservation and silence/unvoiced segments.

## 9. MIDI, instruments, mixer and exports

Implement in this order:
- Audio device setup and a reliable audio engine.
- MIDI input/output and transport clock.
- Piano Roll with note create/move/resize, velocity, quantization, loop and tempo.
- One built-in instrument and one built-in effect as end-to-end vertical slices.
- Mixer channel strips, routing, inserts/sends, meters and automation.
- Recording and non-destructive session timeline.
- Export WAV first, then supported compressed formats, MIDI and stems.

Every control must be connected to real engine state. Clearly mark unavailable features; do not use fake meters or pretend playback.

## 10. FL Studio interoperability

Treat FL Studio as an optional external DAW, not as the core engine dependency.

Support realistic workflows first:
- MIDI file export/import.
- WAV and stem export/import.
- Tempo and time-signature metadata where formats support it.
- Session interchange only when a documented format/API supports the required data.
- Optional control bridge for explicitly supported parameters.

Investigate FL Studio-specific native plugins individually. Do not copy protected plugin files or assume their internal formats are public. If direct hosting is unavailable, offer a legitimate workflow where FL Studio remains the host and SONIVEX communicates through supported mechanisms.

## 11. UX and 3D quality

Retain the current third-person playable studio as the foundation. Improve it incrementally:
- Authored/optimized equipment models and coherent room layout.
- Camera collision, smoothing and station focus transitions.
- Clear interaction prompts and keyboard/gamepad parity.
- Professional dark premium SONIVEX visual language.
- Responsive workspace panels that are usable at 1440x900 and scaled resolutions.
- Audio-device and plugin status visible without interrupting production.
- Settings, remappable controls and saveable user preferences.

The 3D environment must never degrade audio reliability. Allow a low-power visual mode and a way to minimize or pause expensive visual effects while audio continues.

## 12. Required delivery process

Work in small, reviewable commits on a feature branch. Do not force-push or overwrite main. Keep generated imports, binaries, user plugin files, licenses and local builds out of Git.

For each milestone:
1. State the exact files inspected/changed.
2. Implement a real vertical slice, not disconnected mock controls.
3. Run Godot headless import and scene launch.
4. Build native engine and unit tests where applicable.
5. Test bridge protocol and malformed input.
6. Test audio-thread safety and disconnect/shutdown.
7. Report pass/fail with logs and remaining blockers.

Do not claim a milestone passed unless the relevant executable/test was actually run.

## 13. First task for Muse AI

Do not begin by rewriting the project. First:
1. Inspect the full repository, all scripts/scenes/docs, Git history and existing Actions results.
2. Run the current Godot validation workflow or equivalent local commands.
3. Produce a concise audit: existing features, verified runtime behavior, defects, missing pieces and architecture risks.
4. Propose a prioritized implementation plan with dependencies and test criteria.
5. Then implement the highest-value safe improvements on a feature branch, preserving the existing baseline.

The first real product milestone after the audit should be a polished, fully functional station/workspace navigation flow with project settings and reliable save/load foundations. In parallel, define the native audio-engine skeleton and a tested bridge contract. Do not attempt the entire DAW, plugin ecosystem and pitch engine in one untestable change.

## Definition of done

A feature is done only when it has working implementation, test coverage or a documented manual test, correct error handling, persistence where required, and evidence from a real run. UI mockups and documentation alone do not satisfy functional completion.
