extends StaticBody3D

var station_id: String = ""
var station_title: String = ""

func setup(id: String, title: String, tint: Color) -> void:
	station_id = id
	station_title = title
	set_meta("station_id", station_id)
	set_meta("station_title", station_title)

	var mesh_instance := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = Vector3(1.45, 1.15, 0.9)
	mesh_instance.mesh = mesh
	var material := StandardMaterial3D.new()
	material.albedo_color = tint
	material.metallic = 0.55
	material.roughness = 0.28
	mesh_instance.material_override = material
	mesh_instance.position.y = 0.62
	add_child(mesh_instance)

	var shape := BoxShape3D.new()
	shape.size = Vector3(1.45, 1.15, 0.9)
	var collision := CollisionShape3D.new()
	collision.shape = shape
	collision.position.y = 0.62
	add_child(collision)

	var label := Label3D.new()
	label.text = station_title
	label.position = Vector3(0.0, 1.55, 0.0)
	label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	label.font_size = 48
	label.modulate = Color(0.75, 0.9, 1.0)
	add_child(label)

	var marker := MeshInstance3D.new()
	var marker_mesh := SphereMesh.new()
	marker_mesh.radius = 0.09
	marker_mesh.height = 0.18
	marker.mesh = marker_mesh
	var marker_material := StandardMaterial3D.new()
	marker_material.albedo_color = tint.lightened(0.35)
	marker_material.emission_enabled = true
	marker_material.emission = tint
	marker.material_override = marker_material
	marker.position = Vector3(0.0, 1.35, 0.0)
	add_child(marker)
