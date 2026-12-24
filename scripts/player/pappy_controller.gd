extends CharacterBody3D
class_name PappyController
## Playable protagonist controller for Pappy: third-person walking, sneaking,
## procedural skeletal rig animation (walk/power-walk/sneak/carry/interact/storytelling/look-at),
## antique appraisal & grabbing, entering vintage VW Bugs/Buses, Donut Box distractions,
## and Dad-Story Filibusters.

signal entered_vehicle(vehicle: VintageVWController)
signal shop_dropoff_triggered(banked_count: int)

@export var walk_speed: float = 5.4
@export var power_walk_speed: float = 8.4
@export var sneak_speed: float = 2.8

var is_active_player: bool = true
var is_sneaking: bool = false
var camera_yaw: float = 0.0
var donut_cooldown: float = 0.0
var filibuster_cooldown: float = 0.0

var _visual: Node3D
var _collision: CollisionShape3D
var _carry_anchor: Node3D
var _cavern_lantern: OmniLight3D
var _cave_lantern_prop: Node3D
var _footstep_dust: GPUParticles3D

# Articulated procedural rig joints
var _hips: Node3D
var _spine: Node3D
var _head: Node3D
var _hat_pivot: Node3D
var _pom_pivot: Node3D
var _left_shoulder: Node3D
var _left_elbow: Node3D
var _right_shoulder: Node3D
var _right_elbow: Node3D
var _left_hip: Node3D
var _left_knee: Node3D
var _left_foot: Node3D
var _right_hip: Node3D
var _right_knee: Node3D
var _right_foot: Node3D

var _walk_cycle: float = 0.0
var _idle_time: float = 0.0
var _interact_anim_timer: float = 0.0
var _story_anim_timer: float = 0.0
var _prev_visual_yaw: float = 0.0
var _lantern_enabled: bool = false
var _gravity: float = ProjectSettings.get_setting("physics/3d/default_gravity")

const DAD_STORIES: Array[String] = [
	"Did I ever tell you about the dual-port 1600cc engine I rebuilt in a '67 VW Bug back in '79?",
	"Now look at the dovetail joinery on this walnut—they haven't made drawer slides like this since Eisenhower!",
	"Fun fact: if you take Maplewood Alley instead of Oak Street, you beat every red light in San Patina.",
	"Always check the valve clearance on an air-cooled VW bus when the block is stone cold. Trust me!",
]
var _story_idx: int = 0


func _ready() -> void:
	add_to_group("pappy")
	_collision = CollisionShape3D.new()
	var capsule := CapsuleShape3D.new()
	capsule.radius = 0.42
	capsule.height = 1.78
	_collision.shape = capsule
	_collision.position = Vector3(0.0, 0.90, 0.0)
	add_child(_collision)

	_visual = MeshFactory.build_pappy_model(false)
	add_child(_visual)
	_bind_rig_joints()
	_setup_footstep_particles()

	# Warm brass cave lantern light (auto-enabled inside Whispering Hollow Cavern)
	_cavern_lantern = OmniLight3D.new()
	_cavern_lantern.light_color = Color(1.0, 0.78, 0.40)
	_cavern_lantern.light_energy = 2.8
	_cavern_lantern.omni_range = 17.5
	_cavern_lantern.shadow_enabled = true
	_cavern_lantern.position = Vector3(0.38, 1.35, -0.55)
	_cavern_lantern.visible = false
	add_child(_cavern_lantern)

	GameManager.heist_loot_changed.connect(_on_loot_changed)


func _bind_rig_joints() -> void:
	_carry_anchor = _visual.find_child("CarryAnchor", true, false) as Node3D
	_cave_lantern_prop = _visual.find_child("CaveLanternProp", true, false) as Node3D
	_hips = _visual.find_child("Hips", true, false) as Node3D
	_spine = _visual.find_child("Spine", true, false) as Node3D
	_head = _visual.find_child("Head", true, false) as Node3D
	_hat_pivot = _visual.find_child("HatPivot", true, false) as Node3D
	_pom_pivot = _visual.find_child("PomPomPivot", true, false) as Node3D
	_left_shoulder = _visual.find_child("LeftShoulder", true, false) as Node3D
	_left_elbow = _visual.find_child("LeftElbow", true, false) as Node3D
	_right_shoulder = _visual.find_child("RightShoulder", true, false) as Node3D
	_right_elbow = _visual.find_child("RightElbow", true, false) as Node3D
	_left_hip = _visual.find_child("LeftHip", true, false) as Node3D
	_left_knee = _visual.find_child("LeftKnee", true, false) as Node3D
	_left_foot = _visual.find_child("LeftFoot", true, false) as Node3D
	_right_hip = _visual.find_child("RightHip", true, false) as Node3D
	_right_knee = _visual.find_child("RightKnee", true, false) as Node3D
	_right_foot = _visual.find_child("RightFoot", true, false) as Node3D


func _setup_footstep_particles() -> void:
	_footstep_dust = GPUParticles3D.new()
	_footstep_dust.name = "FootstepDust"
	_footstep_dust.amount = 14
	_footstep_dust.lifetime = 0.48
	_footstep_dust.emitting = false
	_footstep_dust.position = Vector3(0.0, 0.08, 0.0)

	var proc := ParticleProcessMaterial.new()
	proc.emission_shape = ParticleProcessMaterial.EMISSION_SHAPE_SPHERE
	proc.emission_sphere_radius = 0.20
	proc.direction = Vector3(0.0, 1.0, 0.0)
	proc.spread = 55.0
	proc.initial_velocity_min = 0.35
	proc.initial_velocity_max = 0.85
	proc.gravity = Vector3(0.0, -0.6, 0.0)
	proc.scale_min = 0.6
	proc.scale_max = 1.25
	proc.color = Color(0.84, 0.78, 0.66, 0.55)
	_footstep_dust.process_material = proc

	var puff_mesh := SphereMesh.new()
	puff_mesh.radius = 0.075
	puff_mesh.height = 0.15
	puff_mesh.radial_segments = 8
	puff_mesh.rings = 5
	var puff_mat := StandardMaterial3D.new()
	puff_mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	puff_mat.albedo_color = Color(0.86, 0.80, 0.68, 0.45)
	puff_mat.roughness = 0.95
	puff_mesh.material = puff_mat
	_footstep_dust.draw_pass_1 = puff_mesh
	add_child(_footstep_dust)


func set_cavern_lantern(enabled: bool) -> void:
	_lantern_enabled = enabled
	if _cavern_lantern != null:
		_cavern_lantern.visible = enabled
	if _cave_lantern_prop != null:
		_cave_lantern_prop.visible = enabled


func trigger_interact_gesture() -> void:
	_interact_anim_timer = 0.44


func _physics_process(delta: float) -> void:
	donut_cooldown = maxf(donut_cooldown - delta, 0.0)
	filibuster_cooldown = maxf(filibuster_cooldown - delta, 0.0)
	_interact_anim_timer = maxf(_interact_anim_timer - delta, 0.0)
	_story_anim_timer = maxf(_story_anim_timer - delta, 0.0)

	if not is_active_player:
		if _footstep_dust != null:
			_footstep_dust.emitting = false
		return

	if not is_on_floor():
		velocity.y -= _gravity * delta

	if Input.is_action_just_pressed("sneak"):
		is_sneaking = not is_sneaking

	var input_vec := Input.get_vector("move_left", "move_right", "move_forward", "move_backward")
	var cam_basis := Basis(Vector3.UP, camera_yaw)
	var move_dir := (cam_basis * Vector3(input_vec.x, 0.0, input_vec.y)).normalized()

	var is_sprinting := Input.is_action_pressed("sprint") and not is_sneaking
	var target_speed := sneak_speed if is_sneaking else (power_walk_speed if is_sprinting else walk_speed)
	if not GameManager.unbanked_loot.is_empty():
		var strap_lvl := float(GameManager.pappy_stats.get("lift_and_strap", 1))
		target_speed *= clampf(0.84 + strap_lvl * 0.04, 0.84, 1.0)

	if move_dir.length() > 0.05:
		velocity.x = lerpf(velocity.x, move_dir.x * target_speed, clampf(delta * 10.5, 0.0, 1.0))
		velocity.z = lerpf(velocity.z, move_dir.z * target_speed, clampf(delta * 10.5, 0.0, 1.0))
		var target_yaw := atan2(-move_dir.x, -move_dir.z)
		_visual.rotation.y = lerp_angle(_visual.rotation.y, target_yaw, clampf(delta * 11.5, 0.0, 1.0))
	else:
		velocity.x = move_toward(velocity.x, 0.0, target_speed * delta * 8.5)
		velocity.z = move_toward(velocity.z, 0.0, target_speed * delta * 8.5)

	move_and_slide()
	_animate_pappy_rig(delta, is_sprinting)

	if Input.is_action_just_pressed("interact"):
		_perform_best_interaction()
	if Input.is_action_just_pressed("deploy_donuts"):
		deploy_donut_box_distraction()
	if Input.is_action_just_pressed("dad_filibuster"):
		launch_dad_story_filibuster()
	if Input.is_action_just_pressed("drink_chill_tea"):
		HomesteadManager.drink_chill_tea()


func _animate_pappy_rig(delta: float, is_sprinting: bool) -> void:
	_idle_time += delta
	var horiz_speed := Vector2(velocity.x, velocity.z).length()
	var move_blend := clampf(horiz_speed / walk_speed, 0.0, 1.55)
	var is_moving := horiz_speed > 0.22
	var carrying_loot := not GameManager.unbanked_loot.is_empty()
	var blend_rate := clampf(delta * 12.0, 0.0, 1.0)

	# Footstep dust when power-walking / sprinting on the ground
	if _footstep_dust != null:
		_footstep_dust.emitting = is_on_floor() and horiz_speed > walk_speed * 0.92 and not is_sneaking

	# Warm lantern flicker in Whispering Hollow Cavern
	if _cavern_lantern != null and _lantern_enabled:
		_cavern_lantern.light_energy = 2.65 + sin(_idle_time * 11.3) * 0.16 + sin(_idle_time * 19.7) * 0.09
		var forward := -_visual.global_transform.basis.z
		var right := _visual.global_transform.basis.x
		_cavern_lantern.position = right * 0.42 + forward * 0.58 + Vector3(0.0, 1.32, 0.0)

	# Stride phase advancement
	if is_moving:
		var cadence := 6.4 if is_sneaking else (10.4 if is_sprinting else 7.8)
		_walk_cycle += delta * cadence * clampf(move_blend, 0.55, 1.35)
	var s := sin(_walk_cycle)
	var c := cos(_walk_cycle)
	var stride_w := clampf(move_blend, 0.0, 1.25)

	# Turning angular velocity for realistic Santa hat / pom-pom inertia!
	var yaw_delta := wrapf(_visual.rotation.y - _prev_visual_yaw, -PI, PI) / maxf(delta, 0.001)
	_prev_visual_yaw = _visual.rotation.y

	# 1. HIPS: grounded bounce, pelvis sway, and genuine knee-bent sneak crouch (no Roblox squash!)
	var base_hip_y := 0.70 if is_sneaking else 0.86
	var stride_bob := absf(s) * (0.042 if is_sneaking else 0.068) * stride_w
	var breath_bob := sin(_idle_time * 2.1) * 0.010
	if _hips != null:
		_hips.position.y = lerpf(_hips.position.y, base_hip_y + stride_bob + breath_bob, blend_rate)
		_hips.rotation.y = lerpf(_hips.rotation.y, s * 0.11 * stride_w, blend_rate)
		_hips.rotation.z = lerpf(_hips.rotation.z, s * 0.048 * stride_w, blend_rate)

	# 2. SPINE / TORSO: warm relaxed elder posture, counter-twist, breathing, and gesture lean
	var interact_p := sin(clampf(_interact_anim_timer / 0.44, 0.0, 1.0) * PI)
	var story_p := 1.0 if _story_anim_timer > 0.0 else 0.0
	if _spine != null:
		var spine_lean := 0.28 if is_sneaking else (0.14 if is_sprinting else 0.055)
		spine_lean += interact_p * 0.24
		_spine.rotation.x = lerpf(_spine.rotation.x, spine_lean, blend_rate)
		_spine.rotation.y = lerpf(_spine.rotation.y, -s * 0.14 * stride_w + sin(_idle_time * 5.2) * 0.10 * story_p, blend_rate)
		_spine.rotation.z = lerpf(_spine.rotation.z, -s * 0.04 * stride_w, blend_rate)
		var breath_scale := 1.0 + sin(_idle_time * 2.1) * 0.014
		_spine.scale = Vector3(1.0 + (breath_scale - 1.0) * 0.4, breath_scale, 1.0 + (breath_scale - 1.0) * 0.6)

	# 3. LEGS: natural alternating stride + knee flexion + sneaker push-off
	var hip_amp := (0.42 if is_sneaking else (0.68 if is_sprinting else 0.50)) * stride_w
	var crouch_hip := 0.36 if is_sneaking else 0.0
	var crouch_knee := 0.72 if is_sneaking else 0.04
	var knee_swing := (0.55 if is_sneaking else (0.85 if is_sprinting else 0.62)) * stride_w

	var l_hip_target := s * hip_amp + crouch_hip
	var r_hip_target := -s * hip_amp + crouch_hip
	var l_knee_target := -(maxf(0.0, c) * knee_swing + crouch_knee)
	var r_knee_target := -(maxf(0.0, -c) * knee_swing + crouch_knee)
	var l_foot_target := -l_knee_target * 0.42 - l_hip_target * 0.35
	var r_foot_target := -r_knee_target * 0.42 - r_hip_target * 0.35

	if _left_hip != null:
		_left_hip.rotation.x = lerpf(_left_hip.rotation.x, l_hip_target, blend_rate)
	if _right_hip != null:
		_right_hip.rotation.x = lerpf(_right_hip.rotation.x, r_hip_target, blend_rate)
	if _left_knee != null:
		_left_knee.rotation.x = lerpf(_left_knee.rotation.x, l_knee_target, blend_rate)
	if _right_knee != null:
		_right_knee.rotation.x = lerpf(_right_knee.rotation.x, r_knee_target, blend_rate)
	if _left_foot != null:
		_left_foot.rotation.x = lerpf(_left_foot.rotation.x, l_foot_target, blend_rate)
	if _right_foot != null:
		_right_foot.rotation.x = lerpf(_right_foot.rotation.x, r_foot_target, blend_rate)

	# 4. ARMS: counter-swinging walk, antique cradling, lantern holding, reach gesture, dad storytelling!
	var arm_amp := (0.34 if is_sneaking else (0.72 if is_sprinting else 0.48)) * stride_w
	var l_sh_x := -s * arm_amp
	var r_sh_x := s * arm_amp
	var l_sh_z := 0.24 if is_sneaking else 0.06
	var r_sh_z := -0.24 if is_sneaking else -0.06
	var l_el_x := 0.26 + maxf(0.0, -s) * 0.38 * stride_w
	var r_el_x := 0.26 + maxf(0.0, s) * 0.38 * stride_w

	if carrying_loot:
		l_sh_x = 0.78 + sin(_walk_cycle * 2.0) * 0.04 * stride_w
		r_sh_x = 0.78 + sin(_walk_cycle * 2.0) * 0.04 * stride_w
		l_sh_z = -0.18
		r_sh_z = 0.18
		l_el_x = 0.85
		r_el_x = 0.85
	elif _lantern_enabled:
		# Right hand holds the glowing brass miner's lantern aloft in the cave!
		r_sh_x = 0.66 + sin(_walk_cycle) * 0.08 * stride_w
		r_sh_z = -0.10
		r_el_x = 0.56
	elif story_p > 0.0:
		# Enthusiastic Dad-Story hand waving!
		l_sh_x = 0.65 + sin(_idle_time * 7.5) * 0.32
		r_sh_x = 0.72 + cos(_idle_time * 6.8) * 0.36
		l_sh_z = 0.26 + sin(_idle_time * 4.5) * 0.14
		r_sh_z = -0.26 - cos(_idle_time * 4.5) * 0.14
		l_el_x = 0.88 + sin(_idle_time * 8.0) * 0.25
		r_el_x = 0.92 + cos(_idle_time * 7.2) * 0.25

	if interact_p > 0.01:
		r_sh_x = lerpf(r_sh_x, 1.12, interact_p)
		r_el_x = lerpf(r_el_x, 0.34, interact_p)

	if _left_shoulder != null:
		_left_shoulder.rotation.x = lerpf(_left_shoulder.rotation.x, l_sh_x, blend_rate)
		_left_shoulder.rotation.z = lerpf(_left_shoulder.rotation.z, l_sh_z, blend_rate)
	if _right_shoulder != null:
		_right_shoulder.rotation.x = lerpf(_right_shoulder.rotation.x, r_sh_x, blend_rate)
		_right_shoulder.rotation.z = lerpf(_right_shoulder.rotation.z, r_sh_z, blend_rate)
	if _left_elbow != null:
		_left_elbow.rotation.x = lerpf(_left_elbow.rotation.x, l_el_x, blend_rate)
	if _right_elbow != null:
		_right_elbow.rotation.x = lerpf(_right_elbow.rotation.x, r_el_x, blend_rate)

	# 5. HEAD LOOK-AT toward nearest interactable + natural idle curiosity
	var head_yaw := sin(_idle_time * 0.75) * 0.06
	var head_pitch := (-0.18 if is_sneaking else -0.02) - interact_p * 0.14 + sin(_idle_time * 5.0) * 0.08 * story_p
	var look_target := _find_look_at_target()
	if look_target != null:
		var to_t := look_target.global_position - (global_position + Vector3(0.0, 1.55, 0.0))
		var local_dir := _visual.global_transform.basis.inverse() * to_t
		if local_dir.length() > 0.35:
			var desired_y := atan2(-local_dir.x, -local_dir.z)
			if absf(desired_y) < 1.35:
				head_yaw = clampf(desired_y, -0.72, 0.72)
				head_pitch = clampf(atan2(local_dir.y, maxf(Vector2(local_dir.x, local_dir.z).length(), 0.2)), -0.35, 0.25)

	if _head != null:
		_head.rotation.y = lerpf(_head.rotation.y, head_yaw, clampf(delta * 7.5, 0.0, 1.0))
		_head.rotation.x = lerpf(_head.rotation.x, head_pitch, clampf(delta * 7.5, 0.0, 1.0))

	# 6. SANTA HAT & POM-POM SECONDARY MOTION
	if _hat_pivot != null:
		var hat_nod := -absf(s) * 0.09 * stride_w + sin(_idle_time * 2.1) * 0.015
		var hat_sway := clampf(yaw_delta * 0.045, -0.24, 0.24) + s * 0.04 * stride_w
		_hat_pivot.rotation.x = lerpf(_hat_pivot.rotation.x, hat_nod, clampf(delta * 9.0, 0.0, 1.0))
		_hat_pivot.rotation.z = lerpf(_hat_pivot.rotation.z, hat_sway, clampf(delta * 9.0, 0.0, 1.0))
	if _pom_pivot != null:
		var pom_bounce := -sin(_walk_cycle * 2.0 - 0.5) * 0.045 * stride_w
		_pom_pivot.position.y = lerpf(_pom_pivot.position.y, 0.30 + pom_bounce, clampf(delta * 10.0, 0.0, 1.0))


func _find_look_at_target() -> Node3D:
	for gname in ["antiques", "hieroglyphs", "sanctuary_elders", "crop_plots", "chore_stations", "vehicles"]:
		var n := _find_nearest_in_group(gname, 5.5)
		if n != null:
			if n is AntiquePickup and n.collected:
				continue
			return n
	return null


func set_on_foot_active(active: bool, spawn_pos: Vector3 = Vector3.ZERO) -> void:
	is_active_player = active
	visible = active
	_collision.disabled = not active
	if active and spawn_pos != Vector3.ZERO:
		global_position = spawn_pos
		velocity = Vector3.ZERO


func get_nearby_prompt() -> String:
	if not is_active_player:
		return ""

	var shop_zone := _find_nearest_in_group("shop_dropoff", 6.0)
	if shop_zone != null and not GameManager.unbanked_loot.is_empty():
		return "[E] Bank %d Antique(s) at Pappy's Shop!" % GameManager.unbanked_loot.size()

	var glyph := _find_nearest_hieroglyph(4.4)
	if glyph != null:
		return glyph.get_display_prompt()

	var elder := _find_nearest_elder(4.5)
	if elder != null:
		return elder.get_display_prompt()

	var portal := _find_nearest_portal(4.8)
	if portal != null:
		return portal.get_display_prompt()

	var antique := _find_nearest_antique(3.8)
	if antique != null:
		return antique.get_display_prompt()

	var crop := _find_nearest_crop_plot(3.6)
	if crop != null:
		return crop.get_display_prompt()

	var chore := _find_nearest_chore_station(3.6)
	if chore != null:
		return chore.get_display_prompt()

	var trailer := _find_nearest_trailer(4.8)
	if trailer != null:
		return trailer.get_display_prompt()

	var vehicle := _find_nearest_vehicle(4.4)
	if vehicle != null:
		return "[E] Drive %s" % vehicle.get_vehicle_display_name()

	if HeatManager.current_stars > 0:
		var guard := _find_nearest_in_group("hoa_patrol", 6.5)
		if guard != null:
			return "[E] Try Dad Charm Talkdown (%d★ Heat)" % HeatManager.current_stars

	if shop_zone != null:
		return "[M] Open Pappy's Antiques, Homestead & Museum Menu"

	return ""


func _perform_best_interaction() -> void:
	var shop_zone := _find_nearest_in_group("shop_dropoff", 6.0)
	if shop_zone != null and not GameManager.unbanked_loot.is_empty():
		trigger_interact_gesture()
		var loot := GameManager.clear_unbanked_loot()
		var count := EconomyManager.bank_heist_haul(loot)
		shop_dropoff_triggered.emit(count)
		GameManager.show_toast("HEIST HAUL BANKED!", "Secured %d antique(s) in Pappy's Antiques! Press [M] to Restore, Sell, or Curate in Museum." % count)
		return

	var glyph := _find_nearest_hieroglyph(4.4)
	if glyph != null:
		trigger_interact_gesture()
		glyph.interact()
		return

	var elder := _find_nearest_elder(4.5)
	if elder != null:
		trigger_interact_gesture()
		elder.interact()
		return

	var portal := _find_nearest_portal(4.8)
	if portal != null:
		trigger_interact_gesture()
		portal.interact()
		return

	var antique := _find_nearest_antique(3.8)
	if antique != null:
		trigger_interact_gesture()
		antique.collect()
		return

	var crop := _find_nearest_crop_plot(3.6)
	if crop != null:
		trigger_interact_gesture()
		crop.interact()
		return

	var chore := _find_nearest_chore_station(3.6)
	if chore != null:
		trigger_interact_gesture()
		chore.interact()
		return

	var trailer := _find_nearest_trailer(4.8)
	if trailer != null:
		trigger_interact_gesture()
		trailer.interact()
		return

	var vehicle := _find_nearest_vehicle(4.4)
	if vehicle != null:
		set_on_foot_active(false)
		vehicle.enter_driver_seat(self)
		entered_vehicle.emit(vehicle)
		return

	if HeatManager.current_stars > 0:
		var guard := _find_nearest_in_group("hoa_patrol", 6.5)
		if guard != null:
			_story_anim_timer = 1.6
			HeatManager.attempt_dad_charm_talkdown(int(GameManager.pappy_stats.get("dad_charm", 1)))


func deploy_donut_box_distraction() -> void:
	if donut_cooldown > 0.0:
		GameManager.show_toast("Donut Box Recharging", "Fresh batch ready in %.0f seconds!" % ceilf(donut_cooldown))
		return
	donut_cooldown = 7.0
	trigger_interact_gesture()
	var donut := DonutBoxDistraction.new()
	var forward := -_visual.global_transform.basis.z
	get_parent().add_child(donut)
	donut.global_position = global_position + forward * 1.6 + Vector3(0.0, 0.05, 0.0)
	HeatManager.broadcast_shoutout("Pappy", "Dropped a fresh box of glazed donuts—that'll keep the HOA busy!")


func launch_dad_story_filibuster() -> void:
	if filibuster_cooldown > 0.0:
		GameManager.show_toast("Catching Your Breath", "Next Dad-Story Filibuster ready in %.0f seconds!" % ceilf(filibuster_cooldown))
		return
	filibuster_cooldown = 10.0
	_story_anim_timer = 2.4
	var story := DAD_STORIES[_story_idx % DAD_STORIES.size()]
	_story_idx += 1
	HeatManager.broadcast_shoutout("Pappy (Dad Story)", story)
	SoundFX.play_pickup_chime()
	var frozen_any := false
	for node in get_tree().get_nodes_in_group("hoa_patrol"):
		if node is Node3D and node.global_position.distance_to(global_position) <= 18.0:
			if node.has_method("apply_dad_story_freeze"):
				node.apply_dad_story_freeze(8.0)
				frozen_any = true
	if frozen_any:
		GameManager.show_toast("DAD-STORY FILIBUSTER!", "Nearby HOA security is politely stuck listening for 8 seconds!")


func _on_loot_changed(items: Array[Dictionary]) -> void:
	if _carry_anchor == null:
		return
	for child in _carry_anchor.get_children():
		child.queue_free()
	if not items.is_empty():
		var top_id: String = items[items.size() - 1].get("antique_id", "")
		var prop := MeshFactory.build_antique_mesh(top_id)
		prop.scale = Vector3(0.50, 0.50, 0.50)
		_carry_anchor.add_child(prop)


func _find_nearest_hieroglyph(max_dist: float) -> HieroglyphPanel:
	var best: HieroglyphPanel = null
	var best_d := max_dist
	for node in get_tree().get_nodes_in_group("hieroglyphs"):
		if node is HieroglyphPanel:
			var d := global_position.distance_to(node.global_position)
			if d < best_d:
				best_d = d
				best = node
	return best


func _find_nearest_portal(max_dist: float) -> CavePortal:
	var best: CavePortal = null
	var best_d := max_dist
	for node in get_tree().get_nodes_in_group("cave_portals"):
		if node is CavePortal:
			var d := global_position.distance_to(node.global_position)
			if d < best_d:
				best_d = d
				best = node
	return best


func _find_nearest_elder(max_dist: float) -> SanctuaryElder:
	var best: SanctuaryElder = null
	var best_d := max_dist
	for node in get_tree().get_nodes_in_group("sanctuary_elders"):
		if node is SanctuaryElder:
			var d := global_position.distance_to(node.global_position)
			if d < best_d:
				best_d = d
				best = node
	return best


func _find_nearest_antique(max_dist: float) -> AntiquePickup:
	var best: AntiquePickup = null
	var best_d := max_dist
	for node in get_tree().get_nodes_in_group("antiques"):
		if node is AntiquePickup and not node.collected:
			var d := global_position.distance_to(node.global_position)
			if d < best_d:
				best_d = d
				best = node
	return best


func _find_nearest_crop_plot(max_dist: float) -> CropPlot:
	var best: CropPlot = null
	var best_d := max_dist
	for node in get_tree().get_nodes_in_group("crop_plots"):
		if node is CropPlot:
			var d := global_position.distance_to(node.global_position)
			if d < best_d:
				best_d = d
				best = node
	return best


func _find_nearest_chore_station(max_dist: float) -> ChoreStation:
	var best: ChoreStation = null
	var best_d := max_dist
	for node in get_tree().get_nodes_in_group("chore_stations"):
		if node is ChoreStation:
			var d := global_position.distance_to(node.global_position)
			if d < best_d:
				best_d = d
				best = node
	return best


func _find_nearest_trailer(max_dist: float) -> JunkTrailer:
	var best: JunkTrailer = null
	var best_d := max_dist
	for node in get_tree().get_nodes_in_group("junk_trailers"):
		if node is JunkTrailer:
			var d := global_position.distance_to(node.global_position)
			if d < best_d:
				best_d = d
				best = node
	return best


func _find_nearest_vehicle(max_dist: float) -> VintageVWController:
	var best: VintageVWController = null
	var best_d := max_dist
	for node in get_tree().get_nodes_in_group("vehicles"):
		if node is VintageVWController:
			var d := global_position.distance_to(node.global_position)
			if d < best_d:
				best_d = d
				best = node
	return best


func _find_nearest_in_group(group_name: String, max_dist: float) -> Node3D:
	var best: Node3D = null
	var best_d := max_dist
	for node in get_tree().get_nodes_in_group(group_name):
		if node is Node3D:
			var d := global_position.distance_to(node.global_position)
			if d < best_d:
				best_d = d
				best = node
	return best
