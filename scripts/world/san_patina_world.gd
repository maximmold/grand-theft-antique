extends Node3D
class_name SanPatinaWorld
## Playable Milestone 1 Vertical Slice ("The Starburst Heist") for Grand Theft Antique.
## Features stylized golden-hour lighting (ACES tonemap, SSAO, bloom, atmospheric fog),
## instanced meadow/lawn foliage, textured architecture & street furniture,
## Pappy's Homestead, Whispering Hollow Cavern + Hidden Sanctuary, 7 vintage VWs,
## and animated HOA Security Golf Carts.

var pappy: PappyController
var active_vehicle: VintageVWController = null
var camera_rig: Node3D
var camera: Camera3D
var hud: GameHUD

var _cam_yaw: float = 0.0
var _cam_pitch: float = -0.34
var _dragging_cam: bool = false
var _high_quality_gfx: bool = true
var _lawn_violation_cooldown: float = 0.0
var _respray_cooldown: float = 0.0
var _shop_dropoff_pos: Vector3 = Vector3(-34.0, 0.0, 26.0)
var _pappy_spawn_pos: Vector3 = Vector3(-135.0, 0.2, -10.5) # Primary residence: Pappy's 1910 Farmhouse front yard!

var _estate_antiques: Array[AntiquePickup] = []
var _vehicles: Array[VintageVWController] = []
var _world_env: WorldEnvironment
var _sun_light: DirectionalLight3D
var _cavern_world: WhisperingCavernWorld


func _ready() -> void:
	_setup_lighting_and_sky()
	_build_ground_and_roads()
	_build_pappys_homestead()
	_build_whispering_cavern_level()
	_build_pappys_shop()
	_build_estate_sale_mansion()
	_build_pay_n_patina_garage()
	_build_bayside_vw_swap_meet()
	_build_palm_trees_streetlamps_and_boundaries()
	_scatter_town_foliage_multimesh()
	_spawn_vintage_vw_fleet()
	_spawn_pappy()
	_spawn_hoa_patrols()
	_setup_camera()
	_setup_hud()

	HeatManager.pappy_cited.connect(_on_pappy_cited)


func _setup_lighting_and_sky() -> void:
	var env := Environment.new()
	var sky := Sky.new()
	var sky_mat := ProceduralSkyMaterial.new()
	sky_mat.sky_top_color = Color(0.22, 0.46, 0.80)
	sky_mat.sky_horizon_color = Color(0.99, 0.72, 0.46)
	sky_mat.sky_curve = 0.14
	sky_mat.ground_bottom_color = Color(0.20, 0.19, 0.17)
	sky_mat.ground_horizon_color = Color(0.88, 0.68, 0.48)
	sky_mat.sun_angle_max = 18.0
	sky_mat.sun_curve = 0.08
	sky.sky_material = sky_mat

	env.background_mode = Environment.BG_SKY
	env.sky = sky
	env.ambient_light_source = Environment.AMBIENT_SOURCE_SKY
	env.ambient_light_energy = 0.72
	env.ambient_light_sky_contribution = 0.85

	# Filmic GTA postcard color grading, soft bloom, SSAO, & warm golden horizon fog
	env.tonemap_mode = Environment.TONE_MAPPER_ACES
	env.tonemap_exposure = 1.04
	env.tonemap_white = 6.0
	env.ssao_enabled = true
	env.ssao_radius = 1.35
	env.ssao_intensity = 1.25
	env.glow_enabled = true
	env.glow_intensity = 0.52
	env.glow_bloom = 0.18
	env.glow_hdr_threshold = 1.05
	env.fog_enabled = true
	env.fog_light_color = Color(0.96, 0.82, 0.66)
	env.fog_density = 0.0022
	env.fog_sky_affect = 0.35
	env.adjustment_enabled = true
	env.adjustment_saturation = 1.12
	env.adjustment_contrast = 1.05

	_world_env = WorldEnvironment.new()
	_world_env.environment = env
	add_child(_world_env)

	_sun_light = DirectionalLight3D.new()
	_sun_light.light_color = Color(1.0, 0.90, 0.74)
	_sun_light.light_energy = 1.55
	_sun_light.shadow_enabled = true
	_sun_light.shadow_bias = 0.04
	_sun_light.shadow_blur = 1.4
	_sun_light.directional_shadow_mode = DirectionalLight3D.SHADOW_PARALLEL_4_SPLITS
	_sun_light.directional_shadow_max_distance = 155.0
	_sun_light.rotation_degrees = Vector3(-34.0, 40.0, 0.0)
	add_child(_sun_light)


func toggle_graphics_quality() -> void:
	_high_quality_gfx = not _high_quality_gfx
	if _world_env != null and _world_env.environment != null:
		_world_env.environment.ssao_enabled = _high_quality_gfx
		_world_env.environment.glow_enabled = _high_quality_gfx
	if _sun_light != null:
		_sun_light.directional_shadow_mode = DirectionalLight3D.SHADOW_PARALLEL_4_SPLITS if _high_quality_gfx else DirectionalLight3D.SHADOW_PARALLEL_2_SPLITS
	var mode_str := "HIGH (SSAO + Bloom + 4-Split Shadows)" if _high_quality_gfx else "BALANCED (Mac Battery Saver)"
	GameManager.show_toast("GRAPHICS QUALITY: %s" % mode_str, "Press [F3] anytime to toggle visual preset.")


func _build_whispering_cavern_level() -> void:
	_cavern_world = WhisperingCavernWorld.new()
	_cavern_world.name = "WhisperingCavernWorld"
	_cavern_world.portal_requested.connect(_on_portal_activated)
	_cavern_world.cave_vw_spawned.connect(func(vw: VintageVWController) -> void:
		vw.driver_exited.connect(_on_pappy_exited_vehicle)
		_vehicles.append(vw)
	)
	add_child(_cavern_world)

	# Rocky hillside Cave Entrance tucked north behind Pappy's Homestead barn & woods!
	var entrance := CavePortal.new()
	entrance.name = "HomesteadCaveEntrance"
	entrance.portal_title = "WHISPERING HOLLOW CAVERN"
	entrance.prompt_verb = "Enter Secret Cave Level"
	entrance.destination_pos = _cavern_world.cavern_entry_spawn
	entrance.target_zone = "CAVERN"
	entrance.requires_all_clues = false
	entrance.position = Vector3(-125.0, 0.0, -61.0)
	entrance.portal_activated.connect(_on_portal_activated)
	add_child(entrance)

	# Sculpted Blue Ridge hillside boulders flanking the cave mouth
	var hill_rock := MaterialLibrary.make_surface("stone", Color(0.36, 0.34, 0.31), 0.94, 0.0, 0.45, 0.75)
	MeshFactory.add_boulder(self, 3.6, Vector3(1.5, 1.1, 1.2), Vector3(-130.5, 1.8, -62.0), hill_rock, 11)
	MeshFactory.add_boulder(self, 3.8, Vector3(1.4, 1.2, 1.2), Vector3(-119.5, 1.9, -62.0), hill_rock, 17)
	MeshFactory.add_boulder(self, 3.2, Vector3(2.2, 0.9, 1.1), Vector3(-125.0, 4.8, -63.0), hill_rock, 23)


func _build_ground_and_roads() -> void:
	# Extended terrain covering both San Patina town AND Hollow Road out to Pappy's Homestead!
	var ground := StaticBody3D.new()
	ground.name = "SanPatinaGround"
	var col := CollisionShape3D.new()
	var box := BoxShape3D.new()
	box.size = Vector3(260.0, 1.0, 150.0)
	col.shape = box
	col.position = Vector3(-55.0, -0.5, 0.0)
	ground.add_child(col)

	var grass_mat := MaterialLibrary.make_surface("grass", Color(0.31, 0.54, 0.25), 0.94, 0.0, 0.16, 0.35)
	MeshFactory.add_box(ground, Vector3(260.0, 1.0, 150.0), Vector3(-55.0, -0.5, 0.0), grass_mat)

	# Sun-baked Textured Asphalt Cross Avenue + Raised Sidewalk Curbs + Crosswalks
	var road_mat := MaterialLibrary.make_surface("asphalt", Color(0.24, 0.25, 0.27), 0.88, 0.0, 0.45, 0.45)
	var sidewalk_mat := MaterialLibrary.make_surface("stone", Color(0.76, 0.73, 0.67), 0.86, 0.0, 0.40, 0.30)
	var curb_mat := MaterialLibrary.make_surface("stone", Color(0.64, 0.61, 0.56), 0.88, 0.0, 0.50, 0.35)
	var stripe_mat := MaterialLibrary.make_toon(Color(0.95, 0.80, 0.20), 0.72, 0.0, false)
	var white_paint := MaterialLibrary.make_toon(Color(0.94, 0.93, 0.89), 0.75, 0.0, false)

	MeshFactory.add_box(ground, Vector3(18.2, 0.08, 136.0), Vector3(0.0, 0.02, 0.0), sidewalk_mat)
	MeshFactory.add_box(ground, Vector3(136.0, 0.08, 18.2), Vector3(0.0, 0.02, 0.0), sidewalk_mat)
	MeshFactory.add_box(ground, Vector3(13.6, 0.09, 136.0), Vector3(0.0, 0.03, 0.0), road_mat)
	MeshFactory.add_box(ground, Vector3(172.0, 0.09, 13.6), Vector3(-18.0, 0.03, 0.0), road_mat)

	# Raised street curbs along main San Patina intersection approaches
	for sx in [-7.0, 7.0]:
		MeshFactory.add_box(ground, Vector3(0.32, 0.14, 54.0), Vector3(sx, 0.07, -36.0), curb_mat)
		MeshFactory.add_box(ground, Vector3(0.32, 0.14, 54.0), Vector3(sx, 0.07, 36.0), curb_mat)
	for sz in [-7.0, 7.0]:
		MeshFactory.add_box(ground, Vector3(54.0, 0.14, 0.32), Vector3(-36.0, 0.07, sz), curb_mat)
		MeshFactory.add_box(ground, Vector3(54.0, 0.14, 0.32), Vector3(36.0, 0.07, sz), curb_mat)

	# Crosswalk zebra stripes around the central San Patina intersection
	for i in range(-4, 5):
		var off := float(i) * 1.3
		MeshFactory.add_box(ground, Vector3(0.65, 0.095, 2.2), Vector3(off, 0.038, -8.8), white_paint)
		MeshFactory.add_box(ground, Vector3(0.65, 0.095, 2.2), Vector3(off, 0.038, 8.8), white_paint)
		MeshFactory.add_box(ground, Vector3(2.2, 0.095, 0.65), Vector3(-8.8, 0.038, off), white_paint)
		MeshFactory.add_box(ground, Vector3(2.2, 0.095, 0.65), Vector3(8.8, 0.038, off), white_paint)

	# Dashed yellow centerlines
	for offset in range(-58, 62, 10):
		if abs(offset) > 10:
			MeshFactory.add_box(ground, Vector3(0.26, 0.095, 4.2), Vector3(0.0, 0.04, float(offset)), stripe_mat)
	for x_off in range(-96, 62, 10):
		if abs(x_off) > 10:
			MeshFactory.add_box(ground, Vector3(4.2, 0.095, 0.26), Vector3(float(x_off), 0.04, 0.0), stripe_mat)

	# Timber roadway signpost pointing East into San Patina & West to Pappy's Homestead
	var post_mat := MaterialLibrary.make_surface("wood", Color(0.42, 0.28, 0.16), 0.88)
	MeshFactory.add_cyl(ground, 0.10, 0.12, 3.2, Vector3(-68.0, 1.6, -8.8), post_mat, Vector3.ZERO, "", 10)
	_add_world_sign(ground, "← PAPPY'S HOMESTEAD  |  SAN PATINA TOWN →", Vector3(-68.0, 3.1, -8.8), 0.0, Color(1.0, 0.94, 0.72), 0.017)
	add_child(ground)


func _build_pappys_homestead() -> void:
	var homestead := PappysHomestead.new()
	homestead.name = "PappysHomestead"
	homestead.position = Vector3(-125.0, 0.0, 0.0)
	add_child(homestead)


func _build_pappys_shop() -> void:
	## South-West Quadrant: Pappy's Antiques & Curiosities + Loading/Dropoff Zone
	var shop_root := Node3D.new()
	shop_root.name = "PappysAntiquesShop"
	shop_root.position = Vector3(-38.0, 0.0, 34.0)
	add_child(shop_root)

	var brick_mat := MaterialLibrary.make_surface("stone", Color(0.62, 0.34, 0.24), 0.85, 0.0, 0.55, 0.60)
	var trim_mat := MaterialLibrary.make_surface("stone", Color(0.92, 0.87, 0.76), 0.78, 0.0, 0.45, 0.25)
	var awning_red := MaterialLibrary.make_toon(Color(0.78, 0.20, 0.16), 0.78, 0.0, true, 0.010, "fabric", 4.0, 0.06)
	var awning_cream := MaterialLibrary.make_toon(Color(0.95, 0.91, 0.82), 0.78, 0.0, false)
	var window_mat := MaterialLibrary.make_toon(Color(1.0, 0.88, 0.56), 0.16, 0.0, false, 0.0, "grain", 1.0, 0.0, 0.3, Color(1.0, 0.80, 0.40), 0.90)
	var wood_mat := MaterialLibrary.make_surface("wood", Color(0.42, 0.25, 0.14), 0.82)
	var asphalt_mat := MaterialLibrary.make_surface("asphalt", Color(0.28, 0.28, 0.30), 0.88, 0.0, 0.45, 0.45)

	# Parking lot pad + parking stall stripes
	MeshFactory.add_box(shop_root, Vector3(28.0, 0.08, 22.0), Vector3(4.0, 0.03, -8.0), asphalt_mat)

	# Building collider + detailed vintage brick storefront
	var body := StaticBody3D.new()
	var col := CollisionShape3D.new()
	var bshape := BoxShape3D.new()
	bshape.size = Vector3(16.0, 6.2, 10.0)
	col.shape = bshape
	col.position = Vector3(0.0, 3.1, 4.0)
	body.add_child(col)
	shop_root.add_child(body)

	MeshFactory.add_box(shop_root, Vector3(16.0, 6.0, 10.0), Vector3(0.0, 3.0, 4.0), brick_mat)
	# Stone cornice, decorative parapet & corner brick pilasters
	MeshFactory.add_box(shop_root, Vector3(16.8, 0.55, 10.8), Vector3(0.0, 6.15, 4.0), trim_mat)
	MeshFactory.add_box(shop_root, Vector3(16.4, 0.45, 10.4), Vector3(0.0, 0.24, 4.0), trim_mat)
	for px in [-7.8, -1.6, 1.6, 7.8]:
		MeshFactory.add_box(shop_root, Vector3(0.55, 6.0, 0.45), Vector3(px, 3.0, -1.02), trim_mat)

	# Striped retro cloth storefront awning
	for i in range(9):
		var ax := -6.4 + float(i) * 1.6
		var amat := awning_red if i % 2 == 0 else awning_cream
		MeshFactory.add_box(shop_root, Vector3(1.58, 0.22, 3.0), Vector3(ax, 3.85, -2.35), amat, Vector3(18.0, 0.0, 0.0))

	# Framed display windows with sills & wooden entry door
	for wx in [-4.7, 4.7]:
		MeshFactory.add_box(shop_root, Vector3(4.4, 2.5, 0.24), Vector3(wx, 1.95, -1.04), wood_mat)
		MeshFactory.add_box(shop_root, Vector3(4.0, 2.1, 0.28), Vector3(wx, 1.95, -1.06), window_mat)
		MeshFactory.add_box(shop_root, Vector3(4.6, 0.18, 0.36), Vector3(wx, 0.68, -1.12), trim_mat)
	MeshFactory.add_box(shop_root, Vector3(1.8, 2.8, 0.26), Vector3(0.0, 1.45, -1.05), wood_mat)
	MeshFactory.add_box(shop_root, Vector3(1.2, 1.3, 0.30), Vector3(0.0, 1.95, -1.06), window_mat)

	# Warm storefront lamps & sidewalk oak barrel props
	var lamp_l := MeshFactory.build_vintage_streetlamp(true)
	lamp_l.position = Vector3(-9.5, 0.0, -2.5)
	shop_root.add_child(lamp_l)
	var lamp_r := MeshFactory.build_vintage_streetlamp(false)
	lamp_r.position = Vector3(9.5, 0.0, -2.5)
	shop_root.add_child(lamp_r)
	MeshFactory.add_cyl(shop_root, 0.36, 0.38, 0.88, Vector3(-6.8, 0.44, -2.0), wood_mat, Vector3.ZERO, "", 14)

	_add_world_sign(shop_root, "PAPPY'S ANTIQUES\n& CURIOSITIES", Vector3(0.0, 5.25, -1.25), 180.0, Color(1.0, 0.92, 0.62))

	# Golden Loading / Drop-off Beacon Zone
	var dropoff := Area3D.new()
	dropoff.name = "ShopDropoffZone"
	dropoff.add_to_group("shop_dropoff")
	dropoff.position = _shop_dropoff_pos
	var dcol := CollisionShape3D.new()
	var dshape := CylinderShape3D.new()
	dshape.radius = 5.0
	dshape.height = 3.0
	dcol.shape = dshape
	dcol.position = Vector3(0.0, 1.5, 0.0)
	dropoff.add_child(dcol)

	var ring_mat := MaterialLibrary.make_toon(Color(1.0, 0.86, 0.24), 0.22, 0.35, false, 0.0, "grain", 1.0, 0.0, 0.3, Color(1.0, 0.82, 0.18), 1.6)
	MeshFactory.add_torus(dropoff, 4.35, 4.65, Vector3(0.0, 0.14, 0.0), ring_mat)
	_add_world_sign(dropoff, "DROP-OFF & SHOP\n(BANK LOOT / [M] MENU)", Vector3(0.0, 2.6, 0.0), 180.0, Color(1.0, 0.94, 0.55), 0.016)
	dropoff.body_entered.connect(_on_shop_dropoff_entered)
	add_child(dropoff)


func _build_estate_sale_mansion() -> void:
	## North-East Quadrant: The Gilded Estate Sale House + HOA Begonia Lawn + 5 Antiques!
	var estate := Node3D.new()
	estate.name = "EstateSaleMansion"
	estate.position = Vector3(36.0, 0.0, -34.0)
	add_child(estate)

	var stucco_mat := MaterialLibrary.make_surface("stone", Color(0.95, 0.91, 0.83), 0.80, 0.0, 0.35, 0.25)
	var roof_mat := MaterialLibrary.make_surface("stone", Color(0.62, 0.30, 0.20), 0.82, 0.0, 0.60, 0.55)
	var wood_mat := MaterialLibrary.make_surface("wood", Color(0.48, 0.30, 0.16), 0.78)
	var lawn_mat := MaterialLibrary.make_surface("grass", Color(0.24, 0.62, 0.24), 0.92, 0.0, 0.28, 0.35)
	var driveway_mat := MaterialLibrary.make_surface("stone", Color(0.70, 0.68, 0.64), 0.85, 0.0, 0.45, 0.30)
	var glass_mat := MaterialLibrary.make_toon(Color(0.98, 0.88, 0.62), 0.15, 0.0, false, 0.0, "grain", 1.0, 0.0, 0.3, Color(1.0, 0.82, 0.42), 0.75)
	var bush_mat := MaterialLibrary.make_foliage(Color(0.18, 0.48, 0.20), Color(0.32, 0.64, 0.24), 0.05, 1.8, 0.6)
	var begonia_mat := MaterialLibrary.make_toon(Color(0.94, 0.26, 0.44), 0.65, 0.0, true, 0.007)

	# Manicured HOA Lawn + Stone Driveway
	MeshFactory.add_box(estate, Vector3(36.0, 0.08, 30.0), Vector3(0.0, 0.03, 2.0), lawn_mat)
	MeshFactory.add_box(estate, Vector3(7.5, 0.10, 24.0), Vector3(-11.0, 0.04, 8.0), driveway_mat)

	# Mid-Century Modern Mansion Collider & Visual
	var body := StaticBody3D.new()
	var col := CollisionShape3D.new()
	var bshape := BoxShape3D.new()
	bshape.size = Vector3(20.0, 6.0, 12.0)
	col.shape = bshape
	col.position = Vector3(2.0, 3.0, -6.0)
	body.add_child(col)
	estate.add_child(body)

	MeshFactory.add_box(estate, Vector3(20.0, 5.6, 12.0), Vector3(2.0, 2.8, -6.0), stucco_mat)
	# Sloped terracotta hip roof + mid-century cantilevered porch overhang & round pillars
	MeshFactory.add_box(estate, Vector3(22.4, 0.55, 7.6), Vector3(2.0, 6.5, -9.2), roof_mat, Vector3(18.0, 0.0, 0.0))
	MeshFactory.add_box(estate, Vector3(22.4, 0.55, 7.6), Vector3(2.0, 6.5, -2.8), roof_mat, Vector3(-18.0, 0.0, 0.0))
	MeshFactory.add_box(estate, Vector3(14.8, 0.35, 5.0), Vector3(2.0, 4.2, 2.2), stucco_mat)
	for cx in [-4.5, 0.0, 4.5, 8.5]:
		MeshFactory.add_cyl(estate, 0.22, 0.24, 4.0, Vector3(cx, 2.1, 4.1), stucco_mat, Vector3.ZERO, "", 16)
	# Panoramic mid-century windows
	for wx in [-4.2, 2.0, 8.2]:
		MeshFactory.add_box(estate, Vector3(3.8, 2.2, 0.20), Vector3(wx, 2.5, 0.05), glass_mat)

	# Front Porch Deck + Prized HOA Begonia Flowerbeds!
	MeshFactory.add_box(estate, Vector3(14.4, 0.30, 4.6), Vector3(2.0, 0.18, 2.2), wood_mat)
	for bx in [-4.0, -1.0, 2.0, 5.0, 8.0, 11.0]:
		MeshFactory.add_sphere(estate, 0.65, Vector3(bx, 0.42, 7.2), bush_mat, Vector3(1.3, 0.72, 1.0), "", 12, 8)
		MeshFactory.add_sphere(estate, 0.26, Vector3(bx + 0.2, 0.72, 7.4), begonia_mat, Vector3(1.1, 0.7, 1.1), "", 10, 6)

	var mbox := MeshFactory.build_mailbox()
	mbox.position = Vector3(-15.2, 0.0, 14.5)
	estate.add_child(mbox)

	_add_world_sign(estate, "GILDED ESTATE SALE\nEARLY BIRDS PROHIBITED BY HOA", Vector3(-14.5, 2.9, 13.0), 0.0, Color(1.0, 0.32, 0.24), 0.018)
	MeshFactory.add_cyl(estate, 0.09, 0.10, 2.7, Vector3(-14.5, 1.35, 13.0), wood_mat, Vector3.ZERO, "", 10)

	# HOA Manicured Lawn Violation Trigger (driving any VW over the grass alerts the HOA!)
	var lawn_area := Area3D.new()
	lawn_area.name = "HOALawnZone"
	var lcol := CollisionShape3D.new()
	var lshape := BoxShape3D.new()
	lshape.size = Vector3(22.0, 2.5, 16.0)
	lcol.shape = lshape
	lcol.position = Vector3(5.0, 1.25, 10.0)
	lawn_area.add_child(lcol)
	lawn_area.body_entered.connect(_on_hoa_lawn_entered)
	estate.add_child(lawn_area)

	# Place the 5 Signature Antiques on Draped Estate Sale Display Tables!
	var tablecloth_mat := MaterialLibrary.make_toon(Color(0.96, 0.94, 0.88), 0.84, 0.0, true, 0.008, "fabric", 4.0, 0.05)
	var antique_spots: Array[Dictionary] = [
		{
			"id": "atomic_starburst_clock_1958",
			"pos": Vector3(2.0, 0.95, 2.4),
			"stars": 2,
			"reason": "Snagged the 1958 Atomic Brass Starburst Clock before opening bell!",
		},
		{
			"id": "cream_leather_lockbox_1952",
			"pos": Vector3(-2.5, 0.95, 3.0),
			"stars": 1,
			"reason": "Scooped up the 1952 Cream Leather Collector's Lockbox!",
		},
		{
			"id": "tiffany_dragonfly_lamp_1912",
			"pos": Vector3(6.5, 0.95, 3.0),
			"stars": 1,
			"reason": "Grabbed a priceless Leaded Stained-Glass Dragonfly Lamp!",
		},
		{
			"id": "grandfather_clock_1895",
			"pos": Vector3(-6.2, 0.12, 4.8),
			"stars": 1,
			"reason": "Hoisted an 1895 Walnut Grandfather Clock off the porch!",
		},
		{
			"id": "vw_porcelain_dealership_sign_1961",
			"pos": Vector3(11.0, 0.95, 5.2),
			"stars": 1,
			"reason": "Claimed the rare 1961 Porcelain VW Dealership Neon Sign!",
		},
	]

	for spot in antique_spots:
		var table_pos: Vector3 = spot["pos"]
		if table_pos.y > 0.5:
			MeshFactory.add_box(estate, Vector3(1.85, 0.10, 1.25), Vector3(table_pos.x, 0.86, table_pos.z), tablecloth_mat)
			MeshFactory.add_box(estate, Vector3(1.78, 0.65, 1.18), Vector3(table_pos.x, 0.50, table_pos.z), tablecloth_mat)
			for lx in [-0.78, 0.78]:
				for lz in [-0.50, 0.50]:
					MeshFactory.add_cyl(estate, 0.04, 0.04, 0.85, Vector3(table_pos.x + lx, 0.42, table_pos.z + lz), wood_mat, Vector3.ZERO, "", 8)
		var pickup := AntiquePickup.new()
		pickup.antique_id = spot["id"]
		pickup.triggers_polite_heat_stars = int(spot["stars"])
		pickup.violation_reason = spot["reason"]
		pickup.position = table_pos
		estate.add_child(pickup)
		_estate_antiques.append(pickup)


func _build_pay_n_patina_garage() -> void:
	## North-West Quadrant: Retro Mid-Century Pay 'n' Patina Air-Cooled VW Respray Garage!
	var garage := Node3D.new()
	garage.name = "PayNPatinaGarage"
	garage.position = Vector3(-36.0, 0.0, -32.0)
	add_child(garage)

	var teal_mat := MaterialLibrary.make_toon(Color(0.16, 0.58, 0.60), 0.52, 0.14, true, 0.014, "grain", 2.0, 0.05)
	var orange_mat := MaterialLibrary.make_toon(Color(0.94, 0.46, 0.16), 0.48, 0.14, true, 0.014, "grain", 2.0, 0.05)
	var cream_mat := MaterialLibrary.make_toon(Color(0.96, 0.93, 0.84), 0.58, 0.0, false)
	var neon_mat := MaterialLibrary.make_toon(Color(0.28, 0.94, 0.58), 0.20, 0.0, false, 0.0, "grain", 1.0, 0.0, 0.3, Color(0.24, 0.92, 0.52), 2.0)
	var tire_mat := MaterialLibrary.make_toon(Color(0.12, 0.12, 0.13), 0.88, 0.0, false)

	# Drive-through Arch Pillars (wide open center so VWs can cruise straight through!)
	for x_p in [-4.5, 4.5]:
		var pillar_body := StaticBody3D.new()
		var pcol := CollisionShape3D.new()
		var pshape := BoxShape3D.new()
		pshape.size = Vector3(1.6, 5.4, 9.0)
		pcol.shape = pshape
		pcol.position = Vector3(x_p, 2.7, 0.0)
		pillar_body.add_child(pcol)
		garage.add_child(pillar_body)
		MeshFactory.add_box(garage, Vector3(1.6, 5.4, 9.0), Vector3(x_p, 2.7, 0.0), teal_mat)
		MeshFactory.add_box(garage, Vector3(1.74, 0.36, 9.1), Vector3(x_p, 1.35, 0.0), cream_mat)
		# Stacked vintage whitewall tires outside the garage bay
		for ty in [0.16, 0.42, 0.68]:
			MeshFactory.add_torus(garage, 0.22, 0.42, Vector3(x_p + signf(x_p) * 1.35, ty, 3.6), tire_mat)

	# Googie mid-century angled canopy roof + glowing neon strip
	MeshFactory.add_box(garage, Vector3(11.8, 1.15, 9.8), Vector3(0.0, 5.85, 0.0), orange_mat, Vector3(-4.0, 0.0, 0.0))
	MeshFactory.add_capsule(garage, 0.08, 11.4, Vector3(0.0, 5.45, 4.95), neon_mat, Vector3(0.0, 0.0, 90.0))
	MeshFactory.add_box(garage, Vector3(7.0, 0.10, 8.6), Vector3(0.0, 0.06, 0.0), neon_mat)
	_add_world_sign(garage, "PAY 'N' PATINA\nVW RESPRAY (CLEARS HEAT!)", Vector3(0.0, 6.45, 5.05), 0.0, Color(0.95, 1.0, 0.72), 0.018)

	var trigger := Area3D.new()
	var tcol := CollisionShape3D.new()
	var tshape := BoxShape3D.new()
	tshape.size = Vector3(6.8, 3.5, 7.6)
	tcol.shape = tshape
	tcol.position = Vector3(0.0, 1.75, 0.0)
	trigger.add_child(tcol)
	trigger.body_entered.connect(_on_pay_n_patina_entered)
	garage.add_child(trigger)


func _build_bayside_vw_swap_meet() -> void:
	## South-East Quadrant: Bayside Swap Meet & Vintage Air-Cooled VW Gathering
	var swap := Node3D.new()
	swap.name = "BaysideVWSwapMeet"
	swap.position = Vector3(34.0, 0.0, 32.0)
	add_child(swap)

	var lot_mat := MaterialLibrary.make_surface("asphalt", Color(0.56, 0.52, 0.45), 0.90, 0.0, 0.45, 0.50)
	var wood_mat := MaterialLibrary.make_surface("wood", Color(0.52, 0.36, 0.22), 0.85)
	MeshFactory.add_box(swap, Vector3(34.0, 0.08, 28.0), Vector3(0.0, 0.03, 0.0), lot_mat)

	var canopy_colors: Array[Color] = [Color(0.88, 0.34, 0.24), Color(0.24, 0.58, 0.78), Color(0.92, 0.72, 0.20)]
	var pole_mat := MaterialLibrary.make_toon(Color(0.76, 0.78, 0.80), 0.35, 0.70, false)
	for i in range(3):
		var cx := -9.0 + float(i) * 9.0
		var cmat := MaterialLibrary.make_toon(canopy_colors[i], 0.78, 0.0, true, 0.010, "fabric", 3.5, 0.06)
		# Peaked pyramidal pop-up vendor tent canopy + folding table beneath
		MeshFactory.add_cyl(swap, 0.12, 3.85, 1.35, Vector3(cx, 3.85, 9.5), cmat, Vector3(0.0, 45.0, 0.0), "", 4)
		MeshFactory.add_box(swap, Vector3(3.4, 0.10, 1.1), Vector3(cx, 0.88, 9.5), wood_mat)
		for px in [-2.4, 2.4]:
			for pz in [-2.2, 2.2]:
				MeshFactory.add_cyl(swap, 0.045, 0.045, 3.2, Vector3(cx + px, 1.6, 9.5 + pz), pole_mat, Vector3.ZERO, "", 8)

	_add_world_sign(swap, "BAYSIDE SWAP MEET\n& AIR-COOLED VW CLUB", Vector3(0.0, 4.9, 7.2), 180.0, Color(1.0, 0.94, 0.75), 0.018)


func _build_palm_trees_streetlamps_and_boundaries() -> void:
	var palm_positions: Array[Vector3] = [
		Vector3(-12.0, 0.0, -50.0), Vector3(12.0, 0.0, -50.0),
		Vector3(-12.0, 0.0, -18.0), Vector3(12.0, 0.0, -18.0),
		Vector3(-12.0, 0.0, 18.0), Vector3(12.0, 0.0, 18.0),
		Vector3(-12.0, 0.0, 50.0), Vector3(12.0, 0.0, 50.0),
		Vector3(-48.0, 0.0, -12.0), Vector3(48.0, 0.0, -12.0),
		Vector3(-48.0, 0.0, 12.0), Vector3(48.0, 0.0, 12.0),
	]
	for i in range(palm_positions.size()):
		var palm := MeshFactory.build_palm_tree()
		palm.position = palm_positions[i]
		palm.rotation_degrees.y = float(i) * 47.0
		add_child(palm)

	# Vintage mid-century streetlamps lining Maplewood & Hollow Ave
	var lamp_spots: Array[Vector3] = [
		Vector3(-9.2, 0.0, -32.0), Vector3(9.2, 0.0, -32.0),
		Vector3(-9.2, 0.0, 32.0), Vector3(9.2, 0.0, 32.0),
		Vector3(-28.0, 0.0, -9.2), Vector3(28.0, 0.0, -9.2),
		Vector3(-28.0, 0.0, 9.2), Vector3(28.0, 0.0, 9.2),
	]
	for i in range(lamp_spots.size()):
		var lamp := MeshFactory.build_vintage_streetlamp(i % 2 == 0)
		lamp.position = lamp_spots[i]
		add_child(lamp)

	# Perimeter Neighborhood Hedges enclosing both San Patina AND Pappy's Homestead
	var hedge_mat := MaterialLibrary.make_surface("grass", Color(0.18, 0.42, 0.18), 0.92, 0.0, 0.55, 0.65)
	var walls := [
		[Vector3(256.0, 3.0, 2.0), Vector3(-55.0, 1.5, -70.0)],
		[Vector3(256.0, 3.0, 2.0), Vector3(-55.0, 1.5, 70.0)],
		[Vector3(2.0, 3.0, 144.0), Vector3(-180.0, 1.5, 0.0)],
		[Vector3(2.0, 3.0, 144.0), Vector3(70.0, 1.5, 0.0)],
	]
	for w in walls:
		var wb := StaticBody3D.new()
		var wc := CollisionShape3D.new()
		var ws := BoxShape3D.new()
		ws.size = w[0]
		wc.shape = ws
		wc.position = w[1]
		wb.add_child(wc)
		MeshFactory.add_box(wb, w[0], w[1], hedge_mat)
		add_child(wb)


func _scatter_town_foliage_multimesh() -> void:
	## Single-draw-call MultiMeshInstance3D grass tufts & golden wildflowers across grassy verges!
	var rng := RandomNumberGenerator.new()
	rng.seed = 1958

	var grass_transforms: Array[Transform3D] = []
	for _i in range(260):
		var gx := rng.randf_range(-168.0, 62.0)
		var gz := rng.randf_range(-62.0, 62.0)
		# Keep roads & central pads clear
		if absf(gx) < 11.0 or absf(gz) < 10.5:
			continue
		if gx > -56.0 and gx < -18.0 and gz > 14.0 and gz < 48.0:
			continue
		if gx > 14.0 and gx < 54.0 and gz > 15.0 and gz < 49.0:
			continue
		if gx > -148.0 and gx < -96.0 and gz > -44.0 and gz < 30.0:
			continue
		var s := rng.randf_range(0.65, 1.35)
		var b := Basis(Vector3.UP, rng.randf_range(0.0, TAU)).scaled(Vector3(s, s, s))
		grass_transforms.append(Transform3D(b, Vector3(gx, 0.16 * s, gz)))

	if not grass_transforms.is_empty():
		var mm := MultiMesh.new()
		mm.transform_format = MultiMesh.TRANSFORM_3D
		var tuft := CylinderMesh.new()
		tuft.top_radius = 0.04
		tuft.bottom_radius = 0.24
		tuft.height = 0.36
		tuft.radial_segments = 5
		mm.mesh = tuft
		mm.instance_count = grass_transforms.size()
		for i in range(grass_transforms.size()):
			mm.set_instance_transform(i, grass_transforms[i])
		var mmi := MultiMeshInstance3D.new()
		mmi.name = "WorldGrassTufts"
		mmi.multimesh = mm
		mmi.material_override = MaterialLibrary.make_foliage(Color(0.24, 0.50, 0.20), Color(0.46, 0.72, 0.26), 0.08, 2.3, 1.2)
		mmi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		add_child(mmi)


func _spawn_vintage_vw_fleet() -> void:
	## 7 iconic drivable vintage air-cooled VW Bugs & Type 2 Microbuses across Homestead & San Patina!
	var fleet: Array[Dictionary] = [
		{
			"id": "vw_bus_65_kombi",
			"pos": Vector3(-124.0, 0.2, -7.0), # Parked right on Pappy's Farmhouse gravel driveway!
			"rot_y": -90.0,
			"body": Color(0.18, 0.56, 0.58), # Turquoise Titan
			"top": Color(0.95, 0.92, 0.84),
		},
		{
			"id": "vw_super_beetle_71",
			"pos": Vector3(-109.0, 0.2, -23.0), # Parked outside Pappy's Homestead Timber Barn!
			"rot_y": 15.0,
			"body": Color(0.76, 0.34, 0.22), # Patina Rust-Orange Barn Bug
			"top": Color(0.76, 0.34, 0.22),
		},
		{
			"id": "vw_bug_67_chrome",
			"pos": Vector3(-24.0, 0.2, 26.0), # Parked outside Pappy's Shop in town!
			"rot_y": -90.0,
			"body": Color(0.82, 0.16, 0.16), # Ruby Red Cherry Bomb
			"top": Color(0.82, 0.16, 0.16),
		},
		{
			"id": "vw_bus_74_westy",
			"pos": Vector3(16.0, 0.2, -20.0),
			"rot_y": 180.0,
			"body": Color(0.90, 0.44, 0.30), # Coral & White Early Bird Westy
			"top": Color(0.96, 0.94, 0.88),
		},
		{
			"id": "vw_bug_63_ragtop",
			"pos": Vector3(26.0, 0.2, 26.0),
			"rot_y": 35.0,
			"body": Color(0.42, 0.68, 0.48), # Beryl Green Little Pea
			"top": Color(0.42, 0.68, 0.48),
		},
		{
			"id": "vw_baja_bug_73",
			"pos": Vector3(34.0, 0.2, 26.0),
			"rot_y": 15.0,
			"body": Color(0.92, 0.50, 0.14), # Sunburst Orange Baja Bug
			"top": Color(0.92, 0.50, 0.14),
		},
		{
			"id": "vw_bus_62_samba",
			"pos": Vector3(43.0, 0.2, 26.0),
			"rot_y": -20.0,
			"body": Color(0.68, 0.16, 0.18), # Sealing Wax Red 23-Window Samba
			"top": Color(0.94, 0.90, 0.80),
		},
	]

	for entry in fleet:
		var vw := VintageVWController.new()
		vw.vehicle_id = entry["id"]
		vw.body_color = entry["body"]
		vw.top_color = entry["top"]
		vw.position = entry["pos"]
		vw.rotation_degrees.y = float(entry["rot_y"])
		vw.driver_exited.connect(_on_pappy_exited_vehicle)
		add_child(vw)
		_vehicles.append(vw)


func _spawn_pappy() -> void:
	pappy = PappyController.new()
	pappy.name = "Pappy"
	pappy.position = _pappy_spawn_pos
	pappy.entered_vehicle.connect(_on_pappy_entered_vehicle)
	add_child(pappy)


func _spawn_hoa_patrols() -> void:
	var cart1 := HOAPatrolCart.new()
	cart1.name = "HOAPatrolCart_1"
	cart1.position = Vector3(14.0, 0.2, -12.0)
	cart1.patrol_waypoints = [
		Vector3(12.0, 0.2, -12.0),
		Vector3(52.0, 0.2, -12.0),
		Vector3(52.0, 0.2, -52.0),
		Vector3(12.0, 0.2, -52.0),
	]
	add_child(cart1)

	var cart2 := HOAPatrolCart.new()
	cart2.name = "HOAPatrolCart_2"
	cart2.position = Vector3(-4.0, 0.2, -26.0)
	cart2.patrol_waypoints = [
		Vector3(-4.0, 0.2, -45.0),
		Vector3(-4.0, 0.2, 30.0),
		Vector3(4.0, 0.2, 30.0),
		Vector3(4.0, 0.2, -45.0),
	]
	add_child(cart2)


func _setup_camera() -> void:
	camera_rig = Node3D.new()
	camera_rig.name = "CameraRig"
	add_child(camera_rig)

	camera = Camera3D.new()
	camera.fov = 60.0
	camera.position = Vector3(0.0, 4.2, 8.6)
	camera_rig.add_child(camera)
	camera.current = true


func _setup_hud() -> void:
	hud = GameHUD.new()
	hud.name = "GameHUD"
	hud.respawn_estate_sale_requested.connect(respawn_all_estate_antiques)
	add_child(hud)


func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventMouseButton:
		var mb := event as InputEventMouseButton
		if mb.button_index == MOUSE_BUTTON_RIGHT or mb.button_index == MOUSE_BUTTON_LEFT:
			_dragging_cam = mb.pressed
	elif event is InputEventMouseMotion and _dragging_cam:
		var mm := event as InputEventMouseMotion
		_cam_yaw -= mm.relative.x * 0.0055
		_cam_pitch = clampf(_cam_pitch - mm.relative.y * 0.0045, -0.78, -0.14)
	elif event is InputEventKey:
		var ke := event as InputEventKey
		if ke.pressed and not ke.echo and ke.keycode == KEY_F3:
			toggle_graphics_quality()


func _process(delta: float) -> void:
	_lawn_violation_cooldown = maxf(_lawn_violation_cooldown - delta, 0.0)
	_respray_cooldown = maxf(_respray_cooldown - delta, 0.0)

	# Smooth cinematic 3rd-person camera follow + speed-reactive dynamic FOV
	var target_node: Node3D = active_vehicle if active_vehicle != null else pappy
	if target_node != null:
		var follow_pos := target_node.global_position + Vector3(0.0, 1.75, 0.0)
		camera_rig.global_position = camera_rig.global_position.lerp(follow_pos, clampf(delta * 8.5, 0.0, 1.0))

		if active_vehicle != null and not _dragging_cam and absf(active_vehicle.current_speed) > 1.2:
			_cam_yaw = lerp_angle(_cam_yaw, active_vehicle.rotation.y, clampf(delta * 3.4, 0.0, 1.0))

		var desired_dist := 10.6 if active_vehicle != null else 6.8
		var cam_offset := Vector3(0.0, -sin(_cam_pitch) * desired_dist, cos(_cam_pitch) * desired_dist)
		camera_rig.rotation = Vector3(0.0, _cam_yaw, 0.0)
		camera.position = camera.position.lerp(cam_offset, clampf(delta * 7.2, 0.0, 1.0))
		camera.look_at(camera_rig.global_position + Vector3(0.0, 0.52, 0.0), Vector3.UP)

		var target_fov := 60.0
		if active_vehicle != null:
			target_fov = 62.0 + clampf(absf(active_vehicle.current_speed) / 18.0, 0.0, 1.0) * 8.5
		camera.fov = lerpf(camera.fov, target_fov, clampf(delta * 5.0, 0.0, 1.0))

		if pappy != null:
			pappy.camera_yaw = _cam_yaw

	if hud != null:
		hud.update_runtime_telemetry(pappy, active_vehicle)


func _on_pappy_entered_vehicle(vehicle: VintageVWController) -> void:
	active_vehicle = vehicle


func _on_pappy_exited_vehicle(_pappy_ref: PappyController, _vehicle: VintageVWController) -> void:
	active_vehicle = null


func _on_shop_dropoff_entered(body: Node3D) -> void:
	if (body == pappy or body == active_vehicle) and not GameManager.unbanked_loot.is_empty():
		var loot := GameManager.clear_unbanked_loot()
		var count := EconomyManager.bank_heist_haul(loot)
		if count > 0:
			GameManager.show_toast("HEIST HAUL BANKED!", "Rolled into Pappy's Shop with %d antique(s)! Press [M] to Restore, Sell, or Curate." % count)


func _on_hoa_lawn_entered(body: Node3D) -> void:
	if body is VintageVWController and body.is_player_driving and _lawn_violation_cooldown <= 0.0:
		_lawn_violation_cooldown = 12.0
		HeatManager.add_etiquette_violation(1, "Drove a classic Volkswagen right across the HOA begonias!")


func _on_pay_n_patina_entered(body: Node3D) -> void:
	if body is VintageVWController and body.is_player_driving and _respray_cooldown <= 0.0:
		_respray_cooldown = 6.0
		body.apply_pay_n_patina_respray()
		HeatManager.visit_pay_n_patina()
		GameManager.show_toast("PAY 'N' PATINA RESPRAY!", "Fresh vintage paint job applied—all Polite Heat cleared! The HOA won't recognize this VW!")


func _on_pappy_cited(fine_amount: int) -> void:
	var paid := EconomyManager.pay_hoa_fine(fine_amount)
	var forfeited := GameManager.clear_unbanked_loot()
	if not forfeited.is_empty():
		respawn_all_estate_antiques()
	if active_vehicle != null:
		active_vehicle.exit_driver_seat()
	pappy.set_on_foot_active(true, _pappy_spawn_pos)
	GameManager.show_toast(
		"CITED BY SAN PATINA HOA!",
		"Stern lecture received + $%d etiquette fine paid. Unbanked loot returned to Estate Sale—grab a coffee and try again!" % paid
	)


func respawn_all_estate_antiques() -> void:
	for pickup in _estate_antiques:
		pickup.respawn_at_estate_sale()
	GameManager.show_toast("NEW WEEKEND ESTATE SALE!", "Fresh mid-century antiques just hit the tables across Maplewood Avenue!")


func _on_portal_activated(dest_pos: Vector3, target_zone: String) -> void:
	if active_vehicle != null:
		active_vehicle.exit_driver_seat()
	pappy.set_on_foot_active(true, dest_pos)
	camera_rig.global_position = dest_pos + Vector3(0.0, 1.8, 0.0)
	CavernManager.set_zone(target_zone)

	var in_cave := (target_zone == "CAVERN")
	pappy.set_cavern_lantern(in_cave)
	if _sun_light != null:
		_sun_light.light_energy = 0.12 if in_cave else 1.55
	if _world_env != null and _world_env.environment != null:
		var env := _world_env.environment
		env.ambient_light_energy = 0.24 if in_cave else 0.72
		env.fog_light_color = Color(0.06, 0.15, 0.19) if in_cave else Color(0.96, 0.82, 0.66)
		env.fog_density = 0.014 if in_cave else 0.0022

	if in_cave:
		GameManager.show_toast(
			"ENTERED: WHISPERING HOLLOW CAVERN",
			"Pappy's brass lantern flickers on! Find & decode all 4 Ancient Hieroglyphics (%d/4) to unlock the Hidden Civilization!" % CavernManager.decoded_clue_ids.size()
		)


func _add_world_sign(parent: Node3D, text_val: String, pos: Vector3, rot_y_deg: float, tint: Color, pixel_sz: float = 0.022) -> void:
	var lbl := Label3D.new()
	lbl.text = text_val
	lbl.font_size = 42
	lbl.pixel_size = pixel_sz
	lbl.modulate = tint
	lbl.outline_size = 10
	lbl.outline_modulate = Color(0.08, 0.08, 0.10)
	lbl.position = pos
	lbl.rotation_degrees.y = rot_y_deg
	parent.add_child(lbl)
