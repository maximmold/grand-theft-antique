extends Node3D
class_name SanctuaryElder
## Elder Tala of the Keepers of the Whispering Valley — sculpted stylized rig
## with warm animated breathing, welcoming gesture, carved glowing turquoise staff,
## and gentle head-look toward Pappy.

var _label: Label3D
var _body_root: Node3D
var _head_pivot: Node3D
var _left_arm: Node3D
var _right_arm: Node3D
var _time: float = 0.0
var _greet_timer: float = 0.0


func _ready() -> void:
	add_to_group("sanctuary_elders")
	_build_elder_model()
	CavernManager.mystery_updated.connect(_refresh_label)
	_refresh_label()


func _build_elder_model() -> void:
	var skin_mat := MaterialLibrary.make_toon(Color(0.68, 0.47, 0.34), 0.78, 0.0, true, 0.010, "grain", 4.5, 0.06, 0.25)
	var robe_mat := MaterialLibrary.make_toon(Color(0.76, 0.36, 0.20), 0.84, 0.0, true, 0.012, "fabric", 5.0, 0.08, 0.28)
	var shawl_mat := MaterialLibrary.make_toon(Color(0.92, 0.84, 0.68), 0.84, 0.0, true, 0.010, "fabric", 6.0, 0.08, 0.24)
	var turquoise_mat := MaterialLibrary.make_toon(Color(0.18, 0.76, 0.78), 0.28, 0.22, true, 0.008, "grain", 3.5, 0.05, 0.45, Color(0.18, 0.82, 0.84), 0.55)
	var hair_mat := MaterialLibrary.make_toon(Color(0.86, 0.86, 0.88), 0.84, 0.0, true, 0.009, "grain", 7.0, 0.07, 0.25)
	var wood_mat := MaterialLibrary.make_toon(Color(0.42, 0.26, 0.14), 0.82, 0.0, true, 0.009, "wood", 3.5, 0.12, 0.20)
	var eye_mat := MeshFactory.make_mat(Color(0.12, 0.10, 0.10), 0.2)

	_body_root = Node3D.new()
	_body_root.name = "ElderRig"
	add_child(_body_root)

	# Lathed graceful woven terracotta tunic & ceremonial turquoise/cream shawl
	var robe_prof: Array[Vector2] = [
		Vector2(0.44, 0.0), Vector2(0.40, 0.45), Vector2(0.32, 0.92),
		Vector2(0.34, 1.24), Vector2(0.24, 1.44), Vector2(0.12, 1.48), Vector2(0.0, 1.48),
	]
	MeshFactory.add_lathe(_body_root, robe_prof, Vector3.ZERO, robe_mat, 22)
	var shawl_prof: Array[Vector2] = [
		Vector2(0.39, 1.06), Vector2(0.37, 1.32), Vector2(0.26, 1.45), Vector2(0.13, 1.49),
	]
	MeshFactory.add_lathe(_body_root, shawl_prof, Vector3.ZERO, shawl_mat, 20)
	MeshFactory.add_torus(_body_root, 0.14, 0.19, Vector3(0.0, 1.44, 0.0), turquoise_mat)
	MeshFactory.add_torus(_body_root, 0.30, 0.35, Vector3(0.0, 0.92, 0.0), turquoise_mat)

	# Sculpted Head, warm face, silver braided hair & beaded turquoise headband
	_head_pivot = Node3D.new()
	_head_pivot.position = Vector3(0.0, 1.56, 0.0)
	_body_root.add_child(_head_pivot)
	MeshFactory.add_cyl(_head_pivot, 0.075, 0.088, 0.14, Vector3(0.0, -0.02, 0.0), skin_mat, Vector3.ZERO, "", 14)
	MeshFactory.add_sphere(_head_pivot, 0.185, Vector3(0.0, 0.12, 0.0), skin_mat, Vector3(0.92, 1.08, 0.98))
	MeshFactory.add_capsule(_head_pivot, 0.020, 0.07, Vector3(0.0, 0.11, 0.175), skin_mat, Vector3(-20.0, 0.0, 0.0))
	for sx in [-0.058, 0.058]:
		MeshFactory.add_sphere(_head_pivot, 0.016, Vector3(sx, 0.15, 0.165), eye_mat)
	MeshFactory.add_torus(_head_pivot, 0.165, 0.198, Vector3(0.0, 0.21, 0.0), turquoise_mat)
	# Silver hair crown & Twin Braids draping forward
	MeshFactory.add_sphere(_head_pivot, 0.19, Vector3(0.0, 0.18, -0.04), hair_mat, Vector3(1.02, 0.85, 1.05))
	for sx in [-0.155, 0.155]:
		MeshFactory.add_capsule(_head_pivot, 0.055, 0.56, Vector3(sx, -0.10, 0.05), hair_mat, Vector3(10.0, 0.0, sx * 35.0))

	# Articulated Arms + Carved Cedar Walking Staff with Glowing Turquoise Tip
	_left_arm = Node3D.new()
	_left_arm.position = Vector3(-0.34, 1.36, 0.0)
	_body_root.add_child(_left_arm)
	MeshFactory.add_capsule(_left_arm, 0.08, 0.48, Vector3(0.0, -0.22, 0.0), robe_mat, Vector3(0.0, 0.0, 12.0))
	MeshFactory.add_sphere(_left_arm, 0.06, Vector3(-0.05, -0.46, 0.0), skin_mat)

	_right_arm = Node3D.new()
	_right_arm.position = Vector3(0.34, 1.36, 0.0)
	_right_arm.rotation_degrees = Vector3(-35.0, 0.0, -10.0)
	_body_root.add_child(_right_arm)
	MeshFactory.add_capsule(_right_arm, 0.08, 0.48, Vector3(0.0, -0.22, 0.0), robe_mat)
	MeshFactory.add_sphere(_right_arm, 0.06, Vector3(0.0, -0.46, 0.0), skin_mat)

	# Carved cedar staff held alongside Elder Tala
	MeshFactory.add_cyl(_body_root, 0.032, 0.040, 2.02, Vector3(0.46, 1.01, 0.26), wood_mat, Vector3.ZERO, "", 12)
	MeshFactory.add_sphere(_body_root, 0.095, Vector3(0.46, 2.08, 0.26), turquoise_mat, Vector3(0.85, 1.35, 0.85))

	_label = Label3D.new()
	_label.font_size = 30
	_label.pixel_size = 0.012
	_label.outline_size = 8
	_label.position = Vector3(0.0, 2.48, 0.0)
	_label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	add_child(_label)


func _process(delta: float) -> void:
	_time += delta
	_greet_timer = maxf(_greet_timer - delta, 0.0)

	if _body_root != null:
		_body_root.scale.y = 1.0 + sin(_time * 1.9) * 0.012

	# Warm welcoming hand wave on greet + subtle breathing sway
	if _left_arm != null:
		var greet_w := sin(clampf(_greet_timer / 1.4, 0.0, 1.0) * PI)
		_left_arm.rotation.x = lerpf(_left_arm.rotation.x, -0.15 - greet_w * 1.35 + sin(_time * 4.5) * 0.14 * greet_w, clampf(delta * 8.0, 0.0, 1.0))
		_left_arm.rotation.z = lerpf(_left_arm.rotation.z, 0.12 + greet_w * 0.45, clampf(delta * 8.0, 0.0, 1.0))

	# Gently look toward Pappy when nearby
	if _head_pivot != null:
		var target_yaw := sin(_time * 0.6) * 0.08
		for node in get_tree().get_nodes_in_group("pappy"):
			if node is Node3D:
				var n3d := node as Node3D
				var d := global_position.distance_to(n3d.global_position)
				if d < 12.0:
					var rel := n3d.global_position - global_position
					target_yaw = clampf(atan2(rel.x, rel.z), -0.85, 0.85)
		_head_pivot.rotation.y = lerpf(_head_pivot.rotation.y, target_yaw, clampf(delta * 5.0, 0.0, 1.0))


func get_display_prompt() -> String:
	if CavernManager.elder_blessing_claimed:
		return "[E] Speak with Elder Tala (Keeper of the Whispering Valley)"
	return "[E] Greet Elder Tala & Receive the Whispering Valley Blessing!"


func interact() -> void:
	_greet_timer = 1.4
	CavernManager.claim_elder_blessing()
	_refresh_label()


func _refresh_label() -> void:
	if _label == null:
		return
	if CavernManager.elder_blessing_claimed:
		_label.text = "ELDER TALA\nFriend of Pappy [E]"
		_label.modulate = Color(0.60, 0.96, 0.78)
	else:
		_label.text = "✨ ELDER TALA\nKeeper of the Hidden Valley [E]"
		_label.modulate = Color(1.0, 0.88, 0.34)
