extends Node3D
class_name CropPlot
## Interactive raised garden bed at Pappy's Homestead for heirloom produce
## and state-licensed medicinal marijuana plants, with wind-swaying foliage
## and springy growth animations.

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

	_rebuild_plant_visuals(false)
	HomesteadManager.new_day_started.connect(_on_new_day)


func _build_raised_bed() -> void:
	var wood_mat := MaterialLibrary.make_surface("wood", Color(0.48, 0.33, 0.19), 0.88, 0.0, 0.9, 0.65)
	var corner_mat := MaterialLibrary.make_surface("wood", Color(0.36, 0.24, 0.14), 0.90, 0.0, 0.9, 0.65)
	var soil_mat := MaterialLibrary.make_surface("grass", Color(0.28, 0.19, 0.12), 0.96, 0.0, 1.4, 0.80)

	# Timber raised bed frame with corner posts & beveled lip
	MeshFactory.add_box(self, Vector3(3.4, 0.42, 2.0), Vector3(0.0, 0.21, 0.0), wood_mat)
	for cx in [-1.66, 1.66]:
		for cz in [-0.96, 0.96]:
			MeshFactory.add_box(self, Vector3(0.16, 0.50, 0.16), Vector3(cx, 0.25, cz), corner_mat)
	_soil_mesh = MeshFactory.add_box(self, Vector3(3.12, 0.12, 1.72), Vector3(0.0, 0.40, 0.0), soil_mat)

	_plants_root = Node3D.new()
	_plants_root.name = "PlantsRoot"
	_plants_root.position = Vector3(0.0, 0.46, 0.0)
	add_child(_plants_root)

	_status_label = Label3D.new()
	_status_label.font_size = 28
	_status_label.pixel_size = 0.011
	_status_label.outline_size = 8
	_status_label.position = Vector3(0.0, 1.65, 0.0)
	_status_label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	add_child(_status_label)


func _process(delta: float) -> void:
	if (stage == Stage.SEEDED or stage == Stage.SPROUTING) and is_watered:
		_growth_timer += delta
		var half := _grow_duration * 0.5
		if stage == Stage.SEEDED and _growth_timer >= half:
			stage = Stage.SPROUTING
			_rebuild_plant_visuals(true)
		elif _growth_timer >= _grow_duration:
			stage = Stage.READY
			_rebuild_plant_visuals(true)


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
			_rebuild_plant_visuals(true)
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
			_rebuild_plant_visuals(false)


func water_plot() -> void:
	if stage == Stage.SEEDED or stage == Stage.SPROUTING:
		is_watered = true
		_rebuild_plant_visuals(true)


func _on_new_day(_day: int) -> void:
	if (stage == Stage.SEEDED or stage == Stage.SPROUTING) and is_watered:
		stage = Stage.READY
		_growth_timer = _grow_duration
		_rebuild_plant_visuals(true)


func _rebuild_plant_visuals(animate_pop: bool = true) -> void:
	for c in _plants_root.get_children():
		c.queue_free()

	# Darken rich soil when watered
	if _soil_mesh != null:
		var soil_col := Color(0.17, 0.11, 0.07) if is_watered else Color(0.34, 0.24, 0.16)
		_soil_mesh.material_override = MaterialLibrary.make_surface("grass", soil_col, 0.95, 0.0, 1.4, 0.80)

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
			_spawn_plant_row(0.28, is_med, false)
		Stage.SPROUTING:
			_status_label.text = "%s\nSprouting!" % cname
			_status_label.modulate = Color(0.55, 0.95, 0.55)
			_spawn_plant_row(0.60, is_med, false)
		Stage.READY:
			_status_label.text = "✨ %s\nREADY TO HARVEST [E]" % cname
			_status_label.modulate = Color(1.0, 0.90, 0.32)
			_spawn_plant_row(0.95, is_med, true)

	if animate_pop and stage != Stage.EMPTY:
		_plants_root.scale = Vector3(1.0, 0.18, 1.0)
		var tw := create_tween()
		tw.tween_property(_plants_root, "scale", Vector3.ONE, 0.42).set_trans(Tween.TRANS_BACK).set_ease(Tween.EASE_OUT)


func _spawn_plant_row(height_scale: float, is_med: bool, show_fruit: bool) -> void:
	var leaf_col := Color(0.15, 0.56, 0.24) if is_med else Color(0.22, 0.54, 0.20)
	var tip_col := Color(0.32, 0.74, 0.34) if is_med else Color(0.40, 0.70, 0.26)
	var leaf_mat := MaterialLibrary.make_foliage(leaf_col, tip_col, 0.06, 2.2, 1.1)
	var stem_mat := MaterialLibrary.make_toon(Color(0.22, 0.44, 0.18), 0.82, 0.0, false)
	var bud_mat := MaterialLibrary.make_toon(Color(0.46, 0.84, 0.42), 0.55, 0.0, true, 0.006, "grain", 6.0, 0.10, 0.35, Color(0.36, 0.78, 0.34), 0.38)
	var tomato_mat := MaterialLibrary.make_toon(Color(0.88, 0.16, 0.12), 0.28, 0.0, true, 0.006)
	var corn_mat := MaterialLibrary.make_toon(Color(0.96, 0.82, 0.22), 0.45, 0.0, true, 0.006)
	var pumpkin_mat := MaterialLibrary.make_toon(Color(0.92, 0.44, 0.08), 0.48, 0.0, true, 0.009)

	for x_pos in [-0.95, 0.0, 0.95]:
		for z_pos in [-0.42, 0.42]:
			var p := Vector3(x_pos, 0.0, z_pos)
			if is_med:
				# Sculpted bushy legal medicinal cannabis plant with serrated fan-leaf whorls & frosty colas!
				MeshFactory.add_cyl(_plants_root, 0.032, 0.055, 0.92 * height_scale, p + Vector3(0.0, 0.46 * height_scale, 0.0), stem_mat, Vector3.ZERO, "", 10)
				for tier in range(3):
					var ty := (0.28 + float(tier) * 0.26) * height_scale
					var rad := (0.38 - float(tier) * 0.07) * height_scale
					for a in range(7):
						var ang := float(a) * (TAU / 7.0) + float(tier) * 0.45
						var leaf := MeshFactory.add_sphere(
							_plants_root,
							0.10,
							p + Vector3(cos(ang) * rad * 0.58, ty, sin(ang) * rad * 0.58),
							leaf_mat,
							Vector3(rad * 4.8, 0.24, 0.75),
							"",
							10,
							6
						)
						leaf.rotation_degrees = Vector3(0.0, -rad_to_deg(ang), -14.0)
				if show_fruit:
					MeshFactory.add_capsule(_plants_root, 0.095, 0.28, p + Vector3(0.0, 0.96 * height_scale, 0.0), bud_mat)
					MeshFactory.add_sphere(_plants_root, 0.075, p + Vector3(0.14, 0.74 * height_scale, 0.08), bud_mat)
					MeshFactory.add_sphere(_plants_root, 0.075, p + Vector3(-0.14, 0.72 * height_scale, -0.08), bud_mat)
			elif crop_id == "giant_pumpkins":
				for a in range(4):
					var ang := float(a) * (TAU / 4.0) + 0.3
					MeshFactory.add_sphere(_plants_root, 0.16 * height_scale, p + Vector3(cos(ang) * 0.24, 0.08, sin(ang) * 0.24), leaf_mat, Vector3(1.5, 0.32, 1.3), "", 10, 6)
				if show_fruit:
					# Ribbed heirloom pumpkin silhouette + curled stem
					for rib in range(4):
						var ra := float(rib) * (PI / 4.0)
						var lobe := MeshFactory.add_sphere(_plants_root, 0.24, p + Vector3(0.0, 0.22, 0.0), pumpkin_mat, Vector3(1.18, 0.80, 0.85), "", 12, 8)
						lobe.rotation.y = ra
					MeshFactory.add_cyl(_plants_root, 0.025, 0.045, 0.14, p + Vector3(0.0, 0.42, 0.0), stem_mat, Vector3(12.0, 0.0, 8.0), "", 8)
			elif crop_id == "sweet_corn":
				MeshFactory.add_cyl(_plants_root, 0.04, 0.075, 1.32 * height_scale, p + Vector3(0.0, 0.66 * height_scale, 0.0), stem_mat, Vector3.ZERO, "", 10)
				for lf in range(3):
					var la := float(lf) * (TAU / 3.0)
					var blade := MeshFactory.add_sphere(_plants_root, 0.10, p + Vector3(cos(la) * 0.18, (0.45 + float(lf) * 0.26) * height_scale, sin(la) * 0.18), leaf_mat, Vector3(2.8, 0.22, 0.65), "", 8, 5)
					blade.rotation_degrees = Vector3(0.0, -rad_to_deg(la), -28.0)
				if show_fruit:
					MeshFactory.add_capsule(_plants_root, 0.078, 0.32, p + Vector3(0.11, 0.74 * height_scale, 0.0), corn_mat, Vector3(0.0, 0.0, -24.0))
			else:
				# Heirloom Tomatoes with layered leafy bush & glossy red tomatoes
				MeshFactory.add_cyl(_plants_root, 0.04, 0.06, 0.86 * height_scale, p + Vector3(0.0, 0.43 * height_scale, 0.0), stem_mat, Vector3.ZERO, "", 10)
				MeshFactory.add_sphere(_plants_root, 0.25 * height_scale, p + Vector3(0.0, 0.56 * height_scale, 0.0), leaf_mat, Vector3(1.15, 0.95, 1.15), "", 12, 8)
				MeshFactory.add_sphere(_plants_root, 0.18 * height_scale, p + Vector3(0.12, 0.42 * height_scale, -0.08), leaf_mat, Vector3(1.1, 0.9, 1.1), "", 10, 6)
				if show_fruit:
					MeshFactory.add_sphere(_plants_root, 0.085, p + Vector3(0.17, 0.58 * height_scale, 0.11), tomato_mat, Vector3(1.05, 0.88, 1.05))
					MeshFactory.add_sphere(_plants_root, 0.085, p + Vector3(-0.15, 0.46 * height_scale, -0.09), tomato_mat, Vector3(1.05, 0.88, 1.05))
					MeshFactory.add_sphere(_plants_root, 0.075, p + Vector3(0.04, 0.66 * height_scale, -0.15), tomato_mat, Vector3(1.05, 0.88, 1.05))
