extends Node
## Manages Pappy's Antiques & Curiosities storefront, restoration workbench,
## RPG stat upgrades, and Living Heritage Museum ticket revenue.

signal balance_changed(new_balance: int)
signal inventory_changed()
signal antique_acquired(item_entry: Dictionary)
signal antique_restored(instance_id: int)
signal museum_exhibit_added(item_entry: Dictionary, daily_prestige: int)

const RESTORE_FEE_RATIO := 0.15

var cash_balance: int = 500
var shop_level: int = 1
var day_number: int = 1
var shop_inventory: Array[Dictionary] = []
var museum_exhibits: Array[Dictionary] = []
var _next_instance_id: int = 1


func bank_heist_haul(unbanked_items: Array[Dictionary]) -> int:
	var banked_count := 0
	for raw_item: Dictionary in unbanked_items:
		var antique_id: String = raw_item.get("antique_id", "")
		var condition: float = float(raw_item.get("condition", 1.0))
		if _add_to_shop_inventory(antique_id, condition):
			banked_count += 1
			if antique_id == "atomic_starburst_clock_1958":
				GameManager.starburst_clock_banked = true
	if banked_count > 0:
		SoundFX.play_cash_register()
		inventory_changed.emit()
	return banked_count


func acquire_antique(antique_id: String, haggled_price: int, condition: float = 1.0) -> bool:
	if haggled_price > cash_balance:
		return false
	if not _add_to_shop_inventory(antique_id, condition):
		return false
	cash_balance -= haggled_price
	balance_changed.emit(cash_balance)
	inventory_changed.emit()
	return true


func _add_to_shop_inventory(antique_id: String, condition: float) -> bool:
	var template: Dictionary = GameManager.antiques_catalog.get(antique_id, {})
	if template.is_empty():
		return false
	var entry := {
		"instance_id": _next_instance_id,
		"antique_id": antique_id,
		"name": template["name"],
		"era": template.get("era", "Vintage"),
		"condition": clampf(condition, 0.25, 1.0),
		"is_restored": false,
		"raw_value": int(template["raw_appraised_value"]),
		"restored_value": int(template["restored_value"]),
		"museum_prestige_per_day": int(template["museum_prestige_per_day"]),
	}
	_next_instance_id += 1
	shop_inventory.append(entry)
	antique_acquired.emit(entry)
	return true


func pay_hoa_fine(amount: int) -> int:
	var actual_paid := mini(cash_balance, amount)
	cash_balance = maxi(cash_balance - amount, 0)
	balance_changed.emit(cash_balance)
	return actual_paid


func get_restore_cost(entry: Dictionary) -> int:
	return maxi(40, int(round(float(entry["raw_value"]) * RESTORE_FEE_RATIO)))


func restore_antique(instance_id: int) -> bool:
	for entry: Dictionary in shop_inventory:
		if entry["instance_id"] == instance_id and not entry["is_restored"]:
			var cost := get_restore_cost(entry)
			if cash_balance < cost:
				return false
			cash_balance -= cost
			entry["is_restored"] = true
			entry["condition"] = 1.0
			balance_changed.emit(cash_balance)
			antique_restored.emit(instance_id)
			inventory_changed.emit()
			SoundFX.play_pickup_chime()
			return true
	return false


func sell_antique(instance_id: int, dad_charm_level: int = 1) -> int:
	for i in range(shop_inventory.size()):
		var entry: Dictionary = shop_inventory[i]
		if entry["instance_id"] == instance_id:
			var base_price: int = entry["restored_value"] if entry["is_restored"] else entry["raw_value"]
			var charm_multiplier: float = 1.0 + (0.08 * float(dad_charm_level - 1))
			var payout := int(round(float(base_price) * float(entry["condition"]) * charm_multiplier))
			shop_inventory.remove_at(i)
			cash_balance += payout
			balance_changed.emit(cash_balance)
			inventory_changed.emit()
			SoundFX.play_cash_register()
			return payout
	return 0


func donate_to_pappys_museum(instance_id: int) -> bool:
	for i in range(shop_inventory.size()):
		var entry: Dictionary = shop_inventory[i]
		if entry["instance_id"] == instance_id:
			shop_inventory.remove_at(i)
			museum_exhibits.append(entry)
			museum_exhibit_added.emit(entry, entry["museum_prestige_per_day"])
			inventory_changed.emit()
			SoundFX.play_pickup_chime()
			return true
	return false


func get_daily_museum_revenue() -> int:
	var daily_total := 0
	for exhibit: Dictionary in museum_exhibits:
		var mult := 2 if exhibit.get("is_restored", false) else 1
		daily_total += int(exhibit["museum_prestige_per_day"]) * mult
	return daily_total


func collect_daily_museum_ticket_revenue() -> int:
	var daily_total := get_daily_museum_revenue()
	day_number += 1
	if daily_total > 0:
		cash_balance += daily_total
		balance_changed.emit(cash_balance)
		SoundFX.play_cash_register()
	return daily_total


func get_stat_upgrade_cost(stat_name: String) -> int:
	var current_level: int = int(GameManager.pappy_stats.get(stat_name, 1))
	return 200 * current_level


func buy_stat_upgrade(stat_name: String) -> bool:
	var cost := get_stat_upgrade_cost(stat_name)
	if cash_balance < cost:
		return false
	cash_balance -= cost
	GameManager.upgrade_stat(stat_name)
	balance_changed.emit(cash_balance)
	SoundFX.play_cash_register()
	return true
