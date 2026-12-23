extends Node3D
class_name SanctuaryElder
## Elder Tala of the Keepers of the Whispering Valley — welcoming Pappy into
## the peaceful hidden civilization after he decodes all four ancient hieroglyphics.

var _label: Label3D


func _ready() -> void:
	add_to_group("sanctuary_elders")
	_build_elder_model()
	CavernManager.mystery_updated.connect(_refresh_label)
	_refresh_label()


func _build_elder_model() -> void:
	var skin_mat := MeshFactory.make_mat(Color(0.68, 0.47, 0.34), 0.82)
	var robe_mat := MeshFactory.make_mat(Color(0.76, 0.36, 0.20), 0.86)
	var turquoise_mat := MeshFactory.make_mat(Color(0.18, 0.72, 0.74), 0.35, 0.2)
	var hair_mat := MeshFactory.make_mat(Color(0.84, 0.84, 0.86), 0.85)
	var wood_mat := MeshFactory.make_mat(Color(0.42, 0.28, 0.16), 0.88)

	# Woven terracotta tunic & turquoise ceremonial sash
	MeshFactory.add_cyl(self, 0.28, 0.42, 1.38, Vector3(0.0, 0.70, 0.0), robe_mat)
	MeshFactory.add_box(self, Vector3(0.64, 0.18, 0.44), Vector3(0.0, 1.18, 0.0), turquoise_mat)
	MeshFactory.add_sphere(self, 0.20, Vector3(0.0, 1.62, 0.0), skin_mat)
	# Silver braided hair & turquoise headband
	MeshFactory.add_cyl(self, 0.21, 0.21, 0.07, Vector3(0.0, 1.72, 0.0), turquoise_mat)
	MeshFactory.add_box(self, Vector3(0.12, 0.48, 0.12), Vector3(-0.18, 1.40, 0.10), hair_mat)
	MeshFactory.add_box(self, Vector3(0.12, 0.48, 0.12), Vector3(0.18, 1.40, 0.10), hair_mat)
	# Carved cedar walking staff
	MeshFactory.add_cyl(self, 0.035, 0.04, 1.95, Vector3(0.42, 0.98, -0.15), wood_mat)

	_label = Label3D.new()
	_label.font_size = 30
	_label.pixel_size = 0.012
	_label.outline_size = 8
	_label.position = Vector3(0.0, 2.35, 0.0)
	_label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	add_child(_label)


func get_display_prompt() -> String:
	if CavernManager.elder_blessing_claimed:
		return "[E] Speak with Elder Tala (Keeper of the Whispering Valley)"
	return "[E] Greet Elder Tala & Receive the Whispering Valley Blessing!"


func interact() -> void:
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
