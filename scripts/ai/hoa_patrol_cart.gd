extends CharacterBody3D
class_name HOAPatrolCart
## Comedic low-speed HOA Security Golf Cart pursuer.
## Patrols the Estate Sale cul-de-sac when Polite Heat is 0, chases Pappy's VW
## with flashing amber lightbar, bouncing guard waving citation clipboard,
## spinning/steering wheels, and happily stops for Glazed Donut Boxes or Dad Stories!

@export var patrol_waypoints: Array[Vector3] = []
@export var patrol_speed: float = 4.6
@export var chase_speed: float = 11.2
@export var citation_range: float = 5.4

var _visual: Node3D
var _body_pivot: Node3D
var _lightbar: Node3D
var _beacon_light: OmniLight3D
var _guard_pivot: Node3D
var _guard_head: Node3D
var _guard_right_arm: Node3D
var _steer_pivots: Array[Node3D] = []
var _spin_pivots: Array[Node3D] = []

var _waypoint_idx: int = 0
var _freeze_timer: float = 0.0
var _shout_cooldown: float = 3.0
var _donut_shout_done: bool = false
var _anim_time: float = 0.0
var _prev_yaw: float = 0.0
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
	_body_pivot = _visual.find_child("BodyPivot", true, false) as Node3D
	_lightbar = _visual.find_child("AmberLightbar", true, false) as Node3D
	_beacon_light = _visual.find_child("BeaconLight", true, false) as OmniLight3D
	_guard_pivot = _visual.find_child("GuardPivot", true, false) as Node3D
	_guard_head = _visual.find_child("GuardHead", true, false) as Node3D
	_guard_right_arm = _visual.find_child("GuardRightArm", true, false) as Node3D

	var wheels := _visual.find_child("Wheels", true, false) as Node3D
	if wheels != null:
		for i in range(4):
			var st := wheels.get_node_or_null("WheelSteer_%d" % i) as Node3D
			var sp := wheels.find_child("WheelSpin_%d" % i, true, false) as Node3D
			if st != null:
				_steer_pivots.append(st)
			if sp != null:
				_spin_pivots.append(sp)
	_prev_yaw = rotation.y


func apply_dad_story_freeze(duration: float) -> void:
	_freeze_timer = maxf(_freeze_timer, duration)
	HeatManager.broadcast_shoutout("HOA Guard", "Wait—a dual-port 1600cc flat-four?! Hold on, tell me how you tuned the carb...")


func _physics_process(delta: float) -> void:
	_anim_time += delta
	if not is_on_floor():
		velocity.y -= _gravity * delta

	_shout_cooldown = maxf(_shout_cooldown - delta, 0.0)

	# Spin amber security beacon faster & flash light brighter during active Polite Heat pursuit
	var is_chasing := HeatManager.current_stars > 0 and _freeze_timer <= 0.0
	if _lightbar != null:
		var spin := 11.5 if is_chasing else 2.2
		_lightbar.rotation.y += delta * spin
	if _beacon_light != null:
		var pulse := 0.5 + 0.5 * sin(_anim_time * (14.0 if is_chasing else 3.0))
		_beacon_light.light_energy = (1.6 + pulse * 1.8) if is_chasing else (0.5 + pulse * 0.4)

	if _freeze_timer > 0.0:
		_freeze_timer -= delta
		velocity.x = move_toward(velocity.x, 0.0, 12.0 * delta)
		velocity.z = move_toward(velocity.z, 0.0, 12.0 * delta)
		move_and_slide()
		_animate_cart_and_guard(delta, false, true, false)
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
		_animate_cart_and_guard(delta, false, false, true)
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
	_animate_cart_and_guard(delta, HeatManager.current_stars > 0, false, false)


func _animate_cart_and_guard(delta: float, chasing: bool, listening_to_story: bool, eating_donuts: bool) -> void:
	var horiz_spd := Vector2(velocity.x, velocity.z).length()
	var yaw_rate := wrapf(rotation.y - _prev_yaw, -PI, PI) / maxf(delta, 0.001)
	_prev_yaw = rotation.y

	# Spin & steer golf cart wheels
	if horiz_spd > 0.08:
		var spin_step := (horiz_spd / 0.28) * delta
		for sp in _spin_pivots:
			sp.rotation.x -= spin_step
	var steer_ang := clampf(yaw_rate * 0.24, -0.45, 0.45)
	for i in range(mini(_steer_pivots.size(), 2)):
		_steer_pivots[i].rotation.y = lerpf(_steer_pivots[i].rotation.y, steer_ang, clampf(delta * 8.0, 0.0, 1.0))

	# Bouncy golf cart chassis & cornering lean
	if _body_pivot != null:
		var bounce := sin(_anim_time * 13.0) * clampf(horiz_spd / 8.0, 0.0, 1.0) * 0.032
		_body_pivot.position.y = lerpf(_body_pivot.position.y, bounce, clampf(delta * 10.0, 0.0, 1.0))
		_body_pivot.rotation.z = lerpf(_body_pivot.rotation.z, clampf(-yaw_rate * 0.07, -0.14, 0.14), clampf(delta * 7.0, 0.0, 1.0))

	# Articulated HOA Security Guard character animation!
	if _guard_pivot != null:
		var seat_bounce := sin(_anim_time * 13.0 - 0.4) * clampf(horiz_spd / 8.0, 0.0, 1.0) * 0.04
		_guard_pivot.position.y = 0.94 + seat_bounce
	if _guard_head != null:
		if listening_to_story:
			# Intently nodding along to Pappy's flat-four VW repair story!
			_guard_head.rotation.x = sin(_anim_time * 5.2) * 0.22
			_guard_head.rotation.y = sin(_anim_time * 1.4) * 0.18
		elif eating_donuts:
			_guard_head.rotation.x = 0.24 + sin(_anim_time * 7.5) * 0.10
			_guard_head.rotation.y = sin(_anim_time * 2.2) * 0.14
		else:
			_guard_head.rotation.x = lerpf(_guard_head.rotation.x, 0.0, clampf(delta * 6.0, 0.0, 1.0))
			_guard_head.rotation.y = lerpf(_guard_head.rotation.y, clampf(yaw_rate * 0.22, -0.45, 0.45), clampf(delta * 6.0, 0.0, 1.0))
	if _guard_right_arm != null:
		if chasing:
			# Frantically waving the HOA Citation Clipboard overhead!
			_guard_right_arm.rotation.x = lerpf(_guard_right_arm.rotation.x, 2.15 + sin(_anim_time * 12.0) * 0.35, clampf(delta * 9.0, 0.0, 1.0))
			_guard_right_arm.rotation.z = lerpf(_guard_right_arm.rotation.z, -0.35 + cos(_anim_time * 12.0) * 0.22, clampf(delta * 9.0, 0.0, 1.0))
		else:
			_guard_right_arm.rotation.x = lerpf(_guard_right_arm.rotation.x, 0.90, clampf(delta * 6.0, 0.0, 1.0))
			_guard_right_arm.rotation.z = lerpf(_guard_right_arm.rotation.z, -0.24, clampf(delta * 6.0, 0.0, 1.0))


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
