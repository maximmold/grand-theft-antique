extends CharacterBody3D
class_name PappyController
## Playable protagonist controller for Pappy: third-person walking, sneaking,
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
var _bob_time: float = 0.0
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
	capsule.height = 1.75
	_collision.shape = capsule
	_collision.position = Vector3(0.0, 0.90, 0.0)
	add_child(_collision)

	_visual = MeshFactory.build_pappy_model()
	add_child(_visual)
	_carry_anchor = _visual.get_node_or_null("CarryAnchor") as Node3D

	# Warm brass cave lantern light (auto-enabled inside Whispering Hollow Cavern)
	_cavern_lantern = OmniLight3D.new()
	_cavern_lantern.light_color = Color(1.0, 0.80, 0.42)
	_cavern_lantern.light_energy = 2.6
	_cavern_lantern.omni_range = 16.0
	_cavern_lantern.position = Vector3(0.0, 1.5, -0.35)
	_cavern_lantern.visible = false
	add_child(_cavern_lantern)

	GameManager.heist_loot_changed.connect(_on_loot_changed)


func set_cavern_lantern(enabled: bool) -> void:
	if _cavern_lantern != null:
		_cavern_lantern.visible = enabled


func _physics_process(delta: float) -> void:
	donut_cooldown = maxf(donut_cooldown - delta, 0.0)
	filibuster_cooldown = maxf(filibuster_cooldown - delta, 0.0)

	if not is_active_player:
		return

	if not is_on_floor():
		velocity.y -= _gravity * delta

	if Input.is_action_just_pressed("sneak"):
		is_sneaking = not is_sneaking

	var input_vec := Input.get_vector("move_left", "move_right", "move_forward", "move_backward")
	var cam_basis := Basis(Vector3.UP, camera_yaw)
	var move_dir := (cam_basis * Vector3(input_vec.x, 0.0, input_vec.y)).normalized()

	var target_speed := sneak_speed if is_sneaking else (power_walk_speed if Input.is_action_pressed("sprint") else walk_speed)
	if not GameManager.unbanked_loot.is_empty():
		var strap_lvl := float(GameManager.pappy_stats.get("lift_and_strap", 1))
		target_speed *= clampf(0.84 + strap_lvl * 0.04, 0.84, 1.0)

	if move_dir.length() > 0.05:
		velocity.x = lerpf(velocity.x, move_dir.x * target_speed, clampf(delta * 10.0, 0.0, 1.0))
		velocity.z = lerpf(velocity.z, move_dir.z * target_speed, clampf(delta * 10.0, 0.0, 1.0))
		var target_yaw := atan2(-move_dir.x, -move_dir.z)
		_visual.rotation.y = lerp_angle(_visual.rotation.y, target_yaw, clampf(delta * 11.0, 0.0, 1.0))
		_bob_time += delta * (11.0 if target_speed > walk_speed else 7.5)
		_visual.position.y = absf(sin(_bob_time)) * 0.09
	else:
		velocity.x = move_toward(velocity.x, 0.0, target_speed * delta * 8.0)
		velocity.z = move_toward(velocity.z, 0.0, target_speed * delta * 8.0)
		_visual.position.y = lerpf(_visual.position.y, 0.0, clampf(delta * 10.0, 0.0, 1.0))

	_visual.scale.y = lerpf(_visual.scale.y, 0.78 if is_sneaking else 1.0, clampf(delta * 10.0, 0.0, 1.0))
	move_and_slide()

	if Input.is_action_just_pressed("interact"):
		_perform_best_interaction()
	if Input.is_action_just_pressed("deploy_donuts"):
		deploy_donut_box_distraction()
	if Input.is_action_just_pressed("dad_filibuster"):
		launch_dad_story_filibuster()
	if Input.is_action_just_pressed("drink_chill_tea"):
		HomesteadManager.drink_chill_tea()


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
		var loot := GameManager.clear_unbanked_loot()
		var count := EconomyManager.bank_heist_haul(loot)
		shop_dropoff_triggered.emit(count)
		GameManager.show_toast("HEIST HAUL BANKED!", "Secured %d antique(s) in Pappy's Antiques! Press [M] to Restore, Sell, or Curate in Museum." % count)
		return

	var glyph := _find_nearest_hieroglyph(4.4)
	if glyph != null:
		glyph.interact()
		return

	var elder := _find_nearest_elder(4.5)
	if elder != null:
		elder.interact()
		return

	var portal := _find_nearest_portal(4.8)
	if portal != null:
		portal.interact()
		return

	var antique := _find_nearest_antique(3.8)
	if antique != null:
		antique.collect()
		return

	var crop := _find_nearest_crop_plot(3.6)
	if crop != null:
		crop.interact()
		return

	var chore := _find_nearest_chore_station(3.6)
	if chore != null:
		chore.interact()
		return

	var trailer := _find_nearest_trailer(4.8)
	if trailer != null:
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
			HeatManager.attempt_dad_charm_talkdown(int(GameManager.pappy_stats.get("dad_charm", 1)))


func deploy_donut_box_distraction() -> void:
	if donut_cooldown > 0.0:
		GameManager.show_toast("Donut Box Recharging", "Fresh batch ready in %.0f seconds!" % ceilf(donut_cooldown))
		return
	donut_cooldown = 7.0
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
		prop.scale = Vector3(0.55, 0.55, 0.55)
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
