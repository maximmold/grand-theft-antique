extends Node
## Core Autoload managing Pappy's progression, InputMap bindings,
## catalog loading, satirical radio stations, and heist state.

signal vehicle_switched(vehicle_data: Dictionary)
signal stat_upgraded(stat_name: String, new_level: int)
signal radio_changed(station_name: String, broadcast_line: String)
signal heist_loot_changed(carried_items: Array[Dictionary])
signal toast_message(title: String, body: String)

const VEHICLES_DATA_PATH := "res://data/vehicles.json"
const ANTIQUES_DATA_PATH := "res://data/antiques.json"

var protagonist_name: String = "Pappy"
var signature_hat: String = "Rumpled Red-and-White Santa Hat"

var pappy_stats: Dictionary = {
	"appraisal_eye": 1,
	"dad_charm": 1,
	"lift_and_strap": 1,
	"air_cooled_wrenching": 1,
}

var vehicles_catalog: Dictionary = {}
var antiques_catalog: Dictionary = {}
var unlocked_garage: Array[String] = [
	"vw_bus_65_kombi",
	"vw_bug_67_chrome",
	"vw_bug_63_ragtop",
	"vw_baja_bug_73",
	"vw_bus_62_samba",
	"vw_bus_74_westy",
]
var active_vehicle_id: String = "vw_bus_65_kombi"

## Antiques currently being hauled on Pappy's person or VW roof rack before banking at Pappy's Shop.
var unbanked_loot: Array[Dictionary] = []
var starburst_clock_banked: bool = false

var radio_stations: Array[Dictionary] = [
	{
		"name": "KVWB 101.9 — Air-Cooled FM",
		"lines": [
			"Calling all split-window drivers: original 1600cc dual-port heads spotted at Rustbelt Swap Meet!",
			"Keep the oil cool and the roof rack strapped tight—it's 74 degrees and golden across San Patina.",
			"Up next: surf guitar classics to cruise your '65 Turquoise Kombi down Bayside Highway.",
		],
	},
	{
		"name": "KPAP 94.5 — Classic Dad Rock & Traffic",
		"lines": [
			"Traffic tip: take Maplewood Alley instead of Oak Ave and you'll shave a full 90 seconds off your drive.",
			"Did you check your tire pressure before leaving for the estate sale? You'll thank me later.",
			"No speeding on Cul-de-Sac Way—the HOA just upgraded their golf carts to 48-volt batteries.",
		],
	},
	{
		"name": "AM 820 — Appraisal Talk Live",
		"lines": [
			"Caller from Bayside asks: should chalk-painting solid 1950s walnut furniture carry a mandatory fine? YES!",
			"Rumor has it an original 1958 Atomic Brass Starburst Clock hit an estate sale in Maplewood this morning!",
			"Remember folks: dovetail joints mean craftsmanship. Staples mean keep walking.",
		],
	},
]
var current_radio_index: int = 0
var _radio_line_index: int = 0


func _ready() -> void:
	_ensure_input_map()
	_load_catalogs()
	print("[Grand Theft Antique] Loaded %d vintage vehicles (%d air-cooled VWs) and %d antiques for %s." % [
		vehicles_catalog.size(),
		get_air_cooled_vw_vehicles().size(),
		antiques_catalog.size(),
		protagonist_name,
	])


func _ensure_input_map() -> void:
	_bind_action("move_forward", [KEY_W, KEY_UP])
	_bind_action("move_backward", [KEY_S, KEY_DOWN])
	_bind_action("move_left", [KEY_A, KEY_LEFT])
	_bind_action("move_right", [KEY_D, KEY_RIGHT])
	_bind_action("sprint", [KEY_SHIFT])
	_bind_action("sneak", [KEY_C])
	_bind_action("interact", [KEY_E])
	_bind_action("deploy_donuts", [KEY_Q])
	_bind_action("dad_filibuster", [KEY_R])
	_bind_action("horn", [KEY_H, KEY_SPACE])
	_bind_action("radio_next", [KEY_TAB])
	_bind_action("toggle_shop", [KEY_M])
	_bind_action("drink_chill_tea", [KEY_T])


func _bind_action(action_name: String, keys: Array[Key]) -> void:
	if not InputMap.has_action(action_name):
		InputMap.add_action(action_name)
	for keycode in keys:
		var ev := InputEventKey.new()
		ev.physical_keycode = keycode
		if not InputMap.action_has_event(action_name, ev):
			InputMap.action_add_event(action_name, ev)


func _load_catalogs() -> void:
	var vehicles_raw := _read_json(VEHICLES_DATA_PATH)
	for entry: Dictionary in vehicles_raw.get("vehicles", []):
		vehicles_catalog[entry["id"]] = entry

	var antiques_raw := _read_json(ANTIQUES_DATA_PATH)
	for item: Dictionary in antiques_raw.get("antiques", []):
		antiques_catalog[item["id"]] = item


func _read_json(path: String) -> Dictionary:
	if not FileAccess.file_exists(path):
		push_warning("Catalog file not found: %s" % path)
		return {}
	var file := FileAccess.open(path, FileAccess.READ)
	var parsed: Variant = JSON.parse_string(file.get_as_text())
	return parsed if parsed is Dictionary else {}


func get_air_cooled_vw_vehicles() -> Array[Dictionary]:
	var vws: Array[Dictionary] = []
	for vehicle: Dictionary in vehicles_catalog.values():
		if vehicle.get("is_air_cooled_vw", false):
			vws.append(vehicle)
	return vws


func get_active_vehicle() -> Dictionary:
	return vehicles_catalog.get(active_vehicle_id, {})


func switch_vehicle(vehicle_id: String) -> bool:
	if not vehicles_catalog.has(vehicle_id):
		return false
	if not unlocked_garage.has(vehicle_id):
		unlocked_garage.append(vehicle_id)
	active_vehicle_id = vehicle_id
	vehicle_switched.emit(vehicles_catalog[vehicle_id])
	return true


func add_unbanked_loot(antique_id: String, condition: float = 1.0) -> Dictionary:
	var template: Dictionary = antiques_catalog.get(antique_id, {})
	if template.is_empty():
		return {}
	var entry := {
		"antique_id": antique_id,
		"name": template["name"],
		"condition": clampf(condition, 0.25, 1.0),
		"estate_asking_price": int(template.get("estate_asking_price", 50)),
		"raw_appraised_value": int(template.get("raw_appraised_value", 250)),
		"restored_value": int(template.get("restored_value", 1000)),
	}
	unbanked_loot.append(entry)
	heist_loot_changed.emit(unbanked_loot)
	return entry


func apply_roof_rack_wear(wear_amount: float) -> void:
	if unbanked_loot.is_empty():
		return
	for item: Dictionary in unbanked_loot:
		item["condition"] = clampf(float(item["condition"]) - wear_amount, 0.30, 1.0)
	heist_loot_changed.emit(unbanked_loot)


func get_average_loot_condition() -> float:
	if unbanked_loot.is_empty():
		return 1.0
	var total := 0.0
	for item: Dictionary in unbanked_loot:
		total += float(item["condition"])
	return total / float(unbanked_loot.size())


func clear_unbanked_loot() -> Array[Dictionary]:
	var snapshot: Array[Dictionary] = []
	for item: Dictionary in unbanked_loot:
		snapshot.append(item.duplicate(true))
	unbanked_loot.clear()
	heist_loot_changed.emit(unbanked_loot)
	return snapshot


func cycle_radio_station() -> void:
	current_radio_index = (current_radio_index + 1) % radio_stations.size()
	var station: Dictionary = radio_stations[current_radio_index]
	var lines: Array = station["lines"]
	var line: String = lines[_radio_line_index % lines.size()]
	_radio_line_index += 1
	radio_changed.emit(station["name"], line)


func get_current_radio_info() -> Dictionary:
	var station: Dictionary = radio_stations[current_radio_index]
	var lines: Array = station["lines"]
	return {
		"name": station["name"],
		"line": lines[_radio_line_index % lines.size()],
	}


func upgrade_stat(stat_name: String) -> void:
	if pappy_stats.has(stat_name):
		pappy_stats[stat_name] += 1
		stat_upgraded.emit(stat_name, pappy_stats[stat_name])


func show_toast(title: String, body: String) -> void:
	toast_message.emit(title, body)
