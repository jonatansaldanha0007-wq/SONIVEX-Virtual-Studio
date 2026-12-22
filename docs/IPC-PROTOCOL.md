# SONIVEX Local Bridge Protocol v1

Status: implementation contract for the Godot companion. The JUCE/VST3 endpoint is a separate follow-up change in the MixAura AT 007 repository.

## Transport and safety

- TCP client connects only to loopback by default: `127.0.0.1:37841`.
- Messages are UTF-8 JSON objects, one object per line (newline-delimited JSON).
- Maximum inbound buffer: 64 KiB. Maximum outbound message: 8 KiB.
- Every message includes `protocol: 1`. Unknown versions are rejected.
- The bridge is optional. Studio operation must continue when the plugin is absent.
- The JUCE endpoint must own networking on a non-audio thread. The audio callback must never perform socket I/O, wait on locks, allocate for network messages, or depend on the companion process.
- Bind the server to loopback only. Do not expose this unauthenticated local control endpoint to a LAN or public interface.
- Validate message type, parameter IDs, ranges, and request IDs on both sides.

## Handshake and heartbeat

Client to plugin:

```json
{"type":"hello","protocol":1,"client":"SONIVEX Virtual Studio","client_version":"0.1.0"}
{"type":"ping","protocol":1}
```

Plugin to client:

```json
{"type":"hello_ack","protocol":1,"plugin":"SONIVEX MixAura AT 007","plugin_version":"..."}
{"type":"pong","protocol":1}
```

## Parameter control

Client to plugin:

```json
{"type":"set_parameter","protocol":1,"request_id":1,"id":"mix_amount","value":0.5}
{"type":"get_parameter","protocol":1,"request_id":2,"id":"mix_amount"}
```

Plugin to client:

```json
{"type":"parameter","protocol":1,"request_id":2,"id":"mix_amount","value":0.5}
{"type":"ack","protocol":1,"request_id":1,"ok":true}
{"type":"error","protocol":1,"request_id":1,"code":"unknown_parameter","message":"Unknown parameter ID"}
```

Values in this initial contract are normalized to the inclusive range 0.0–1.0. The JUCE adapter must map stable, existing JUCE parameter IDs to normalized values; it must not rename IDs, change DSP, or write directly to DSP-owned state from the network thread. Parameter changes must be marshalled through the plugin's safe parameter/host-notification mechanism.

## Station events

The companion may later send a station focus event:

```json
{"type":"station_focus","protocol":1,"station_id":"mixaura"}
```

This event is informational and must not trigger audio processing by itself.

## Disconnect and recovery

- The companion retries loopback connection every two seconds.
- Missing plugin, plugin unload, DAW shutdown, or companion exit must not interrupt audio.
- The plugin must stop its bridge worker cleanly and must not block the audio thread during shutdown.
- No credentials, license keys, audio buffers, or user data are sent over this bridge.

## Required validation before enabling live controls

1. Protocol version mismatch is rejected.
2. Malformed and oversized lines are rejected safely.
3. Unknown parameter IDs are rejected.
4. Values outside 0–1 are clamped or rejected consistently.
5. Disconnect/reconnect does not crash or stall the DAW.
6. Host automation and preset/state recall remain authoritative and correct.
7. Audio callback has no network calls, blocking locks, or IPC allocations.
