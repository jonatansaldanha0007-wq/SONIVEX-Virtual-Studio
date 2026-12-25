# SONIVEX Plugin Hub — Hosting and Compatibility Strategy

## Purpose

Define a safe, legally compliant plugin architecture for SONIVEX Virtual Studio. The goal is to let users use SONIVEX-native processors and compatible plugins already installed on their own machines, without copying or redistributing third-party plugin binaries.

## 1. Separate plugin host from Godot

Godot is the 3D/UI companion. It must not load arbitrary native plugin binaries into the Godot process.

Create a native JUCE/C++ host subsystem, preferably as a separate process/service for scanning and hosting where feasible. This limits the impact of buggy third-party plugins on the 3D shell. The audio engine owns device I/O, routing, plugin instances, parameter state and session processing.

A process boundary is not a complete security sandbox. Clearly document that native plugins execute third-party code with the user's account permissions. Provide user consent, trusted-folder selection, crash recovery and the ability to disable a plugin.

## 2. Format support policy

### VST3 — primary
- Primary third-party format for initial release.
- Scan user-selected standard VST3 locations and custom folders.
- Use the official compatible JUCE hosting path and supported SDK/license terms.
- Record plugin UID, vendor, product name, version, category, input/output channel layout, instrument/effect type and binary path.
- Verify architecture and instantiation before marking usable.
- Support the vendor's native editor when available.

### VST2 — conditional/legacy
- Do not promise universal VST2 support.
- Support only if the build's JUCE/VST2 configuration and applicable Steinberg licensing/SDK conditions permit it.
- Never bundle the VST2 SDK or third-party plugin binaries without authorization.
- Mark VST2 support as optional/legacy and test per plugin.

### FL Studio native-only plugins
- Do not treat FL Studio-native plugins as ordinary VST2/VST3 plugins.
- Do not scrape, copy, patch, reverse engineer, or bypass protection.
- Investigate documented FL Studio integration, supported plugin formats, project exchange, MIDI/audio routing and any authorized control surface mechanism.
- If a native plugin can only run inside FL Studio, keep FL Studio as its host and exchange supported audio/MIDI/control data rather than attempting to load it directly into SONIVEX.

## 3. Plugin Hub user experience

Provide:
- Scan selected folders button.
- Add/remove scan location.
- Rescan selected plugin.
- Search by name/vendor.
- Filter by instrument/effect/format/status.
- Plugin details and compatibility report.
- Favorite/recent lists.
- Enable/disable plugin.
- Open native editor.
- Insert into selected track/bus.
- Missing plugin placeholder on session load.
- Clear failure messages and logs.

Statuses:
- Not scanned
- Scanning
- Compatible
- Loaded
- Missing dependency
- Unsupported format
- Wrong architecture
- Scan failed
- Crashed/disabled
- Missing from session

Do not show a plugin as compatible merely because its file extension exists. Compatibility requires successful metadata discovery and safe instantiation.

## 4. Scanning and crash containment

Scanning must not run in the real-time audio callback or block the Godot main thread.

Recommended flow:
1. User chooses scan locations.
2. Scanner worker/process enumerates candidate binaries.
3. Validate file type, architecture and path.
4. Instantiate in a disposable scanner process when feasible.
5. Collect metadata and validation result.
6. Time out hung scans and terminate only the scanner process.
7. Store a cache keyed by path, file identity/version and plugin UID.
8. Allow rescanning one failed plugin without rescanning everything.

Never execute plugin code just to render a catalog tile. Do not automatically load every plugin on application startup.

## 5. Runtime hosting

- Instantiate plugin on a non-real-time control thread.
- Negotiate sample rate, block size, bus layout and channel count.
- Validate supported channel configurations.
- Use bounded command queues for control-to-audio communication.
- Avoid heap allocations, filesystem/network I/O, UI calls and blocking locks in processBlock/audio callbacks.
- Handle plugin latency and report aggregate latency.
- Handle sample-rate/block-size changes safely.
- Support bypass and remove operations without use-after-free.
- Defer destruction until audio processing no longer references the instance.
- Contain plugin crashes where possible and recover the session with a missing/disabled placeholder.
- Support native plugin UI on the UI thread with correct parent/child window lifetime.
- Preserve plugin state using the format's supported state APIs.

## 6. Session persistence

Persist stable references, not copied binaries:
- Plugin format.
- Plugin UID/vendor/product/version.
- Original binary path as a hint, not a guaranteed identity.
- Track/bus placement and insert order.
- Enabled/bypassed state.
- Parameter state and vendor state blob.
- MIDI/audio routing.
- Plugin latency metadata where appropriate.

When a plugin is missing, do not discard its state. Show a placeholder and let the user relink or replace it.

## 7. Audio graph and routing

Use an explicit graph model:
- Audio input/output devices.
- Tracks and buses.
- Instrument source nodes.
- Audio effect inserts.
- Sends/returns.
- Master bus.
- MIDI routing.
- Sidechain routes where supported.

Validate graph changes before applying them. Avoid graph mutation directly from the audio callback. Use safe graph swaps or equivalent JUCE-supported mechanisms.

## 8. Bridge API boundary

The existing Godot bridge v1 is newline-delimited JSON on loopback and is currently a client scaffold only. It is not a plugin host and it is not an audio transport.

Keep bridge messages small and typed. Add new message types through a versioned schema or a backward-compatible v2 proposal. Use request IDs and acknowledgements. Never send raw audio buffers or plugin binaries through JSON/TCP.

Candidate high-level operations:
- list_devices / device_changed
- list_plugins / scan_progress / scan_result
- create_session / load_session / save_session
- create_track / remove_track
- insert_plugin / remove_plugin
- set_parameter / get_parameter
- transport_play / transport_stop / transport_seek
- midi_event / export_request / export_result
- meter_snapshot (throttled, display-only)

Validate every request, bound message sizes, reject unknown fields/types where appropriate, and keep the listener bound to 127.0.0.1. Do not expose credentials, license keys, raw audio or user documents.

## 9. Pitch correction subsystem boundary

Pitch detection and correction belong in the native audio engine, not in GDScript. Keep analysis separate from correction/rendering.

The UI should receive bounded pitch-frame summaries (timestamp, detected frequency/note, confidence, voiced flag) at a display-appropriate rate. Do not stream full-resolution internal analysis data to the UI.

Allow manual key/scale selection and explicit user override. Automatic key detection is a suggestion, never an unquestionable truth. Include bypass, latency reporting and test cases for vibrato, slides, polyphonic input, noise and unvoiced consonants.

## 10. Acceptance tests

A release candidate must demonstrate:
- Scan a user-selected VST3 folder and display real metadata.
- Reject unsupported architecture/format with a useful reason.
- Load at least one known compatible instrument and one effect.
- Open and close plugin editor safely.
- Process audio with stable levels and no callback blocking.
- Save, close and reopen a session with plugin state restored.
- Handle a missing plugin without losing session data.
- Recover from a scanner timeout/crash.
- Disable a crashing plugin and continue loading the project.
- Verify audio continues if Godot disconnects or closes.
- Verify malformed/oversized bridge messages are rejected.
- Verify no plugin binary is copied or redistributed.
- Verify FL Studio native-only plugins are not falsely advertised as directly hostable.
