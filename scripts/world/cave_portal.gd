extends Node3D
class_name CavePortal
## Interactive sculpted stone archway portal connecting Pappy's Homestead hillside,
## Whispering Hollow Cavern, and the hidden Sanctuary of the Whispering Valley.

signal portal_activated(destination_pos: Vector3, target_zone: String)

@export var portal_title: String = "WHISPERING HOLLOW CAVERN"
@export var prompt_verb: String = "Enter Cavern"
@export var destination_pos: Vector3 = Vector3.ZERO
@export var target_zone: String = "CAVERN"
@export var requires_all_clues: bool = false

var _glow_mat: ShaderMaterial
var _portal_light: OmniLight3D
var _portal_particles: GPUParticles3D
var _label: Label3D
var _time: float = 0.0


func _ready() -> void:
	add_to_group("cave_portals")
	_build_archway()
	CavernManager.sanctuary_unlocked_changed.connect(func(_u: bool) -> void: _refresh_state())
	CavernManager.mystery_updated.connect(_refresh_state)
	_refresh_state()


func _process(delta: float) -> void:
	_time += delta
	if _portal_light != null:
		var base_e := 0.85 if is_locked() else 2.2
		_portal_light.light_energy = base_e + sin(_time * 2.6) * 0.28


func _build_archway() -> void:
	var rock_mat := MaterialLibrary.make_surface("stone", Color(0.32, 0.29, 0.26), 0.94, 0.0, 0.55, 0.80)
	_glow_mat = MaterialLibrary.make_toon(Color(0.24, 0.78, 0.80), 0.18, 0.0, false, 0.0, "water", 1.8, 0.14, 0.4, Color(0.24, 0.80, 0.82), 1.4)

	# Sculpted multi-boulder megalithic stone archway
	for py in [0.9, 2.2, 3.5]:
		MeshFactory.add_boulder(self, 0.95, Vector3(0.95, 0.95, 1.15), Vector3(-2.15, py, 0.0), rock_mat, int(py * 10.0) + 3)
		MeshFactory.add_boulder(self, 0.95, Vector3(0.95, 0.95, 1.15), Vector3(2.15, py, 0.0), rock_mat, int(py * 10.0) + 9)
	MeshFactory.add_boulder(self, 1.35, Vector3(2.35, 0.75, 1.05), Vector3(0.0, 4.65, 0.0), rock_mat, 42)
	MeshFactory.add_box(self, Vector3(3.1, 3.85, 0.20), Vector3(0.0, 2.0, 0.0), _glow_mat, Vector3.ZERO, "PortalVeil")

	_portal_particles = GPUParticles3D.new()
	_portal_particles.amount = 16
	_portal_particles.lifetime = 2.0
	_portal_particles.position = Vector3(0.0, 2.0, 0.15)
	var proc := ParticleProcessMaterial.new()
	proc.emission_shape = ParticleProcessMaterial.EMISSION_SHAPE_BOX
	proc.emission_box_extents = Vector3(1.3, 1.7, 0.15)
	proc.direction = Vector3(0.0, 1.0, 0.2)
	proc.spread = 30.0
	proc.initial_velocity_min = 0.25
	proc.initial_velocity_max = 0.75
	proc.gravity = Vector3.ZERO
	_portal_particles.process_material = proc
	var mote := SphereMesh.new()
	mote.radius = 0.045
	mote.height = 0.09
	mote.radial_segments = 6
	mote.rings = 4
	var mmat := StandardMaterial3D.new()
	mmat.albedo_color = Color(0.85, 0.96, 1.0)
	mmat.emission_enabled = true
	mmat.emission = Color(0.55, 0.92, 0.98)
	mmat.emission_energy_multiplier = 2.4
	mote.material = mmat
	_portal_particles.draw_pass_1 = mote
	add_child(_portal_particles)

	_portal_light = OmniLight3D.new()
	_portal_light.omni_range = 11.5
	_portal_light.position = Vector3(0.0, 2.2, 1.1)
	add_child(_portal_light)

	_label = Label3D.new()
	_label.font_size = 34
	_label.pixel_size = 0.015
	_label.outline_size = 9
	_label.position = Vector3(0.0, 5.85, 0.0)
	_label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	add_child(_label)


func is_locked() -> bool:
	return requires_all_clues and not CavernManager.sanctuary_unlocked


func get_display_prompt() -> String:
	if is_locked():
		return "🔒 %s — Decode all 4 Ancient Hieroglyphics first (%d/4)" % [
			portal_title,
			CavernManager.decoded_clue_ids.size(),
		]
	return "[E] %s (%s)" % [prompt_verb, portal_title]


func interact() -> void:
	if is_locked():
		GameManager.show_toast(
			"ANCIENT SUN-STONE SEAL LOCKED (%d/4 CLUES)" % CavernManager.decoded_clue_ids.size(),
			"Next Hint: %s" % CavernManager.get_latest_hint()
		)
		return
	SoundFX.play_respray_whoosh()
	portal_activated.emit(destination_pos, target_zone)


func _refresh_state() -> void:
	if _label == null or _glow_mat == null:
		return
	if is_locked():
		_label.text = "🔒 %s\n(Decode 4 Hieroglyphics: %d/4)" % [portal_title, CavernManager.decoded_clue_ids.size()]
		_label.modulate = Color(0.95, 0.52, 0.36)
		_glow_mat.set_shader_parameter("albedo_color", Color(0.24, 0.20, 0.18))
		_glow_mat.set_shader_parameter("emission_color", Color(0.55, 0.24, 0.12))
		_glow_mat.set_shader_parameter("emission_energy", 0.45)
		if _portal_light != null:
			_portal_light.light_color = Color(0.95, 0.45, 0.22)
		if _portal_particles != null:
			_portal_particles.emitting = false
	else:
		_label.text = "✨ %s\n%s [E]" % [portal_title, prompt_verb]
		_label.modulate = Color(1.0, 0.92, 0.45) if requires_all_clues else Color(0.55, 0.96, 1.0)
		var col := Color(1.0, 0.84, 0.30) if requires_all_clues else Color(0.24, 0.82, 0.86)
		_glow_mat.set_shader_parameter("albedo_color", col)
		_glow_mat.set_shader_parameter("emission_color", col)
		_glow_mat.set_shader_parameter("emission_energy", 1.75)
		if _portal_light != null:
			_portal_light.light_color = col
		if _portal_particles != null:
			_portal_particles.emitting = true
