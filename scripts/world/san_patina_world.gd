extends Node3D
class_name SanPatinaWorld
## Playable Milestone 1 Vertical Slice ("The Starburst Heist") for Grand Theft Antique.
## Builds San Patina's palm-lined neighborhood, Pappy's Antiques & Curiosities,
## the Estate Sale Mansion, Pay 'n' Patina Garage, Bayside VW Swap Meet,
## 6 drivable vintage air-cooled VW Bugs & Buses, and patrolling HOA Golf Carts.

var pappy: PappyController
var active_vehicle: VintageVWController = null
var camera_rig: Node3D
var camera: Camera3D
var hud: GameHUD

var _cam_yaw: float = 0.0
var _cam_pitch: float = -0.34
var _dragging_cam: bool = false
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
	_build_palm_trees_and_boundaries()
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
	sky_mat.sky_top_color = Color(0.28, 0.48, 0.78)
	sky_mat.sky_horizon_color = Color(0.98, 0.68, 0.42)
	sky_mat.ground_bottom_color = Color(0.22, 0.20, 0.18)
	sky_mat.ground_horizon_color = Color(0.86, 0.64, 0.44)
	sky.sky_material = sky_mat
	env.background_mode = Environment.BG_SKY
	env.sky = sky
	env.ambient_light_source = Environment.AMBIENT_SOURCE_SKY
	env.ambient_light_energy = 0.65

	_world_env = WorldEnvironment.new()
	_world_env.environment = env
	add_child(_world_env)

	_sun_light = DirectionalLight3D.new()
	_sun_light.light_color = Color(1.0, 0.90, 0.72)
	_sun_light.light_energy = 1.45
	_sun_light.shadow_enabled = true
	_sun_light.rotation_degrees = Vector3(-36.0, 42.0, 0.0)
	add_child(_sun_light)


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

	var grass_mat := MeshFactory.make_mat(Color(0.32, 0.54, 0.26), 0.94)
	MeshFactory.add_box(ground, Vector3(260.0, 1.0, 150.0), Vector3(-55.0, -0.5, 0.0), grass_mat)

	# Sun-baked Asphalt Cross Avenue + Hollow Country Road extending West to Pappy's Homestead
	var road_mat := MeshFactory.make_mat(Color(0.24, 0.25, 0.27), 0.88)
	var sidewalk_mat := MeshFactory.make_mat(Color(0.76, 0.73, 0.66), 0.86)
	var stripe_mat := MeshFactory.make_mat(Color(0.95, 0.80, 0.20), 0.75)

	MeshFactory.add_box(ground, Vector3(18.0, 0.06, 136.0), Vector3(0.0, 0.02, 0.0), sidewalk_mat)
	MeshFactory.add_box(ground, Vector3(136.0, 0.06, 18.0), Vector3(0.0, 0.02, 0.0), sidewalk_mat)
	MeshFactory.add_box(ground, Vector3(13.5, 0.08, 136.0), Vector3(0.0, 0.03, 0.0), road_mat)
	MeshFactory.add_box(ground, Vector3(172.0, 0.08, 13.5), Vector3(-18.0, 0.03, 0.0), road_mat)

	for offset in range(-58, 62, 10):
		if abs(offset) > 8:
			MeshFactory.add_box(ground, Vector3(0.28, 0.09, 4.2), Vector3(0.0, 0.04, float(offset)), stripe_mat)
	for x_off in range(-96, 62, 10):
		if abs(x_off) > 8:
			MeshFactory.add_box(ground, Vector3(4.2, 0.09, 0.28), Vector3(float(x_off), 0.04, 0.0), stripe_mat)

	# Roadway sign pointing East into San Patina & West to Pappy's Homestead
	_add_world_sign(ground, "← PAPPY'S HOMESTEAD  |  SAN PATINA TOWN →", Vector3(-68.0, 3.0, -8.8), 0.0, Color(1.0, 0.94, 0.72), 0.017)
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

	var brick_mat := MeshFactory.make_mat(Color(0.62, 0.34, 0.24), 0.85)
	var trim_mat := MeshFactory.make_mat(Color(0.92, 0.86, 0.74), 0.78)
	var awning_mat := MeshFactory.make_mat(Color(0.76, 0.22, 0.16), 0.80)
	var window_mat := MeshFactory.make_mat(Color(1.0, 0.88, 0.56), 0.2, 0.0, Color(1.0, 0.80, 0.40), 0.75)
	var asphalt_mat := MeshFactory.make_mat(Color(0.28, 0.28, 0.30), 0.88)

	# Parking lot pad
	MeshFactory.add_box(shop_root, Vector3(28.0, 0.08, 22.0), Vector3(4.0, 0.03, -8.0), asphalt_mat)

	# Building collider + structure
	var body := StaticBody3D.new()
	var col := CollisionShape3D.new()
	var bshape := BoxShape3D.new()
	bshape.size = Vector3(16.0, 6.2, 10.0)
	col.shape = bshape
	col.position = Vector3(0.0, 3.1, 4.0)
	body.add_child(col)
	shop_root.add_child(body)

	MeshFactory.add_box(shop_root, Vector3(16.0, 6.0, 10.0), Vector3(0.0, 3.0, 4.0), brick_mat)
	MeshFactory.add_box(shop_root, Vector3(16.6, 0.6, 10.6), Vector3(0.0, 6.2, 4.0), trim_mat)
	MeshFactory.add_box(shop_root, Vector3(14.5, 0.35, 3.0), Vector3(0.0, 3.7, -2.2), awning_mat, Vector3(16.0, 0.0, 0.0))
	MeshFactory.add_box(shop_root, Vector3(4.2, 2.2, 0.2), Vector3(-4.2, 1.8, -1.05), window_mat)
	MeshFactory.add_box(shop_root, Vector3(4.2, 2.2, 0.2), Vector3(4.2, 1.8, -1.05), window_mat)

	_add_world_sign(shop_root, "PAPPY'S ANTIQUES\n& CURIOSITIES", Vector3(0.0, 5.2, -1.2), 180.0, Color(1.0, 0.92, 0.62))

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

	var ring_mat := MeshFactory.make_mat(Color(1.0, 0.84, 0.22), 0.3, 0.0, Color(1.0, 0.82, 0.18), 1.4)
	MeshFactory.add_cyl(dropoff, 4.6, 4.6, 0.10, Vector3(0.0, 0.09, 0.0), ring_mat)
	_add_world_sign(dropoff, "DROP-OFF & SHOP\n(BANK LOOT / [M] MENU)", Vector3(0.0, 2.6, 0.0), 180.0, Color(1.0, 0.94, 0.55), 0.016)
	dropoff.body_entered.connect(_on_shop_dropoff_entered)
	add_child(dropoff)


func _build_estate_sale_mansion() -> void:
	## North-East Quadrant: The Gilded Estate Sale House + HOA Begonia Lawn + 5 Antiques!
	var estate := Node3D.new()
	estate.name = "EstateSaleMansion"
	estate.position = Vector3(36.0, 0.0, -34.0)
	add_child(estate)

	var stucco_mat := MeshFactory.make_mat(Color(0.94, 0.90, 0.82), 0.82)
	var roof_mat := MeshFactory.make_mat(Color(0.56, 0.30, 0.20), 0.85)
	var wood_mat := MeshFactory.make_mat(Color(0.48, 0.30, 0.16), 0.78)
	var lawn_mat := MeshFactory.make_mat(Color(0.24, 0.64, 0.24), 0.92)
	var driveway_mat := MeshFactory.make_mat(Color(0.68, 0.66, 0.62), 0.86)

	# Manicured HOA Lawn + Driveway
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
	MeshFactory.add_box(estate, Vector3(22.0, 0.8, 14.0), Vector3(2.0, 6.0, -6.0), roof_mat)
	# Front Porch & Estate Sale Display Tables
	MeshFactory.add_box(estate, Vector3(14.0, 0.30, 4.5), Vector3(2.0, 0.18, 2.2), wood_mat)

	_add_world_sign(estate, "GILDED ESTATE SALE\nEARLY BIRDS PROHIBITED BY HOA", Vector3(-14.5, 2.8, 14.0), 0.0, Color(1.0, 0.32, 0.24), 0.018)
	MeshFactory.add_box(estate, Vector3(0.18, 2.6, 0.18), Vector3(-14.5, 1.3, 14.0), wood_mat)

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

	# Place the 5 Signature Antiques on Display Tables / Porch!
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
			MeshFactory.add_box(estate, Vector3(1.8, 0.86, 1.2), Vector3(table_pos.x, 0.43, table_pos.z), wood_mat)
		var pickup := AntiquePickup.new()
		pickup.antique_id = spot["id"]
		pickup.triggers_polite_heat_stars = int(spot["stars"])
		pickup.violation_reason = spot["reason"]
		pickup.position = table_pos
		estate.add_child(pickup)
		_estate_antiques.append(pickup)


func _build_pay_n_patina_garage() -> void:
	## North-West Quadrant: Pay 'n' Patina Air-Cooled VW Respray Garage (Clears Polite Heat!)
	var garage := Node3D.new()
	garage.name = "PayNPatinaGarage"
	garage.position = Vector3(-36.0, 0.0, -32.0)
	add_child(garage)

	var teal_mat := MeshFactory.make_mat(Color(0.16, 0.56, 0.58), 0.65)
	var orange_mat := MeshFactory.make_mat(Color(0.92, 0.46, 0.18), 0.65)
	var pad_mat := MeshFactory.make_mat(Color(0.24, 0.84, 0.44), 0.35, 0.0, Color(0.20, 0.85, 0.42), 1.0)

	# Drive-through Arch Pillars (no blocker in center so VWs can cruise straight through!)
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

	MeshFactory.add_box(garage, Vector3(11.2, 1.2, 9.4), Vector3(0.0, 5.8, 0.0), orange_mat)
	MeshFactory.add_box(garage, Vector3(7.0, 0.10, 8.6), Vector3(0.0, 0.06, 0.0), pad_mat)
	_add_world_sign(garage, "PAY 'N' PATINA\nVW RESPRAY (CLEARS HEAT!)", Vector3(0.0, 6.2, 4.9), 0.0, Color(0.95, 1.0, 0.72), 0.018)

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

	var lot_mat := MeshFactory.make_mat(Color(0.58, 0.54, 0.46), 0.90)
	MeshFactory.add_box(swap, Vector3(34.0, 0.08, 28.0), Vector3(0.0, 0.03, 0.0), lot_mat)

	var canopy_colors := [Color(0.88, 0.34, 0.24), Color(0.24, 0.58, 0.78), Color(0.92, 0.72, 0.20)]
	var pole_mat := MeshFactory.make_mat(Color(0.75, 0.75, 0.78), 0.4, 0.6)
	for i in range(3):
		var cx := -9.0 + float(i) * 9.0
		var cmat := MeshFactory.make_mat(canopy_colors[i], 0.80)
		MeshFactory.add_box(swap, Vector3(5.6, 0.20, 4.4), Vector3(cx, 3.2, 9.5), cmat)
		for px in [-2.5, 2.5]:
			for pz in [-1.9, 1.9]:
				MeshFactory.add_box(swap, Vector3(0.12, 3.2, 0.12), Vector3(cx + px, 1.6, 9.5 + pz), pole_mat)

	_add_world_sign(swap, "BAYSIDE SWAP MEET\n& AIR-COOLED VW CLUB", Vector3(0.0, 4.4, 7.2), 180.0, Color(1.0, 0.94, 0.75), 0.018)


func _build_palm_trees_and_boundaries() -> void:
	var palm_positions: Array[Vector3] = [
		Vector3(-12.0, 0.0, -50.0), Vector3(12.0, 0.0, -50.0),
		Vector3(-12.0, 0.0, -18.0), Vector3(12.0, 0.0, -18.0),
		Vector3(-12.0, 0.0, 18.0), Vector3(12.0, 0.0, 18.0),
		Vector3(-12.0, 0.0, 50.0), Vector3(12.0, 0.0, 50.0),
		Vector3(-48.0, 0.0, -12.0), Vector3(48.0, 0.0, -12.0),
		Vector3(-48.0, 0.0, 12.0), Vector3(48.0, 0.0, 12.0),
	]
	for pos in palm_positions:
		var palm := MeshFactory.build_palm_tree()
		palm.position = pos
		add_child(palm)

	# Perimeter Neighborhood Hedges enclosing both San Patina AND Pappy's Homestead (open road connects them!)
	var hedge_mat := MeshFactory.make_mat(Color(0.18, 0.42, 0.18), 0.92)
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
	camera.fov = 62.0
	camera.position = Vector3(0.0, 4.4, 9.2)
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


func _process(delta: float) -> void:
	_lawn_violation_cooldown = maxf(_lawn_violation_cooldown - delta, 0.0)
	_respray_cooldown = maxf(_respray_cooldown - delta, 0.0)

	# Smooth 3rd-person camera follow
	var target_node: Node3D = active_vehicle if active_vehicle != null else pappy
	if target_node != null:
		var follow_pos := target_node.global_position + Vector3(0.0, 1.8, 0.0)
		camera_rig.global_position = camera_rig.global_position.lerp(follow_pos, clampf(delta * 8.0, 0.0, 1.0))

		if active_vehicle != null and not _dragging_cam and absf(active_vehicle.current_speed) > 1.2:
			_cam_yaw = lerp_angle(_cam_yaw, active_vehicle.rotation.y, clampf(delta * 3.2, 0.0, 1.0))

		var desired_dist := 11.2 if active_vehicle != null else 7.6
		var cam_offset := Vector3(0.0, -sin(_cam_pitch) * desired_dist, cos(_cam_pitch) * desired_dist)
		camera_rig.rotation = Vector3(0.0, _cam_yaw, 0.0)
		camera.position = camera.position.lerp(cam_offset, clampf(delta * 7.0, 0.0, 1.0))
		camera.look_at(camera_rig.global_position + Vector3(0.0, 0.6, 0.0), Vector3.UP)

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
		_sun_light.light_energy = 0.14 if in_cave else 1.45
	if _world_env != null and _world_env.environment != null:
		_world_env.environment.ambient_light_energy = 0.22 if in_cave else 0.65

	if in_cave:
		GameManager.show_toast(
			"ENTERED: WHISPERING HOLLOW CAVERN",
			"Pappy's lantern flickers on! Find & decode all 4 Ancient Hieroglyphics (%d/4) to unlock the Hidden Civilization!" % CavernManager.decoded_clue_ids.size()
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
