extends StaticBody3D

var station_id: String = ""
var station_title: String = ""

func setup(id: String, title: String, tint: Color) -> void:
	station_id = id
	station_title = title
	set_meta("station_id", station_id)
	set_meta("station_title", station_title)

	var equipment_material := _material(tint, 0.12)
	var dark_material := _material(Color(0.025, 0.04, 0.065))
	var screen_material := _material(tint.darkened(0.55), 0.8, tint * 0.7)

	_add_box("EquipmentBody", Vector3(1.45, 1.15, 0.9), Vector3(0, 0.62, 0), equipment_material)
	var shape := BoxShape3D.new()
	shape.size = Vector3(1.8, 1.8, 1.25)
	var collision := CollisionShape3D.new()
	collision.shape = shape
	collision.position.y = 0.9
	add_child(collision)

	_add_box("DeskSurface", Vector3(2.0, 0.12, 1.25), Vector3(0, 1.28, 0.05), dark_material)
	_add_box("DisplayFrame", Vector3(0.95, 0.62, 0.09), Vector3(0, 1.78, -0.39), dark_material)
	_add_box("DisplayGlow", Vector3(0.82, 0.48, 0.025), Vector3(0, 1.79, -0.335), screen_material)
	_add_box("ControlPanel", Vector3(1.15, 0.07, 0.36), Vector3(0, 1.39, 0.34), equipment_material)

	for knob_index in range(5):
		var knob := MeshInstance3D.new()
		var knob_mesh := CylinderMesh.new()
		knob_mesh.top_radius = 0.065
		knob_mesh.bottom_radius = 0.075
		knob_mesh.height = 0.07
		knob.mesh = knob_mesh
		knob.position = Vector3(-0.43 + knob_index * 0.215, 1.47, 0.34)
		knob.material_override = screen_material
		add_child(knob)

	var label := Label3D.new()
	label.text = station_title
	label.position = Vector3(0.0, 2.25, 0.0)
	label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	label.font_size = 42
	label.modulate = Color(0.75, 0.9, 1.0)
	label.outline_size = 8
	add_child(label)

	var marker := MeshInstance3D.new()
	var marker_mesh := SphereMesh.new()
	marker_mesh.radius = 0.09
	marker_mesh.height = 0.18
	marker.mesh = marker_mesh
	var marker_material := _material(tint.lightened(0.35), 1.0, tint)
	marker.material_override = marker_material
	marker.position = Vector3(0.0, 2.05, 0.0)
	add_child(marker)

func _material(tint: Color, metallic: float = 0.35, glow: Color = Color.BLACK) -> StandardMaterial3D:
	var material := StandardMaterial3D.new()
	material.albedo_color = tint
	material.metallic = metallic
	material.roughness = 0.32
	if glow != Color.BLACK:
		material.emission_enabled = true
		material.emission = glow
	return material

func _add_box(label: String, dimensions: Vector3, at: Vector3, material: Material) -> void:
	var visual := MeshInstance3D.new()
	visual.name = label
	var mesh := BoxMesh.new()
	mesh.size = dimensions
	visual.mesh = mesh
	visual.position = at
	visual.material_override = material
	add_child(visual)
