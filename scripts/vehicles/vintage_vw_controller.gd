extends VehicleBody3D
class_name VintageVWController
## Driving & roof-rack cargo balance controller tuned for air-cooled Volkswagen Bugs and Type 2 Buses.

signal roof_rack_cargo_wobbled(wobble_intensity: float, mint_condition_remaining: float)

@export var vehicle_id: String = "vw_bus_65_kombi"
@export var base_engine_force: float = 1450.0
@export var max_steer_angle: float = 0.42

var loaded_roof_cargo: Array[Dictionary] = []
var cargo_mint_condition: float = 1.0


func _physics_process(delta: float) -> void:
	var wrenching_level: int = GameManager.pappy_stats.get("air_cooled_wrenching", 1)
	var torque_multiplier: float = 1.0 + (0.08 * float(wrenching_level - 1))

	var throttle_input := Input.get_axis("ui_down", "ui_up")
	var steer_input := Input.get_axis("ui_right", "ui_left")

	steering = move_toward(steering, steer_input * max_steer_angle, 2.2 * delta)
	engine_force = throttle_input * base_engine_force * torque_multiplier

	_update_roof_rack_stability(steer_input, delta)


func strap_antique_to_roof_rack(antique_entry: Dictionary) -> void:
	loaded_roof_cargo.append(antique_entry)


func _update_roof_rack_stability(steer_input: float, delta: float) -> void:
	if loaded_roof_cargo.is_empty():
		return
	var lateral_load := absf(steer_input) * linear_velocity.length()
	var strap_skill := float(GameManager.pappy_stats.get("lift_and_strap", 1))
	var wobble_threshold := 6.5 + (strap_skill * 1.2)

	if lateral_load > wobble_threshold:
		var wear := (lateral_load - wobble_threshold) * 0.008 * delta
		cargo_mint_condition = clampf(cargo_mint_condition - wear, 0.25, 1.0)
		roof_rack_cargo_wobbled.emit(lateral_load, cargo_mint_condition)
