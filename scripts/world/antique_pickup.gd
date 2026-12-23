extends Node3D
class_name AntiquePickup
## World-placed collectible antique at the Estate Sale or Whispering Cavern.
## Gently rotates, bobs with a golden collector's sparkle aura, and pops upward on grab!

@export var antique_id: String = "atomic_starburst_clock_1958"
@export var triggers_polite_heat_stars: int = 1
@export var violation_reason: String = "Snagged an early-bird estate sale treasure before opening bell!"

var collected: bool = false
var _visual: Node3D
var _highlight_ring: MeshInstance3D
var _sparkles: GPUParticles3D
var _base_y: float = 0.0
var _time: float = 0.0


func _ready() -> void:
	add_to_group("antiques")
	_visual = MeshFactory.build_antique_mesh(antique_id)
	add_child(_visual)
	_base_y = _visual.position.y

	var beacon_mat := MaterialLibrary.make_toon(
		Color(1.0, 0.85, 0.25),
		0.20,
		0.40,
		false,
		0.0,
		"grain",
		1.0,
		0.0,
		0.3,
		Color(1.0, 0.82, 0.20),
		1.5
	)
	_highlight_ring = MeshFactory.add_torus(self, 0.48, 0.56, Vector3(0.0, 0.06, 0.0), beacon_mat, Vector3.ZERO, "HighlightRing")

	# Golden collector's shimmer motes
	_sparkles = GPUParticles3D.new()
	_sparkles.name = "CollectorSparkles"
	_sparkles.amount = 10
	_sparkles.lifetime = 1.4
	_sparkles.position = Vector3(0.0, 0.45, 0.0)
	var proc := ParticleProcessMaterial.new()
	proc.emission_shape = ParticleProcessMaterial.EMISSION_SHAPE_SPHERE
	proc.emission_sphere_radius = 0.48
	proc.direction = Vector3(0.0, 1.0, 0.0)
	proc.spread = 20.0
	proc.initial_velocity_min = 0.25
	proc.initial_velocity_max = 0.65
	proc.gravity = Vector3.ZERO
	proc.scale_min = 0.5
	proc.scale_max = 1.1
	_sparkles.process_material = proc

	var mote := SphereMesh.new()
	mote.radius = 0.035
	mote.height = 0.07
	mote.radial_segments = 6
	mote.rings = 4
	var mmat := StandardMaterial3D.new()
	mmat.albedo_color = Color(1.0, 0.92, 0.45)
	mmat.emission_enabled = true
	mmat.emission = Color(1.0, 0.86, 0.30)
	mmat.emission_energy_multiplier = 2.4
	mote.material = mmat
	_sparkles.draw_pass_1 = mote
	add_child(_sparkles)


func _process(delta: float) -> void:
	if collected:
		return
	_time += delta
	if _visual != null:
		_visual.rotation.y += delta * 1.10
		_visual.rotation.z = sin(_time * 1.8) * 0.06
		_visual.position.y = _base_y + sin(_time * 2.4) * 0.09
	if _highlight_ring != null:
		var pulse := 1.0 + sin(_time * 3.2) * 0.07
		_highlight_ring.scale = Vector3(pulse, 1.0, pulse)


func get_display_prompt() -> String:
	var data: Dictionary = GameManager.antiques_catalog.get(antique_id, {})
	var item_name: String = data.get("name", antique_id)
	var appraised: int = int(data.get("restored_value", 500))
	var eye_level: int = int(GameManager.pappy_stats.get("appraisal_eye", 1))
	if eye_level >= 1:
		return "[E] Grab %s (Est. Restored Value: $%d)" % [item_name, appraised]
	return "[E] Grab %s" % item_name


func collect() -> Dictionary:
	if collected:
		return {}
	collected = true
	if _sparkles != null:
		_sparkles.emitting = false
	if _highlight_ring != null:
		_highlight_ring.visible = false
	var item := GameManager.add_unbanked_loot(antique_id, 1.0)
	SoundFX.play_pickup_chime()
	if triggers_polite_heat_stars > 0:
		HeatManager.add_etiquette_violation(triggers_polite_heat_stars, violation_reason)
	var note: String = GameManager.antiques_catalog.get(antique_id, {}).get("pappy_note", "What a find!")
	GameManager.show_toast("ANTIQUE ACQUIRED!", "%s\nPappy: \"%s\"" % [item.get("name", antique_id), note])

	# Snappy collector grab pop-tween before hiding
	if _visual != null:
		var tw := create_tween().set_parallel(true)
		tw.tween_property(_visual, "position:y", _base_y + 0.95, 0.24).set_trans(Tween.TRANS_BACK).set_ease(Tween.EASE_OUT)
		tw.tween_property(_visual, "scale", Vector3(0.05, 0.05, 0.05), 0.24).set_trans(Tween.TRANS_QUAD).set_ease(Tween.EASE_IN)
		tw.finished.connect(func() -> void:
			if collected:
				visible = false
		)
	else:
		visible = false
	return item


func respawn_at_estate_sale() -> void:
	collected = false
	visible = true
	if _visual != null:
		_visual.position.y = _base_y
		_visual.scale = Vector3.ONE
	if _highlight_ring != null:
		_highlight_ring.visible = true
	if _sparkles != null:
		_sparkles.emitting = true
