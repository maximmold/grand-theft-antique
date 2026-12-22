extends Node
## Core Autoload managing Pappy's progression, catalog loading, and San Patina game state.

signal vehicle_switched(vehicle_data: Dictionary)
signal stat_upgraded(stat_name: String, new_level: int)

const VEHICLES_DATA_PATH := "res://data/vehicles.json"
const ANTIQUES_DATA_PATH := "res://data/antiques.json"

var protagonist_name: String = "Pappy"
var signature_hat: String = "Classic Red-and-White Santa Hat"

var pappy_stats: Dictionary = {
	"appraisal_eye": 1,
	"dad_charm": 1,
	"lift_and_strap": 1,
	"air_cooled_wrenching": 1,
}

var vehicles_catalog: Dictionary = {}
var antiques_catalog: Dictionary = {}
var unlocked_garage: Array[String] = ["vw_bus_65_kombi", "vw_bug_67_chrome"]
var active_vehicle_id: String = "vw_bus_65_kombi"


func _ready() -> void:
	_load_catalogs()
	print("[Grand Theft Antique] Loaded %d vintage vehicles (%d air-cooled VWs) and %d antiques for %s." % [
		vehicles_catalog.size(),
		get_air_cooled_vw_vehicles().size(),
		antiques_catalog.size(),
		protagonist_name,
	])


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
	if not vehicles_catalog.has(vehicle_id) or not unlocked_garage.has(vehicle_id):
		return false
	active_vehicle_id = vehicle_id
	vehicle_switched.emit(vehicles_catalog[vehicle_id])
	return true


func upgrade_stat(stat_name: String) -> void:
	if pappy_stats.has(stat_name):
		pappy_stats[stat_name] += 1
		stat_upgraded.emit(stat_name, pappy_stats[stat_name])
