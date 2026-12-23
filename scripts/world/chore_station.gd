extends Node3D
class_name ChoreStation
## Interactive daily chore station around Pappy's Homestead that awards
## Homestead Points (redeemable for Pappy's RPG skill upgrades) and small bonuses.

@export var chore_id: String = "chop_firewood"
@export var chore_title: String = "Chop & Stack Firewood"
@export var reward_points: int = 25
@export var reward_cash: int = 20
@export var waters_all_crops: bool = false
@export var is_farmhouse_rest_spot: bool = false

var _beacon: MeshInstance3D
var _label: Label3D
var _time: float = 0.0


func _ready() -> void:
	add_to_group("chore_stations")
	var ring_col := Color(0.35, 0.85, 1.0) if is_farmhouse_rest_spot else Color(0.45, 0.95, 0.48)
	var mat := MaterialLibrary.make_toon(ring_col, 0.22, 0.10, false, 0.0, "grain", 1.0, 0.0, 0.3, ring_col, 1.45)
	_beacon = MeshFactory.add_torus(self, 0.60, 0.72, Vector3(0.0, 0.08, 0.0), mat)

	_label = Label3D.new()
	_label.font_size = 30
	_label.pixel_size = 0.012
	_label.outline_size = 8
	_label.position = Vector3(0.0, 1.85, 0.0)
	_label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	add_child(_label)

	HomesteadManager.homestead_changed.connect(_refresh_visuals)
	_refresh_visuals()


func _process(delta: float) -> void:
	_time += delta
	if _beacon != null and _beacon.visible:
		_beacon.position.y = 0.08 + sin(_time * 3.0) * 0.035
		var s := 1.0 + sin(_time * 2.6) * 0.06
		_beacon.scale = Vector3(s, 1.0, s)


func is_done_today() -> bool:
	if is_farmhouse_rest_spot:
		return false
	return HomesteadManager.completed_chores_today.get(chore_id, false)


func get_display_prompt() -> String:
	if is_farmhouse_rest_spot:
		return "[E] Rest on Farmhouse Porch (Advance to Next Morning & Grow Crops)"
	if is_done_today():
		return "%s — Done Today! (Rest on Farmhouse Porch for Next Day)" % chore_title
	return "[E] Do Chore: %s (+%d Homestead Pts)" % [chore_title, reward_points]


func interact() -> void:
	if is_farmhouse_rest_spot:
		HomesteadManager.rest_at_farmhouse_new_day()
		return
	if is_done_today():
		GameManager.show_toast("Chore Already Done!", "Rest on the Farmhouse Porch to start a fresh morning!")
		return
	if HomesteadManager.complete_chore(chore_id, chore_title, reward_points, reward_cash):
		if waters_all_crops:
			var watered_count := 0
			for node in get_tree().get_nodes_in_group("crop_plots"):
				if node is CropPlot:
					node.water_plot()
					watered_count += 1
			if watered_count > 0:
				HeatManager.broadcast_shoutout("Pappy", "Pumped fresh well water across all %d garden beds!" % watered_count)
	_refresh_visuals()


func _refresh_visuals() -> void:
	if _label == null or _beacon == null:
		return
	if is_farmhouse_rest_spot:
		_label.text = "🏡 FARMHOUSE PORCH\nRest & Start New Day [E]"
		_label.modulate = Color(0.70, 0.94, 1.0)
		_beacon.visible = true
	elif is_done_today():
		_label.text = "✓ %s\n(Completed Today)" % chore_title
		_label.modulate = Color(0.65, 0.68, 0.70)
		_beacon.visible = false
	else:
		_label.text = "★ CHORE: %s\n+%d Pts [E]" % [chore_title, reward_points]
		_label.modulate = Color(0.55, 1.0, 0.58)
		_beacon.visible = true
