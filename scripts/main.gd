extends Node3D

const PlayerScript = preload("res://scripts/player.gd")
const StationScript = preload("res://scripts/station.gd")
const HudScript = preload("res://scripts/hud.gd")
const BridgeScript = preload("res://scripts/bridge_client.gd")

var hud: CanvasLayer
var player: CharacterBody3D
var bridge: Node

func _ready() -> void:
	_build_lighting()
	_build_room()
	_build_stations()
	_build_player()
	_build_hud()
	_build_bridge()

func _build_lighting() -> void:
	var world_environment := WorldEnvironment.new()
	var environment := Environment.new()
	environment.background_mode = Environment.BG_COLOR
	environment.background_color = Color(0.018, 0.026, 0.045)
	environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	environment.ambient_light_color = Color(0.32, 0.42, 0.58)
	environment.ambient_light_energy = 0.7
	world_environment.environment = environment
	add_child(world_environment)

	var light := DirectionalLight3D.new()
	light.rotation_degrees = Vector3(-52, -28, 0)
	light.light_energy = 1.2
	light.shadow_enabled = true
	add_child(light)

	var accent := OmniLight3D.new()
	accent.position = Vector3(0, 3.5, -2.5)
	accent.light_color = Color(0.08, 0.38, 1.0)
	accent.light_energy = 2.0
	accent.omni_range = 10.0
	add_child(accent)

func _build_room() -> void:
	_add_box(Vector3(0, -0.25, 0), Vector3(18, 0.5, 16), Color(0.055, 0.075, 0.11), true)
	_add_box(Vector3(0, 2.5, -8), Vector3(18, 5, 0.3), Color(0.035, 0.05, 0.08), true)
	_add_box(Vector3(-9, 2.5, 0), Vector3(0.3, 5, 16), Color(0.035, 0.05, 0.08), true)
	_add_box(Vector3(9, 2.5, 0), Vector3(0.3, 5, 16), Color(0.035, 0.05, 0.08), true)
	_add_box(Vector3(0, 2.5, 8), Vector3(18, 5, 0.3), Color(0.035, 0.05, 0.08), true)

	var title := Label3D.new()
	title.text = "SONIVEX  •  VIRTUAL STUDIO"
	title.position = Vector3(0, 3.8, -7.78)
	title.font_size = 72
	title.modulate = Color(0.25, 0.72, 1.0)
	title.outline_size = 8
	add_child(title)

	for x in [-6.0, -3.0, 0.0, 3.0, 6.0]:
		_add_box(Vector3(x, 0.015, 0), Vector3(0.025, 0.02, 14), Color(0.08, 0.22, 0.34), false)

func _build_stations() -> void:
	var stations := [
		{"id": "mixer", "title": "MIXER", "position": Vector3(-5.8, 0, -3.8), "color": Color(0.08, 0.42, 0.95)},
		{"id": "synth", "title": "SYNTH", "position": Vector3(-2.9, 0, -3.8), "color": Color(0.45, 0.2, 0.9)},
		{"id": "drums", "title": "DRUMS", "position": Vector3(0, 0, -3.8), "color": Color(0.08, 0.68, 0.55)},
		{"id": "microphone", "title": "MIC / REC", "position": Vector3(2.9, 0, -3.8), "color": Color(0.9, 0.42, 0.12)},
		{"id": "mixaura", "title": "MIXAURA AT 007", "position": Vector3(5.8, 0, -3.8), "color": Color(0.1, 0.72, 1.0)}
	]
	for data in stations:
		var station := StaticBody3D.new()
		station.set_script(StationScript)
		station.position = data["position"]
		add_child(station)
		station.call("setup", data["id"], data["title"], data["color"])

func _build_player() -> void:
	player = CharacterBody3D.new()
	player.set_script(PlayerScript)
	player.position = Vector3(0, 0.15, 3.8)
	add_child(player)
	player.connect("station_interacted", _on_station_interacted)

func _build_hud() -> void:
	hud = HudScript.new()
	add_child(hud)

func _build_bridge() -> void:
	bridge = Node.new()
	bridge.set_script(BridgeScript)
	bridge.name = "LocalPluginBridge"
	add_child(bridge)
	bridge.connect("connection_changed", _on_bridge_connection_changed)
	bridge.connect("bridge_error", _on_bridge_error)

func _on_bridge_connection_changed(connected: bool) -> void:
	hud.call("set_bridge_status", connected)

func _on_bridge_error(message: String) -> void:
	push_warning(message)

func _on_station_interacted(station: Node) -> void:
	var station_id := str(station.get_meta("station_id", ""))
	var station_title := str(station.get_meta("station_title", "Estação"))
	hud.call("show_station", station_id, station_title)
	bridge.call("send_message", {"type": "station_focus", "station_id": station_id})

func _add_box(box_position: Vector3, box_size: Vector3, tint: Color, collision_enabled: bool) -> void:
	var body := StaticBody3D.new()
	body.position = box_position
	add_child(body)
	var mesh_instance := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = box_size
	mesh_instance.mesh = mesh
	var material := StandardMaterial3D.new()
	material.albedo_color = tint
	material.metallic = 0.35
	material.roughness = 0.55
	mesh_instance.material_override = material
	body.add_child(mesh_instance)
	if collision_enabled:
		var shape := BoxShape3D.new()
		shape.size = box_size
		var collision := CollisionShape3D.new()
		collision.shape = shape
		body.add_child(collision)
