extends CharacterBody3D
class_name VintageVWController
## Playable arcade driving & roof-rack cargo stability controller for vintage
## air-cooled Volkswagen Beetles (Bugs) and Type 2 Split-Window / Bay-Window Microbuses.

signal driver_exited(pappy: PappyController, vehicle: VintageVWController)
signal roof_rack_cargo_wobbled(wobble_intensity: float, mint_condition_remaining: float)

@export var vehicle_id: String = "vw_bus_65_kombi"
@export var body_color: Color = Color(0.18, 0.56, 0.58)
@export var top_color: Color = Color(0.95, 0.92, 0.84)

var is_player_driving: bool = false
var current_speed: float = 0.0
var max_forward_speed: float = 19.0
var max_reverse_speed: float = 7.5
var accel_rate: float = 11.5
var turn_rate: float = 2.05

var _driver: PappyController = null
var _visual: Node3D
var _roof_anchor: Node3D
var _wheels_root: Node3D
var _gravity: float = ProjectSettings.get_setting("physics/3d/default_gravity")
var _wobble_warn_cooldown: float = 0.0
var _paint_cycle_idx: int = 0

const PAY_N_PATINA_COLORS: Array[Color] = [
	Color(0.20, 0.62, 0.60), # Seafoam Turquoise
	Color(0.84, 0.24, 0.20), # Ruby Red
	Color(0.92, 0.76, 0.24), # Shantung Yellow
	Color(0.90, 0.44, 0.26), # Sunset Coral Orange
	Color(0.38, 0.64, 0.42), # Beryl Vintage Green
	Color(0.32, 0.54, 0.78), # Dove Coastal Blue
]


func _ready() -> void:
	add_to_group("vehicles")
	_apply_catalog_tuning()
	_build_visual_and_collider()
	GameManager.heist_loot_changed.connect(_sync_roof_rack_visuals)


func _apply_catalog_tuning() -> void:
	var data: Dictionary = GameManager.vehicles_catalog.get(vehicle_id, {})
	if data.is_empty():
		return
	var mph := float(data.get("top_speed_mph", 60.0))
	max_forward_speed = mph * 0.34
	accel_rate = 6.5 + float(data.get("acceleration", 5.0)) * 1.15
	turn_rate = 1.45 + float(data.get("handling", 7.0)) * 0.12


func _build_visual_and_collider() -> void:
	var data: Dictionary = GameManager.vehicles_catalog.get(vehicle_id, {})
	var category: String = data.get("category", "vw_bus")

	var col := CollisionShape3D.new()
	var box := BoxShape3D.new()
	if category == "vw_bug":
		box.size = Vector3(1.85, 1.55, 3.80)
		col.position = Vector3(0.0, 0.85, 0.0)
		_visual = MeshFactory.build_vw_bug_model(body_color, vehicle_id == "vw_baja_bug_73")
	else:
		box.size = Vector3(2.15, 2.20, 4.65)
		col.position = Vector3(0.0, 1.15, 0.0)
		_visual = MeshFactory.build_vw_bus_model(
			body_color,
			top_color,
			vehicle_id == "vw_bus_62_samba",
			vehicle_id == "vw_bus_74_westy"
		)
	col.shape = box
	add_child(col)
	add_child(_visual)

	_roof_anchor = _visual.get_node_or_null("RoofRackCargoAnchor") as Node3D
	_wheels_root = _visual.get_node_or_null("Wheels") as Node3D


func get_vehicle_display_name() -> String:
	var data: Dictionary = GameManager.vehicles_catalog.get(vehicle_id, {})
	return data.get("name", vehicle_id)


func get_speed_mph() -> int:
	return int(round(absf(current_speed) * 2.85))


func enter_driver_seat(pappy: PappyController) -> void:
	_driver = pappy
	is_player_driving = true
	GameManager.switch_vehicle(vehicle_id)
	_sync_roof_rack_visuals(GameManager.unbanked_loot)
	SoundFX.play_vw_horn()
	var radio := GameManager.get_current_radio_info()
	GameManager.show_toast("NOW DRIVING: %s" % get_vehicle_display_name(), "Radio (%s): \"%s\"" % [radio["name"], radio["line"]])


func exit_driver_seat() -> void:
	if not is_player_driving or _driver == null:
		return
	is_player_driving = false
	var exit_offset := global_transform.basis.x * -2.2 + Vector3(0.0, 0.25, 0.0)
	var pappy := _driver
	_driver = null
	pappy.set_on_foot_active(true, global_position + exit_offset)
	_clear_roof_rack_visuals()
	driver_exited.emit(pappy, self)


func apply_pay_n_patina_respray() -> void:
	_paint_cycle_idx = (_paint_cycle_idx + 1) % PAY_N_PATINA_COLORS.size()
	body_color = PAY_N_PATINA_COLORS[_paint_cycle_idx]
	for mesh_name in ["PrimaryBodyMesh", "BugRoofDome", "BugFrontHood"]:
		var mesh_node := _visual.get_node_or_null(mesh_name) as MeshInstance3D
		if mesh_node != null and mesh_node.material_override is StandardMaterial3D:
			var mat := (mesh_node.material_override as StandardMaterial3D).duplicate() as StandardMaterial3D
			mat.albedo_color = body_color
			mesh_node.material_override = mat


func _physics_process(delta: float) -> void:
	_wobble_warn_cooldown = maxf(_wobble_warn_cooldown - delta, 0.0)
	if not is_on_floor():
		velocity.y -= _gravity * delta

	var throttle := 0.0
	var steer := 0.0
	var handbrake := false

	if is_player_driving:
		throttle = Input.get_axis("move_backward", "move_forward")
		steer = Input.get_axis("move_right", "move_left")
		handbrake = Input.is_action_pressed("sprint")

		if Input.is_action_just_pressed("interact"):
			exit_driver_seat()
			return
		if Input.is_action_just_pressed("horn"):
			SoundFX.play_vw_horn()
		if Input.is_action_just_pressed("radio_next"):
			GameManager.cycle_radio_station()
			var r := GameManager.get_current_radio_info()
			GameManager.show_toast(r["name"], r["line"])
		if Input.is_action_just_pressed("deploy_donuts") and _driver != null:
			_driver.global_position = global_position + global_transform.basis.z * 2.8
			_driver.deploy_donut_box_distraction()
		if Input.is_action_just_pressed("drink_chill_tea"):
			HomesteadManager.drink_chill_tea()

	var wrench_lvl := float(GameManager.pappy_stats.get("air_cooled_wrenching", 1))
	var top_spd := max_forward_speed * (1.0 + 0.08 * (wrench_lvl - 1.0))
	var eff_accel := accel_rate * (1.0 + 0.08 * (wrench_lvl - 1.0))

	if handbrake:
		current_speed = move_toward(current_speed, 0.0, eff_accel * 1.8 * delta)
	elif throttle > 0.05:
		current_speed = move_toward(current_speed, top_spd * throttle, eff_accel * delta)
	elif throttle < -0.05:
		current_speed = move_toward(current_speed, max_reverse_speed * throttle, eff_accel * 1.2 * delta)
	else:
		current_speed = move_toward(current_speed, 0.0, 9.5 * delta)

	if absf(current_speed) > 0.45:
		var steer_dir := 1.0 if current_speed >= 0.0 else -1.0
		var speed_factor := clampf(absf(current_speed) / 6.0, 0.35, 1.0)
		rotation.y += steer * turn_rate * steer_dir * speed_factor * delta

	var forward := -global_transform.basis.z
	velocity.x = forward.x * current_speed
	velocity.z = forward.z * current_speed
	move_and_slide()

	# Bouncy classic VW torsion-bar body roll & wheel spinning
	if _visual != null:
		var target_roll := -steer * clampf(current_speed / 12.0, -1.0, 1.0) * 0.10
		var target_pitch := -throttle * 0.035
		_visual.rotation.z = lerpf(_visual.rotation.z, target_roll, clampf(delta * 7.0, 0.0, 1.0))
		_visual.rotation.x = lerpf(_visual.rotation.x, target_pitch, clampf(delta * 7.0, 0.0, 1.0))

	if _wheels_root != null and absf(current_speed) > 0.1:
		for wheel in _wheels_root.get_children():
			if wheel is Node3D:
				wheel.rotation.x -= current_speed * delta * 2.1

	if is_player_driving:
		_update_roof_rack_stability(steer, delta)


func _update_roof_rack_stability(steer_input: float, delta: float) -> void:
	if GameManager.unbanked_loot.is_empty():
		return
	var lateral_load := absf(steer_input) * absf(current_speed)
	if _roof_anchor != null:
		_roof_anchor.rotation.z = lerpf(_roof_anchor.rotation.z, -steer_input * clampf(absf(current_speed) / 14.0, 0.0, 1.0) * 0.24, clampf(delta * 8.0, 0.0, 1.0))

	var strap_skill := float(GameManager.pappy_stats.get("lift_and_strap", 1))
	var threshold := 12.0 + strap_skill * 2.2
	if lateral_load > threshold:
		var wear := (lateral_load - threshold) * 0.008 * delta
		GameManager.apply_roof_rack_wear(wear)
		var avg_cond := GameManager.get_average_loot_condition()
		roof_rack_cargo_wobbled.emit(lateral_load, avg_cond)
		if _wobble_warn_cooldown <= 0.0:
			_wobble_warn_cooldown = 4.5
			HeatManager.broadcast_shoutout("Pappy", "Whoa—easy on the turns! The antiques on the VW roof rack are rattling!")


func _sync_roof_rack_visuals(items: Array[Dictionary]) -> void:
	if _roof_anchor == null or not is_player_driving:
		return
	_clear_roof_rack_visuals()
	for i in range(mini(items.size(), 5)):
		var antique_id: String = items[i].get("antique_id", "")
		var prop := MeshFactory.build_antique_mesh(antique_id)
		prop.scale = Vector3(0.68, 0.68, 0.68)
		var x_slot := -0.35 if i % 2 == 0 else 0.35
		var z_slot := -0.75 + float(int(i / 2)) * 0.72
		prop.position = Vector3(x_slot, 0.0, z_slot)
		_roof_anchor.add_child(prop)


func _clear_roof_rack_visuals() -> void:
	if _roof_anchor == null:
		return
	for child in _roof_anchor.get_children():
		child.queue_free()
