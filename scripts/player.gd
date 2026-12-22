extends CharacterBody3D

signal station_interacted(station: Node)

@export var move_speed: float = 5.0
@export var jump_velocity: float = 4.5
@export var mouse_sensitivity: float = 0.0025
@export var camera_distance: float = 5.2

var gravity: float = ProjectSettings.get_setting("physics/3d/default_gravity")
var camera_pivot: Node3D
var camera: Camera3D
var avatar_visual: Node3D
var pitch: float = deg_to_rad(-8.0)

func _ready() -> void:
	_add_input_action("move_left", [_key(KEY_A), _key(KEY_LEFT), _joy_axis(JOY_AXIS_LEFT_X, -1.0)])
	_add_input_action("move_right", [_key(KEY_D), _key(KEY_RIGHT), _joy_axis(JOY_AXIS_LEFT_X, 1.0)])
	_add_input_action("move_forward", [_key(KEY_W), _key(KEY_UP), _joy_axis(JOY_AXIS_LEFT_Y, -1.0)])
	_add_input_action("move_back", [_key(KEY_S), _key(KEY_DOWN), _joy_axis(JOY_AXIS_LEFT_Y, 1.0)])
	_add_input_action("jump", [_key(KEY_SPACE), _joy_button(JOY_BUTTON_B)])
	_add_input_action("interact", [_key(KEY_E), _joy_button(JOY_BUTTON_A)])
	_add_input_action("toggle_mouse", [_key(KEY_ESCAPE)])

	var capsule := CapsuleShape3D.new()
	capsule.radius = 0.38
	capsule.height = 1.8
	var collision := CollisionShape3D.new()
	collision.shape = capsule
	collision.position.y = 0.9
	add_child(collision)

	_build_avatar()
	camera_pivot = Node3D.new()
	camera_pivot.position = Vector3(0.0, 1.5, 0.0)
	camera_pivot.rotation.x = pitch
	add_child(camera_pivot)
	camera = Camera3D.new()
	camera.position = Vector3(0.0, 0.65, camera_distance)
	camera.current = true
	camera.fov = 72.0
	camera_pivot.add_child(camera)
	Input.mouse_mode = Input.MOUSE_MODE_CAPTURED

func _build_avatar() -> void:
	avatar_visual = Node3D.new()
	avatar_visual.name = "SONIVEXAvatar"
	add_child(avatar_visual)
	var body_material := _avatar_material(Color(0.055, 0.16, 0.27), Color(0.02, 0.12, 0.22))
	var accent_material := _avatar_material(Color(0.08, 0.68, 1.0), Color(0.02, 0.28, 0.65))
	var face_material := _avatar_material(Color(0.72, 0.49, 0.34))
	_add_capsule_visual("Torso", 0.52, 0.95, Vector3(0, 1.08, 0), body_material)
	_add_sphere_visual("Head", 0.23, Vector3(0, 1.78, 0), face_material)
	_add_capsule_visual("LeftArm", 0.13, 0.78, Vector3(-0.48, 1.08, 0), body_material, Vector3(0, 0, -0.12))
	_add_capsule_visual("RightArm", 0.13, 0.78, Vector3(0.48, 1.08, 0), body_material, Vector3(0, 0, 0.12))
	_add_capsule_visual("LeftLeg", 0.15, 0.78, Vector3(-0.18, 0.42, 0), body_material)
	_add_capsule_visual("RightLeg", 0.15, 0.78, Vector3(0.18, 0.42, 0), body_material)
	_add_box_visual("ChestAccent", Vector3(0.34, 0.08, 0.035), Vector3(0, 1.28, -0.255), accent_material)

func _avatar_material(tint: Color, glow: Color = Color.BLACK) -> StandardMaterial3D:
	var material := StandardMaterial3D.new()
	material.albedo_color = tint
	material.metallic = 0.18
	material.roughness = 0.48
	if glow != Color.BLACK:
		material.emission_enabled = true
		material.emission = glow
	return material

func _add_capsule_visual(label: String, radius: float, height: float, at: Vector3, material: Material, tilt: Vector3 = Vector3.ZERO) -> void:
	var visual := MeshInstance3D.new()
	visual.name = label
	var mesh := CapsuleMesh.new()
	mesh.radius = radius
	mesh.height = height
	visual.mesh = mesh
	visual.position = at
	visual.rotation = tilt
	visual.material_override = material
	avatar_visual.add_child(visual)

func _add_sphere_visual(label: String, radius: float, at: Vector3, material: Material) -> void:
	var visual := MeshInstance3D.new()
	visual.name = label
	var mesh := SphereMesh.new()
	mesh.radius = radius
	mesh.height = radius * 2.0
	visual.mesh = mesh
	visual.position = at
	visual.material_override = material
	avatar_visual.add_child(visual)

func _add_box_visual(label: String, dimensions: Vector3, at: Vector3, material: Material) -> void:
	var visual := MeshInstance3D.new()
	visual.name = label
	var mesh := BoxMesh.new()
	mesh.size = dimensions
	visual.mesh = mesh
	visual.position = at
	visual.material_override = material
	avatar_visual.add_child(visual)

func _physics_process(delta: float) -> void:
	if not is_on_floor():
		velocity.y -= gravity * delta
	elif Input.is_action_just_pressed("jump"):
		velocity.y = jump_velocity

	var input_vector := Input.get_vector("move_left", "move_right", "move_forward", "move_back")
	var direction := (global_transform.basis * Vector3(input_vector.x, 0.0, input_vector.y)).normalized()
	if direction.length() > 0.01:
		velocity.x = direction.x * move_speed
		velocity.z = direction.z * move_speed
	else:
		velocity.x = move_toward(velocity.x, 0.0, move_speed * 7.0 * delta)
		velocity.z = move_toward(velocity.z, 0.0, move_speed * 7.0 * delta)
	move_and_slide()

func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("toggle_mouse"):
		Input.mouse_mode = Input.MOUSE_MODE_VISIBLE if Input.mouse_mode == Input.MOUSE_MODE_CAPTURED else Input.MOUSE_MODE_CAPTURED
		get_viewport().set_input_as_handled()
	elif event is InputEventMouseButton and event.pressed and Input.mouse_mode == Input.MOUSE_MODE_VISIBLE:
		Input.mouse_mode = Input.MOUSE_MODE_CAPTURED
	elif event is InputEventMouseMotion and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
		rotate_y(-event.relative.x * mouse_sensitivity)
		pitch = clampf(pitch - event.relative.y * mouse_sensitivity, deg_to_rad(-55.0), deg_to_rad(20.0))
		camera_pivot.rotation.x = pitch
	elif event.is_action_pressed("interact"):
		_interact()
		get_viewport().set_input_as_handled()

func _interact() -> void:
	var origin := camera.global_position
	var direction := -camera.global_transform.basis.z
	var query := PhysicsRayQueryParameters3D.create(origin, origin + direction * 5.0)
	query.exclude = [get_rid()]
	var hit := get_world_3d().direct_space_state.intersect_ray(query)
	if hit.is_empty():
		return
	var collider: Object = hit.get("collider")
	if collider is Node and collider.has_meta("station_id"):
		station_interacted.emit(collider)

func _add_input_action(action_name: String, events: Array[InputEvent]) -> void:
	if not InputMap.has_action(action_name):
		InputMap.add_action(action_name)
	for event in events:
		InputMap.action_add_event(action_name, event)

func _joy_button(button: JoyButton) -> InputEventJoypadButton:
	var event := InputEventJoypadButton.new()
	event.button_index = button
	return event

func _joy_axis(axis: JoyAxis, value: float) -> InputEventJoypadMotion:
	var event := InputEventJoypadMotion.new()
	event.axis = axis
	event.axis_value = value
	return event

func _key(code: Key) -> InputEventKey:
	var event := InputEventKey.new()
	event.physical_keycode = code
	return event
