extends Node3D
class_name HieroglyphPanel
## Ancient carved limestone hieroglyphic/petroglyph wall panel inside Whispering Hollow Cavern.
## Pappy inspects each panel with his 10x jeweler's loupe ([E]) to decode the next clue
## toward the hidden living civilization.

@export var clue_id: String = "glyph_1_three_peaks"

var _glow_light: OmniLight3D
var _glyph_meshes: Array[MeshInstance3D] = []
var _label: Label3D
var _time: float = 0.0


func _ready() -> void:
	add_to_group("hieroglyphs")
	_build_carved_stone_panel()
	CavernManager.mystery_updated.connect(_refresh_state)
	_refresh_state()


func _process(delta: float) -> void:
	_time += delta
	if _glow_light != null:
		var base_energy := 2.4 if CavernManager.is_clue_decoded(clue_id) else 1.25
		_glow_light.light_energy = base_energy + sin(_time * 2.8) * 0.28


func _build_carved_stone_panel() -> void:
	var stone_mat := MaterialLibrary.make_surface("stone", Color(0.32, 0.27, 0.22), 0.94, 0.0, 0.65, 0.85)
	var glyph_mat := MaterialLibrary.make_toon(Color(0.96, 0.74, 0.22), 0.28, 0.25, true, 0.008, "grain", 3.0, 0.06, 0.45, Color(0.98, 0.70, 0.16), 1.65)

	# Carved monolithic cave stone slab with sculpted boulder base & framing stones
	MeshFactory.add_box(self, Vector3(3.2, 2.8, 0.55), Vector3(0.0, 1.5, 0.0), stone_mat)
	MeshFactory.add_boulder(self, 0.85, Vector3(1.1, 0.75, 0.9), Vector3(-1.75, 0.45, 0.10), stone_mat, 19)
	MeshFactory.add_boulder(self, 0.85, Vector3(1.1, 0.75, 0.9), Vector3(1.75, 0.45, 0.10), stone_mat, 27)
	MeshFactory.add_boulder(self, 0.95, Vector3(2.1, 0.55, 0.8), Vector3(0.0, 2.95, 0.0), stone_mat, 33)

	var data: Dictionary = CavernManager.clues_by_id.get(clue_id, {})
	var sym: String = data.get("symbol_type", "three_peaks")

	# Raise distinctive 3D carved glowing hieroglyphic reliefs on the front (+Z) face
	match sym:
		"three_peaks":
			# Three mountain peaks + radiant sun above
			_glyph_meshes.append(MeshFactory.add_box(self, Vector3(0.9, 0.10, 0.10), Vector3(-0.75, 1.1, 0.30), glyph_mat, Vector3(0.0, 0.0, 50.0)))
			_glyph_meshes.append(MeshFactory.add_box(self, Vector3(0.9, 0.10, 0.10), Vector3(-0.25, 1.1, 0.30), glyph_mat, Vector3(0.0, 0.0, -50.0)))
			_glyph_meshes.append(MeshFactory.add_box(self, Vector3(1.1, 0.10, 0.10), Vector3(0.25, 1.2, 0.30), glyph_mat, Vector3(0.0, 0.0, 55.0)))
			_glyph_meshes.append(MeshFactory.add_box(self, Vector3(1.1, 0.10, 0.10), Vector3(0.75, 1.2, 0.30), glyph_mat, Vector3(0.0, 0.0, -55.0)))
			_glyph_meshes.append(MeshFactory.add_cyl(self, 0.28, 0.28, 0.08, Vector3(0.0, 2.15, 0.30), glyph_mat, Vector3(90.0, 0.0, 0.0)))
		"water_serpent":
			# Flowing zig-zag water serpent + river waves
			for i in range(6):
				var x_p := -1.0 + float(i) * 0.40
				var y_p := 1.45 + (0.20 if i % 2 == 0 else -0.20)
				var ang := 30.0 if i % 2 == 0 else -30.0
				_glyph_meshes.append(MeshFactory.add_box(self, Vector3(0.46, 0.11, 0.10), Vector3(x_p, y_p, 0.30), glyph_mat, Vector3(0.0, 0.0, ang)))
			_glyph_meshes.append(MeshFactory.add_sphere(self, 0.16, Vector3(1.18, 1.45, 0.30), glyph_mat))
		"starburst_bear":
			# Ancient 8-ray starburst sky + carved bear paw print!
			for i in range(8):
				var ang := float(i) * (TAU / 8.0)
				_glyph_meshes.append(MeshFactory.add_box(
					self,
					Vector3(0.68, 0.08, 0.09),
					Vector3(-0.48 + cos(ang) * 0.36, 1.75 + sin(ang) * 0.36, 0.30),
					glyph_mat,
					Vector3(0.0, 0.0, rad_to_deg(ang))
				))
			# Bear paw pad + 4 toes
			_glyph_meshes.append(MeshFactory.add_sphere(self, 0.26, Vector3(0.65, 1.25, 0.30), glyph_mat, Vector3(1.1, 0.85, 0.35)))
			for t in range(4):
				_glyph_meshes.append(MeshFactory.add_sphere(self, 0.09, Vector3(0.35 + float(t) * 0.20, 1.66 + (0.06 if t == 1 or t == 2 else 0.0), 0.30), glyph_mat))
		"great_owl":
			# Great Owl wings + twin glowing eyes + living flame
			_glyph_meshes.append(MeshFactory.add_box(self, Vector3(1.6, 0.12, 0.10), Vector3(0.0, 1.95, 0.30), glyph_mat))
			_glyph_meshes.append(MeshFactory.add_box(self, Vector3(0.95, 0.10, 0.10), Vector3(-0.70, 1.50, 0.30), glyph_mat, Vector3(0.0, 0.0, 48.0)))
			_glyph_meshes.append(MeshFactory.add_box(self, Vector3(0.95, 0.10, 0.10), Vector3(0.70, 1.50, 0.30), glyph_mat, Vector3(0.0, 0.0, -48.0)))
			_glyph_meshes.append(MeshFactory.add_cyl(self, 0.16, 0.16, 0.08, Vector3(-0.28, 1.75, 0.30), glyph_mat, Vector3(90.0, 0.0, 0.0)))
			_glyph_meshes.append(MeshFactory.add_cyl(self, 0.16, 0.16, 0.08, Vector3(0.28, 1.75, 0.30), glyph_mat, Vector3(90.0, 0.0, 0.0)))
			_glyph_meshes.append(MeshFactory.add_cyl(self, 0.05, 0.24, 0.56, Vector3(0.0, 1.15, 0.30), glyph_mat))

	_glow_light = OmniLight3D.new()
	_glow_light.light_color = Color(1.0, 0.74, 0.28)
	_glow_light.omni_range = 9.0
	_glow_light.position = Vector3(0.0, 1.6, 1.1)
	add_child(_glow_light)

	_label = Label3D.new()
	_label.font_size = 30
	_label.pixel_size = 0.012
	_label.outline_size = 8
	_label.position = Vector3(0.0, 3.25, 0.2)
	_label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	add_child(_label)


func get_display_prompt() -> String:
	var data: Dictionary = CavernManager.clues_by_id.get(clue_id, {})
	var title: String = data.get("title", "Ancient Hieroglyphic")
	if CavernManager.is_clue_decoded(clue_id):
		return "[E] Re-read %s (Decoded)" % title
	return "[E] Inspect & Decode %s with Pappy's Loupe" % title


func interact() -> void:
	CavernManager.decode_glyph(clue_id)
	_refresh_state()


func _refresh_state() -> void:
	if _label == null:
		return
	var data: Dictionary = CavernManager.clues_by_id.get(clue_id, {})
	var title: String = data.get("title", "Ancient Glyph")
	if CavernManager.is_clue_decoded(clue_id):
		_label.text = "✓ %s\n(DECODED)" % title
		_label.modulate = Color(0.55, 1.0, 0.72)
	else:
		_label.text = "✴ %s\nInspect with Loupe [E]" % title
		_label.modulate = Color(1.0, 0.84, 0.32)
