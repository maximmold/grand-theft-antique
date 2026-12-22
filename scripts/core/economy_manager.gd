extends Node
## Manages Pappy's Antiques & Curiosities storefront, restoration workbench, and Living Museum.

signal balance_changed(new_balance: int)
signal antique_acquired(item_entry: Dictionary)
signal antique_restored(instance_id: int)
signal museum_exhibit_added(item_entry: Dictionary, daily_prestige: int)

var cash_balance: int = 500
var shop_level: int = 1
var shop_inventory: Array[Dictionary] = []
var museum_exhibits: Array[Dictionary] = []
var _next_instance_id: int = 1


func acquire_antique(antique_id: String, haggled_price: int, condition: float = 1.0) -> bool:
	if haggled_price > cash_balance:
		return false
	var template: Dictionary = GameManager.antiques_catalog.get(antique_id, {})
	if template.is_empty():
		return false

	cash_balance -= haggled_price
	balance_changed.emit(cash_balance)

	var entry := {
		"instance_id": _next_instance_id,
		"antique_id": antique_id,
		"name": template["name"],
		"condition": clampf(condition, 0.1, 1.0),
		"is_restored": false,
		"raw_value": int(template["raw_appraised_value"]),
		"restored_value": int(template["restored_value"]),
		"museum_prestige_per_day": int(template["museum_prestige_per_day"]),
	}
	_next_instance_id += 1
	shop_inventory.append(entry)
	antique_acquired.emit(entry)
	return true


func restore_antique(instance_id: int) -> bool:
	for entry: Dictionary in shop_inventory:
		if entry["instance_id"] == instance_id and not entry["is_restored"]:
			entry["is_restored"] = true
			entry["condition"] = 1.0
			antique_restored.emit(instance_id)
			return true
	return false


func sell_antique(instance_id: int, dad_charm_level: int = 1) -> int:
	for i in range(shop_inventory.size()):
		var entry: Dictionary = shop_inventory[i]
		if entry["instance_id"] == instance_id:
			var base_price: int = entry["restored_value"] if entry["is_restored"] else entry["raw_value"]
			var charm_multiplier: float = 1.0 + (0.05 * float(dad_charm_level - 1))
			var payout := int(round(float(base_price) * float(entry["condition"]) * charm_multiplier))
			shop_inventory.remove_at(i)
			cash_balance += payout
			balance_changed.emit(cash_balance)
			return payout
	return 0


func donate_to_pappys_museum(instance_id: int) -> bool:
	for i in range(shop_inventory.size()):
		var entry: Dictionary = shop_inventory[i]
		if entry["instance_id"] == instance_id:
			shop_inventory.remove_at(i)
			museum_exhibits.append(entry)
			museum_exhibit_added.emit(entry, entry["museum_prestige_per_day"])
			return true
	return false


func collect_daily_museum_ticket_revenue() -> int:
	var daily_total: int = 0
	for exhibit: Dictionary in museum_exhibits:
		daily_total += int(exhibit["museum_prestige_per_day"])
	cash_balance += daily_total
	balance_changed.emit(cash_balance)
	return daily_total
