# Bridge implementation status

## Delivered in this repository

- Godot TCP client targeting loopback only by default.
- Newline-delimited JSON framing with protocol version 1.
- Bounded receive/send sizes and malformed-message checks.
- Automatic reconnect and heartbeat.
- Handshake, parameter get/set request helpers, and parameter update signals.
- Optional connection: the 3D companion continues to work when no plugin endpoint is present.

## Not yet delivered

The matching JUCE/VST3 server is not implemented here because the MixAura AT 007 source is maintained in a separate repository. Do not create a duplicate plugin or copy its DSP into this project.

The next JUCE-side change must:
- Run the TCP server on a dedicated worker/thread, bound to 127.0.0.1 only.
- Marshal parameter requests to the plugin's existing parameter API safely.
- Preserve all existing parameter IDs, presets, automation, DSP and license behavior.
- Never access sockets, wait on locks, or allocate network data in the audio callback.
- Be tested in the real Windows VST3 build and in FL Studio.

Until that endpoint is implemented and tested, the Godot client will show as disconnected and station controls are not live.
