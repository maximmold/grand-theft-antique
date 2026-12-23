extends Node
## Autoload managing Pappy's Hollow Road Homestead:
## daily chores for Homestead Points, produce & legal medicinal cannabis harvests,
## Pappy's Chill Tea calm boosts, and day advancement at the 1910 Farmhouse.

signal homestead_changed()
signal new_day_started(day_num: int)

const CROPS_DATA_PATH := "res://data/crops.json"
const POINTS_PER_STAT_UPGRADE := 100

var crops_catalog: Dictionary = {}
var homestead_points: int = 0
var total_chores_done: int = 0
var completed_chores_today: Dictionary = {}
var trailer_rummaged_today: bool = false

## Harvested inventory ready to sell or brew
var harvested_produce: Array[Dictionary] = []
var harvested_medicinal: Array[Dictionary] = []
var chill_tea_charges: int = 1


func _ready() -> void:
	_load_crops_catalog()
	print("[HomesteadManager] Loaded %d growable produce & legal medicinal strains." % crops_catalog.size())


func _load_crops_catalog() -> void:
	if not FileAccess.file_exists(CROPS_DATA_PATH):
		push_warning("Crops catalog missing: %s" % CROPS_DATA_PATH)
		return
	var file := FileAccess.open(CROPS_DATA_PATH, FileAccess.READ)
	var parsed: Variant = JSON.parse_string(file.get_as_text())
	if parsed is Dictionary:
		for entry: Dictionary in parsed.get("crops", []):
			crops_catalog[entry["id"]] = entry


func complete_chore(chore_id: String, chore_title: String, points: int, cash_bonus: int) -> bool:
	if completed_chores_today.get(chore_id, false):
		return false
	completed_chores_today[chore_id] = true
	homestead_points += points
	total_chores_done += 1
	if cash_bonus > 0:
		EconomyManager.cash_balance += cash_bonus
		EconomyManager.balance_changed.emit(EconomyManager.cash_balance)
	SoundFX.play_pickup_chime()
	homestead_changed.emit()
	GameManager.show_toast(
		"CHORE COMPLETE: %s!" % chore_title,
		"+%d Homestead Points%s  (Redeem points in [M] Menu for Pappy Skills!)" % [
			points,
			("  •  +$%d" % cash_bonus) if cash_bonus > 0 else "",
		]
	)
	return true


func record_harvest(crop_id: String) -> Dictionary:
	var data: Dictionary = crops_catalog.get(crop_id, {})
	if data.is_empty():
		return {}
	var pts: int = int(data.get("homestead_points", 20))
	homestead_points += pts
	var item := {
		"crop_id": crop_id,
		"name": data["name"],
		"category": data["category"],
		"sell_price": int(data["sell_price"]),
	}
	if data["category"] == "medicinal_cannabis":
		harvested_medicinal.append(item)
	else:
		harvested_produce.append(item)
	SoundFX.play_pickup_chime()
	homestead_changed.emit()
	GameManager.show_toast(
		"HARVESTED: %s!" % data["name"],
		"+%d Homestead Points  •  Worth $%d at Farm Stand / [M] Menu!\nPappy: \"%s\"" % [
			pts,
			int(data["sell_price"]),
			data.get("pappy_note", "Fine crop!"),
		]
	)
	return item


func get_harvest_stash_value() -> int:
	var total := 0
	for p: Dictionary in harvested_produce:
		total += int(p["sell_price"])
	for m: Dictionary in harvested_medicinal:
		total += int(m["sell_price"])
	return total


func sell_all_harvests() -> int:
	var total := get_harvest_stash_value()
	if total <= 0:
		return 0
	var dad_charm := int(GameManager.pappy_stats.get("dad_charm", 1))
	var bonus_total := int(round(float(total) * (1.0 + 0.06 * float(dad_charm - 1))))
	harvested_produce.clear()
	harvested_medicinal.clear()
	EconomyManager.cash_balance += bonus_total
	EconomyManager.balance_changed.emit(EconomyManager.cash_balance)
	SoundFX.play_cash_register()
	homestead_changed.emit()
	GameManager.show_toast("FARM STAND SOLD OUT!", "Earned $%d from Pappy's fresh produce & licensed medical harvest!" % bonus_total)
	return bonus_total


func brew_chill_tea() -> bool:
	if harvested_medicinal.is_empty():
		GameManager.show_toast("Need Licensed Medical Harvest", "Grow and harvest a legal medicinal bed first to brew Pappy's Chill Tea!")
		return false
	harvested_medicinal.pop_back()
	chill_tea_charges += 1
	SoundFX.play_pickup_chime()
	homestead_changed.emit()
	GameManager.show_toast("BREWED PAPPY'S CHILL TEA!", "Press [T] anytime (or use in [M] Menu) to cool down 2★ of Polite Heat!")
	return true


func drink_chill_tea() -> bool:
	if chill_tea_charges <= 0:
		GameManager.show_toast("Out of Chill Tea", "Harvest a legal medicinal bed at the Homestead and brew more in [M] Menu!")
		return false
	chill_tea_charges -= 1
	var reduced := maxi(HeatManager.current_stars - 2, 0)
	HeatManager.set_heat(reduced)
	HeatManager.citation_progress = 0.0
	HeatManager.citation_progress_changed.emit(0.0)
	HeatManager.broadcast_shoutout("Pappy (Chill Tea)", "Ahhh... good homegrown herbal tea. Take a breather, HOA fellas!")
	SoundFX.play_respray_whoosh()
	homestead_changed.emit()
	return true


func redeem_points_for_stat(stat_name: String) -> bool:
	if homestead_points < POINTS_PER_STAT_UPGRADE:
		return false
	homestead_points -= POINTS_PER_STAT_UPGRADE
	GameManager.upgrade_stat(stat_name)
	SoundFX.play_cash_register()
	homestead_changed.emit()
	return true


func rest_at_farmhouse_new_day() -> void:
	completed_chores_today.clear()
	trailer_rummaged_today = false
	var tickets := EconomyManager.collect_daily_museum_ticket_revenue()
	homestead_changed.emit()
	new_day_started.emit(EconomyManager.day_number)
	SoundFX.play_pickup_chime()
	GameManager.show_toast(
		"GOOD MORNING AT THE HOMESTEAD — DAY %d!" % EconomyManager.day_number,
		"Daily chores refreshed, watered crops grew, trailer restocked%s!" % (
			(", and Museum earned $%d" % tickets) if tickets > 0 else ""
		)
	)
