extends CharacterBody3D
class_name HOAPatrolCart
## Comedic low-speed HOA Security Golf Cart pursuer.
## Patrols the Estate Sale cul-de-sac when Polite Heat is 0, chases Pappy's VW
## with flashing amber lightbar & polite shoutouts when Heat >= 1, and happily stops
## for Glazed Donut Boxes or Pappy's Dad-Story Filibuster!

@export var patrol_waypoints: Array[Vector3] = []
@export var patrol_speed: float = 4.6
@export var chase_speed: float = 11.2
@export var citation_range: float = 5.4

var _visual: Node3D
var _lightbar: Node3D
var _waypoint_idx: int = 0
var _freeze_timer: float = 0.0
var _shout_cooldown: float = 3.0
var _donut_shout_done: bool = false
var _gravity: float = ProjectSettings.get_setting("physics/3d/default_gravity")

const CHASE_SHOUTS: Array[String] = [
	"SIR! NUMBERS 1 THROUGH 10 ONLY AT THIS ESTATE SALE!",
	"GET THAT VOLKSWAGEN OFF THE HOA BEGONIAS!",
	"PUT DOWN THE 1958 STARBURST CLOCK AND STEP AWAY FROM THE BUS!",
	"DISPATCH! WE HAVE AN UNPERMITTED ROOF RACK IN MAPLEWOOD!",
	"THAT'S A $150 MUNICIPAL ETIQUETTE CITATION, PAPPY!",
]
var _shout_idx: int = 0


func _ready() -> void:
	add_to_group("hoa_patrol")
	var col := CollisionShape3D.new()
	var box := BoxShape3D.new()
	box.size = Vector3(1.5, 1.85, 2.55)
	col.shape = box
	col.position = Vector3(0.0, 0.95, 0.0)
	add_child(col)

	_visual = MeshFactory.build_hoa_golf_cart_model()
	add_child(_visual)
	_lightbar = _visual.get_node_or_null("AmberLightbar") as Node3D


func apply_dad_story_freeze(duration: float) -> void:
	_freeze_timer = maxf(_freeze_timer, duration)
	HeatManager.broadcast_shoutout("HOA Guard", "Wait—a dual-port 1600cc flat-four?! Hold on, tell me how you tuned the carb...")


func _physics_process(delta: float) -> void:
	if not is_on_floor():
		velocity.y -= _gravity * delta

	_shout_cooldown = maxf(_shout_cooldown - delta, 0.0)

	# Spin amber security beacon faster during active Polite Heat pursuit
	if _lightbar != null:
		var spin := 10.0 if HeatManager.current_stars > 0 else 2.2
		_lightbar.rotation.y += delta * spin

	if _freeze_timer > 0.0:
		_freeze_timer -= delta
		velocity.x = move_toward(velocity.x, 0.0, 12.0 * delta)
		velocity.z = move_toward(velocity.z, 0.0, 12.0 * delta)
		move_and_slide()
		return

	# Check for nearby Glazed Donut Box distraction!
	var donut := _find_nearest_donut()
	if donut != null:
		var dist_donut := global_position.distance_to(donut.global_position)
		if dist_donut > 2.4:
			_steer_toward(donut.global_position, patrol_speed * 1.4, delta)
		else:
			velocity.x = move_toward(velocity.x, 0.0, 12.0 * delta)
			velocity.z = move_toward(velocity.z, 0.0, 12.0 * delta)
			if not _donut_shout_done:
				_donut_shout_done = true
				HeatManager.broadcast_shoutout("HOA Guard", "Ooh, fresh glazed donuts! Dispatch, taking a quick 10-second break...")
		move_and_slide()
		return
	else:
		_donut_shout_done = false

	# Active Polite Heat Chase vs Calm Cul-de-Sac Patrol
	if HeatManager.current_stars > 0:
		var target_pos := _get_active_player_position()
		var dist := global_position.distance_to(target_pos)
		var star_boost := 1.0 + float(HeatManager.current_stars - 1) * 0.14
		_steer_toward(target_pos, chase_speed * star_boost, delta)

		if dist <= citation_range:
			HeatManager.add_citation_pressure(delta * 0.28)
			if _shout_cooldown <= 0.0:
				_shout_cooldown = 5.0
				HeatManager.broadcast_shoutout("HOA Security Cart", CHASE_SHOUTS[_shout_idx % CHASE_SHOUTS.size()])
				_shout_idx += 1
				SoundFX.play_hoa_chirp()
		elif dist <= 18.0 and _shout_cooldown <= 0.0:
			_shout_cooldown = 7.5
			HeatManager.broadcast_shoutout("HOA Security Cart", CHASE_SHOUTS[_shout_idx % CHASE_SHOUTS.size()])
			_shout_idx += 1
	else:
		_do_patrol(delta)

	move_and_slide()


func _do_patrol(delta: float) -> void:
	if patrol_waypoints.is_empty():
		velocity.x = 0.0
		velocity.z = 0.0
		return
	var wp := patrol_waypoints[_waypoint_idx]
	if global_position.distance_to(wp) < 2.2:
		_waypoint_idx = (_waypoint_idx + 1) % patrol_waypoints.size()
		wp = patrol_waypoints[_waypoint_idx]
	_steer_toward(wp, patrol_speed, delta)


func _steer_toward(target_pos: Vector3, spd: float, delta: float) -> void:
	var to_target := target_pos - global_position
	to_target.y = 0.0
	if to_target.length() < 0.2:
		return
	var dir := to_target.normalized()
	velocity.x = lerpf(velocity.x, dir.x * spd, clampf(delta * 5.0, 0.0, 1.0))
	velocity.z = lerpf(velocity.z, dir.z * spd, clampf(delta * 5.0, 0.0, 1.0))
	var target_yaw := atan2(-dir.x, -dir.z)
	rotation.y = lerp_angle(rotation.y, target_yaw, clampf(delta * 6.0, 0.0, 1.0))


func _find_nearest_donut() -> DonutBoxDistraction:
	var best: DonutBoxDistraction = null
	var best_d := 24.0
	for node in get_tree().get_nodes_in_group("donut_distractions"):
		if node is DonutBoxDistraction:
			var d := global_position.distance_to(node.global_position)
			if d < best_d and d <= node.lure_radius:
				best_d = d
				best = node
	return best


func _get_active_player_position() -> Vector3:
	for node in get_tree().get_nodes_in_group("vehicles"):
		if node is VintageVWController and node.is_player_driving:
			return node.global_position
	for node in get_tree().get_nodes_in_group("pappy"):
		if node is Node3D:
			return node.global_position
	return Vector3.ZERO
