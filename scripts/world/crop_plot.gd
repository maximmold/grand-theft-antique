extends Node3D
class_name CropPlot
## Interactive raised garden bed at Pappy's Homestead for heirloom produce
## and state-licensed medicinal marijuana plants.

enum Stage { EMPTY, SEEDED, SPROUTING, READY }

@export var crop_id: String = "heirloom_tomatoes"
@export var start_mature: bool = false

var stage: Stage = Stage.EMPTY
var is_watered: bool = false
var _growth_timer: float = 0.0
var _grow_duration: float = 24.0
var _plants_root: Node3D
var _soil_mesh: MeshInstance3D
var _status_label: Label3D


func _ready() -> void:
	add_to_group("crop_plots")
	var data: Dictionary = HomesteadManager.crops_catalog.get(crop_id, {})
	_grow_duration = float(data.get("grow_seconds", 24.0))

	_build_raised_bed()
	if start_mature:
		stage = Stage.READY
		is_watered = true
	else:
		stage = Stage.SEEDED
		is_watered = false

	_rebuild_plant_visuals()
	HomesteadManager.new_day_started.connect(_on_new_day)


func _build_raised_bed() -> void:
	var wood_mat := MeshFactory.make_mat(Color(0.45, 0.31, 0.18), 0.88)
	var soil_mat := MeshFactory.make_mat(Color(0.28, 0.19, 0.12), 0.96)

	# Timber raised bed frame
	MeshFactory.add_box(self, Vector3(3.4, 0.42, 2.0), Vector3(0.0, 0.21, 0.0), wood_mat)
	_soil_mesh = MeshFactory.add_box(self, Vector3(3.12, 0.12, 1.72), Vector3(0.0, 0.40, 0.0), soil_mat)

	_plants_root = Node3D.new()
	_plants_root.name = "PlantsRoot"
	_plants_root.position = Vector3(0.0, 0.46, 0.0)
	add_child(_plants_root)

	_status_label = Label3D.new()
	_status_label.font_size = 28
	_status_label.pixel_size = 0.011
	_status_label.outline_size = 8
	_status_label.position = Vector3(0.0, 1.55, 0.0)
	_status_label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	add_child(_status_label)


func _process(delta: float) -> void:
	if (stage == Stage.SEEDED or stage == Stage.SPROUTING) and is_watered:
		_growth_timer += delta
		var half := _grow_duration * 0.5
		if stage == Stage.SEEDED and _growth_timer >= half:
			stage = Stage.SPROUTING
			_rebuild_plant_visuals()
		elif _growth_timer >= _grow_duration:
			stage = Stage.READY
			_rebuild_plant_visuals()


func get_display_prompt() -> String:
	var data: Dictionary = HomesteadManager.crops_catalog.get(crop_id, {})
	var cname: String = data.get("name", crop_id)
	var seed_cost: int = int(data.get("seed_cost", 15))
	match stage:
		Stage.EMPTY:
			return "[E] Plant %s ($%d seeds)" % [cname, seed_cost]
		Stage.SEEDED, Stage.SPROUTING:
			if not is_watered:
				return "[E] Water %s" % cname
			var remain := maxi(1, int(ceilf(_grow_duration - _growth_timer)))
			return "%s Growing... (%ds — or Rest on Porch)" % [cname, remain]
		Stage.READY:
			return "[E] Harvest %s (+%d Homestead Pts!)" % [cname, int(data.get("homestead_points", 20))]
	return ""


func interact() -> void:
	var data: Dictionary = HomesteadManager.crops_catalog.get(crop_id, {})
	match stage:
		Stage.EMPTY:
			var cost: int = int(data.get("seed_cost", 15))
			if EconomyManager.cash_balance < cost:
				GameManager.show_toast("Need Seed Cash", "You need $%d for %s seeds—do a chore or sell a harvest!" % [cost, data.get("name", crop_id)])
				return
			EconomyManager.cash_balance -= cost
			EconomyManager.balance_changed.emit(EconomyManager.cash_balance)
			stage = Stage.SEEDED
			is_watered = true
			_growth_timer = 0.0
			SoundFX.play_donut_drop()
			_rebuild_plant_visuals()
			GameManager.show_toast("PLANTED & WATERED!", "%s planted in Pappy's raised bed!" % data.get("name", crop_id))
		Stage.SEEDED, Stage.SPROUTING:
			if not is_watered:
				water_plot()
				GameManager.show_toast("GARDEN WATERED!", "%s is soaking up that Blue Ridge sunshine!" % data.get("name", crop_id))
		Stage.READY:
			HomesteadManager.record_harvest(crop_id)
			stage = Stage.EMPTY
			is_watered = false
			_growth_timer = 0.0
			_rebuild_plant_visuals()


func water_plot() -> void:
	if stage == Stage.SEEDED or stage == Stage.SPROUTING:
		is_watered = true
		_rebuild_plant_visuals()


func _on_new_day(_day: int) -> void:
	if (stage == Stage.SEEDED or stage == Stage.SPROUTING) and is_watered:
		stage = Stage.READY
		_growth_timer = _grow_duration
		_rebuild_plant_visuals()


func _rebuild_plant_visuals() -> void:
	for c in _plants_root.get_children():
		c.queue_free()

	# Darken soil when watered
	if _soil_mesh != null:
		var soil_col := Color(0.18, 0.11, 0.07) if is_watered else Color(0.32, 0.23, 0.15)
		_soil_mesh.material_override = MeshFactory.make_mat(soil_col, 0.96)

	var data: Dictionary = HomesteadManager.crops_catalog.get(crop_id, {})
	var cname: String = data.get("name", crop_id)
	var is_med: bool = data.get("category", "produce") == "medicinal_cannabis"

	match stage:
		Stage.EMPTY:
			_status_label.text = "%s\n(Empty Bed)" % cname
			_status_label.modulate = Color(0.85, 0.85, 0.85)
		Stage.SEEDED:
			_status_label.text = "%s\n%s" % [cname, "Growing..." if is_watered else "Needs Water [E]"]
			_status_label.modulate = Color(0.75, 0.95, 0.72) if is_watered else Color(1.0, 0.78, 0.35)
			_spawn_plant_row(0.22, is_med, false)
		Stage.SPROUTING:
			_status_label.text = "%s\nSprouting!" % cname
			_status_label.modulate = Color(0.55, 0.95, 0.55)
			_spawn_plant_row(0.52, is_med, false)
		Stage.READY:
			_status_label.text = "✨ %s\nREADY TO HARVEST [E]" % cname
			_status_label.modulate = Color(1.0, 0.90, 0.32)
			_spawn_plant_row(0.88, is_med, true)


func _spawn_plant_row(height_scale: float, is_med: bool, show_fruit: bool) -> void:
	var leaf_col := Color(0.16, 0.58, 0.26) if is_med else Color(0.24, 0.56, 0.22)
	var leaf_mat := MeshFactory.make_mat(leaf_col, 0.80)
	var stem_mat := MeshFactory.make_mat(Color(0.22, 0.42, 0.18), 0.85)
	var bud_mat := MeshFactory.make_mat(Color(0.46, 0.82, 0.40), 0.65, 0.0, Color(0.32, 0.75, 0.30), 0.35)
	var tomato_mat := MeshFactory.make_mat(Color(0.88, 0.18, 0.14), 0.40)
	var corn_mat := MeshFactory.make_mat(Color(0.96, 0.82, 0.22), 0.55)
	var pumpkin_mat := MeshFactory.make_mat(Color(0.92, 0.46, 0.10), 0.55)

	for x_pos in [-0.95, 0.0, 0.95]:
		for z_pos in [-0.42, 0.42]:
			var p := Vector3(x_pos, 0.0, z_pos)
			if is_med:
				# Tiered bushy legal medicinal cannabis plant silhouette
				MeshFactory.add_cyl(_plants_root, 0.04, 0.06, 0.85 * height_scale, p + Vector3(0.0, 0.42 * height_scale, 0.0), stem_mat)
				for tier in range(3):
					var ty := (0.28 + float(tier) * 0.26) * height_scale
					var rad := (0.36 - float(tier) * 0.07) * height_scale
					for a in range(5):
						var ang := float(a) * (TAU / 5.0) + float(tier) * 0.5
						MeshFactory.add_box(
							_plants_root,
							Vector3(rad * 1.4, 0.05, 0.10),
							p + Vector3(cos(ang) * rad * 0.55, ty, sin(ang) * rad * 0.55),
							leaf_mat,
							Vector3(0.0, -rad_to_deg(ang), -12.0)
						)
				if show_fruit:
					MeshFactory.add_sphere(_plants_root, 0.14, p + Vector3(0.0, 0.94 * height_scale, 0.0), bud_mat)
			elif crop_id == "giant_pumpkins":
				MeshFactory.add_box(_plants_root, Vector3(0.55 * height_scale, 0.08, 0.45 * height_scale), p + Vector3(0.0, 0.05, 0.0), leaf_mat)
				if show_fruit:
					MeshFactory.add_sphere(_plants_root, 0.24, p + Vector3(0.0, 0.22, 0.0), pumpkin_mat, Vector3(1.15, 0.82, 1.15))
			elif crop_id == "sweet_corn":
				MeshFactory.add_cyl(_plants_root, 0.05, 0.08, 1.25 * height_scale, p + Vector3(0.0, 0.62 * height_scale, 0.0), stem_mat)
				if show_fruit:
					MeshFactory.add_cyl(_plants_root, 0.08, 0.09, 0.28, p + Vector3(0.11, 0.72 * height_scale, 0.0), corn_mat, Vector3(0.0, 0.0, -24.0))
			else:
				# Heirloom Tomatoes
				MeshFactory.add_cyl(_plants_root, 0.05, 0.06, 0.80 * height_scale, p + Vector3(0.0, 0.40 * height_scale, 0.0), stem_mat)
				MeshFactory.add_sphere(_plants_root, 0.26 * height_scale, p + Vector3(0.0, 0.52 * height_scale, 0.0), leaf_mat)
				if show_fruit:
					MeshFactory.add_sphere(_plants_root, 0.09, p + Vector3(0.15, 0.55 * height_scale, 0.10), tomato_mat)
					MeshFactory.add_sphere(_plants_root, 0.09, p + Vector3(-0.14, 0.45 * height_scale, -0.08), tomato_mat)
