extends Node
## Autoload managing the Whispering Hollow Cavern level, the 4-Clue Ancient Hieroglyphics
## mystery chain, and discovery of the hidden living civilization (Sanctuary of the Whispering Valley).

signal clue_decoded(clue_data: Dictionary, total_decoded: int)
signal sanctuary_unlocked_changed(is_unlocked: bool)
signal zone_changed(zone_name: String)
signal mystery_updated()

const CLUES_DATA_PATH := "res://data/clues.json"

var clues_ordered: Array[Dictionary] = []
var clues_by_id: Dictionary = {}
var decoded_clue_ids: Array[String] = []

var sanctuary_unlocked: bool = false
var sanctuary_visited: bool = false
var elder_blessing_claimed: bool = false
var current_zone: String = "OVERWORLD" # OVERWORLD | CAVERN | SANCTUARY


func _ready() -> void:
	_load_clues()
	print("[CavernManager] Loaded %d ancient hieroglyphic clues for the Whispering Valley mystery." % clues_ordered.size())


func _load_clues() -> void:
	if not FileAccess.file_exists(CLUES_DATA_PATH):
		push_warning("Clues catalog missing: %s" % CLUES_DATA_PATH)
		return
	var file := FileAccess.open(CLUES_DATA_PATH, FileAccess.READ)
	var parsed: Variant = JSON.parse_string(file.get_as_text())
	if parsed is Dictionary:
		for entry: Dictionary in parsed.get("clues", []):
			clues_ordered.append(entry)
			clues_by_id[entry["id"]] = entry


func is_clue_decoded(clue_id: String) -> bool:
	return decoded_clue_ids.has(clue_id)


func get_next_required_order() -> int:
	return decoded_clue_ids.size() + 1


func get_latest_hint() -> String:
	if elder_blessing_claimed:
		return "Friend of the Whispering Valley! Revisit the hidden sanctuary anytime or curate Elder Tala's Tapestry."
	if sanctuary_unlocked:
		return "All 4 Ancient Hieroglyphics decoded! Step through the glowing Sun-Stone Archway at the back of the cave!"
	if decoded_clue_ids.is_empty():
		return "Explore Whispering Hollow Cavern (north behind Pappy's Farmhouse) to decode the 1st Hieroglyphic!"
	var last_id := decoded_clue_ids[decoded_clue_ids.size() - 1]
	var data: Dictionary = clues_by_id.get(last_id, {})
	return data.get("next_hint", "Keep exploring the cavern chambers!")


func decode_glyph(clue_id: String) -> bool:
	var data: Dictionary = clues_by_id.get(clue_id, {})
	if data.is_empty():
		return false

	if is_clue_decoded(clue_id):
		GameManager.show_toast(
			"DECODED: %s" % data["title"],
			"Next Clue Hint: \"%s\"" % data["next_hint"]
		)
		return true

	var expected_order := get_next_required_order()
	var glyph_order := int(data.get("order", 1))
	if glyph_order > expected_order:
		var needed_data: Dictionary = clues_ordered[expected_order - 1] if expected_order - 1 < clues_ordered.size() else {}
		GameManager.show_toast(
			"ANCIENT SYMBOLS UNREADABLE YET!",
			"Pappy peers through his loupe: \"I need Clue #%d (%s) first to translate these carvings!\"" % [
				expected_order,
				needed_data.get("chamber", "earlier chamber"),
			]
		)
		return false

	decoded_clue_ids.append(clue_id)
	var pts := int(data.get("points_reward", 30))
	HomesteadManager.homestead_points += pts
	HomesteadManager.homestead_changed.emit()

	SoundFX.play_pickup_chime()
	clue_decoded.emit(data, decoded_clue_ids.size())

	if decoded_clue_ids.size() >= clues_ordered.size() and not sanctuary_unlocked:
		sanctuary_unlocked = true
		sanctuary_unlocked_changed.emit(true)
		SoundFX.play_respray_whoosh()
		GameManager.show_toast(
			"✨ ALL 4 HIEROGLYPHICS DECODED! SUN-STONE SEAL OPENED!",
			"\"%s\"\nStep through the glowing Sun-Stone Archway ahead to discover the hidden living civilization!" % data["inscription"]
		)
	else:
		GameManager.show_toast(
			"CLUE %d/%d DECODED: %s (+%d Pts)" % [decoded_clue_ids.size(), clues_ordered.size(), data["title"], pts],
			"\"%s\"\nHint -> %s" % [data["inscription"], data["next_hint"]]
		)

	mystery_updated.emit()
	return true


func set_zone(new_zone: String) -> void:
	if current_zone == new_zone:
		return
	current_zone = new_zone
	if new_zone == "SANCTUARY" and not sanctuary_visited:
		sanctuary_visited = true
		HomesteadManager.homestead_points += 75
		HomesteadManager.homestead_changed.emit()
		GameManager.show_toast(
			"DISCOVERED: SANCTUARY OF THE WHISPERING VALLEY!",
			"A peaceful ancient civilization still thrives beyond the ridge! (+75 Pts) Speak with Elder Tala by the Council Hearth!"
		)
	zone_changed.emit(current_zone)
	mystery_updated.emit()


func claim_elder_blessing() -> bool:
	if elder_blessing_claimed:
		GameManager.show_toast(
			"ELDER TALA — KEEPER OF THE VALLEY",
			"\"Peace to you, Pappy. Our mountain hearth and our garden seeds are always open to a true friend of history.\""
		)
		return false

	elder_blessing_claimed = true
	HomesteadManager.homestead_points += 150
	HomesteadManager.homestead_changed.emit()
	GameManager.upgrade_stat("appraisal_eye")
	EconomyManager.acquire_antique("ceremonial_star_tapestry", 0, 1.0)
	SoundFX.play_cash_register()
	mystery_updated.emit()
	GameManager.show_toast(
		"HONORARY FRIEND OF THE WHISPERING VALLEY!",
		"Elder Tala gifts you the Ceremonial Star-Peace Tapestry (for Pappy's Museum), +150 Homestead Pts, and +1 Appraisal Eye!"
	)
	return true
