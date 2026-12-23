extends Node3D
class_name AntiquePickup
## World-placed collectible antique at the Estate Sale or Swap Meet.
## Gently rotates and bobs with a golden collector's shimmer until Pappy grabs it.

@export var antique_id: String = "atomic_starburst_clock_1958"
@export var triggers_polite_heat_stars: int = 1
@export var violation_reason: String = "Snagged an early-bird estate sale treasure before opening bell!"

var collected: bool = false
var _visual: Node3D
var _base_y: float = 0.0
var _time: float = 0.0


func _ready() -> void:
	add_to_group("antiques")
	_visual = MeshFactory.build_antique_mesh(antique_id)
	add_child(_visual)
	_base_y = _visual.position.y

	var beacon_mat := MeshFactory.make_mat(
		Color(1.0, 0.85, 0.25, 0.5),
		0.2,
		0.0,
		Color(1.0, 0.82, 0.20),
		1.2
	)
	var ring := MeshFactory.add_cyl(self, 0.58, 0.58, 0.05, Vector3(0.0, 0.04, 0.0), beacon_mat)
	ring.name = "HighlightRing"


func _process(delta: float) -> void:
	if collected:
		return
	_time += delta
	if _visual != null:
		_visual.rotation.y += delta * 1.15
		_visual.position.y = _base_y + sin(_time * 2.4) * 0.08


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
	visible = false
	var item := GameManager.add_unbanked_loot(antique_id, 1.0)
	SoundFX.play_pickup_chime()
	if triggers_polite_heat_stars > 0:
		HeatManager.add_etiquette_violation(triggers_polite_heat_stars, violation_reason)
	var note: String = GameManager.antiques_catalog.get(antique_id, {}).get("pappy_note", "What a find!")
	GameManager.show_toast("ANTIQUE ACQUIRED!", "%s\nPappy: \"%s\"" % [item.get("name", antique_id), note])
	return item


func respawn_at_estate_sale() -> void:
	collected = false
	visible = true
