# SONIVEX Virtual Studio — Implementation and QA checklist

## Local setup (Windows PowerShell)

```powershell
git clone https://github.com/jonatansaldanha0007-wq/SONIVEX-Virtual-Studio.git
cd SONIVEX-Virtual-Studio
godot --editor --path .
```

Use Godot 4.3 or newer, standard desktop build. No external 3D asset pack is required for the procedural prototype.

## First-run verification

1. Open the project and allow the filesystem scan/import to finish.
2. Run the project (F6/F5).
3. Confirm the room, visible avatar, third-person camera, five equipment stations, and HUD appear.
4. Walk into the room and verify collision prevents leaving through the walls.
5. Move the mouse and verify camera look; press Esc to release/capture the cursor.
6. Use E while aiming at each station; verify the correct station title and description.
7. Close each station panel and verify mouse capture returns.
8. Test jump and a connected gamepad.
9. Run without the plugin endpoint; the studio must remain usable and show the bridge as disconnected.
10. Close the application and verify it exits without hanging.

## Regression rules

- Do not add audio DSP to the Godot project.
- Do not put TCP/socket work, disk I/O, blocking locks, or memory-heavy work in the VST3 audio callback.
- Do not copy MixAura AT 007 engine/DSP into this repository.
- Do not rename existing MixAura parameter IDs or alter presets, automation, audio behavior, or licensing as part of studio work.
- Keep the bridge bound to 127.0.0.1; validate protocol version, message size, message type, parameter ID, and numeric range.
- Treat station controls as visual-only until the matching JUCE endpoint is implemented and tested.
- Keep commits small; run the Godot import and scene smoke workflow after every scene/controller change.

## Suggested implementation sequence

1. Stabilize Godot prototype and controller.
2. Improve station interaction and camera transitions.
3. Design the JUCE bridge worker in the separate MixAura repository.
4. Connect one harmless parameter and verify automation/state restoration.
5. Expand to more controls only after reconnect and audio-thread safety tests pass.
6. Add third-party plugin workflows without copying or redistributing plugin binaries.
