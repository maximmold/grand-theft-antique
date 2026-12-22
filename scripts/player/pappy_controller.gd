extends CharacterBody3D
class_name PappyController
## Playable protagonist controller for Pappy: movement, stealth crouching,
## 10x jeweler's loupe appraisal, and non-violent estate-sale gadgets.

signal loupe_inspected(antique_id: String, estimated_value: int)
signal distraction_deployed(gadget_name: String, world_position: Vector3)

@export var walk_speed: float = 4.6
@export var power_walk_speed: float = 7.2
@export var sneak_speed: float = 2.4

var is_sneaking: bool = false
var is_using_loupe: bool = false
var carried_antique_id: String = ""
var gravity: float = ProjectSettings.get_setting("physics/3d/default_gravity")


func _physics_process(delta: float) -> void:
	if not is_on_floor():
		velocity.y -= gravity * delta

	var input_dir := Input.get_vector("ui_left", "ui_right", "ui_up", "ui_down")
	var direction := (transform.basis * Vector3(input_dir.x, 0.0, input_dir.y)).normalized()

	var target_speed := sneak_speed if is_sneaking else walk_speed
	if not carried_antique_id.is_empty():
		var strap_bonus := 0.05 * float(GameManager.pappy_stats.get("lift_and_strap", 1))
		target_speed *= clampf(0.75 + strap_bonus, 0.75, 1.0)

	if direction != Vector3.ZERO:
		velocity.x = direction.x * target_speed
		velocity.z = direction.z * target_speed
	else:
		velocity.x = move_toward(velocity.x, 0.0, target_speed)
		velocity.z = move_toward(velocity.z, 0.0, target_speed)

	move_and_slide()


func inspect_with_loupe(antique_id: String) -> int:
	is_using_loupe = true
	var item: Dictionary = GameManager.antiques_catalog.get(antique_id, {})
	var true_value: int = int(item.get("restored_value", 0))
	loupe_inspected.emit(antique_id, true_value)
	return true_value


func deploy_donut_box_distraction() -> void:
	distraction_deployed.emit("Fresh Box of Glazed Donuts", global_position)


func launch_dad_story_filibuster() -> String:
	return "Did I ever tell you about the dual-port 1600cc engine I rebuilt in a '67 Volkswagen Bug back in '79?"
