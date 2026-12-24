extends Node3D
class_name PappysHomestead
## Pappy's primary residence outside of San Patina — a wooded ~4.8-acre Blue Ridge
## foothill homestead modeled on a classic 1910 Virginia metal-roof farmhouse layout:
## textured gravel drive, clapboard farmhouse with shutters, porch railings, rocking chairs
## & chimney smoke, timber barn & VW shop, packed trailer, fenced garden, and instanced meadow.


func _ready() -> void:
	_build_gravel_driveway_and_yard()
	_build_1910_farmhouse()
	_build_detached_timber_barn()
	_build_trailer_full_of_stuff()
	_build_produce_and_medicinal_garden()
	_build_woodshed_and_chores()
	_build_wooded_foothill_perimeter()
	_scatter_homestead_meadow_details()


func _build_gravel_driveway_and_yard() -> void:
	var gravel_mat := MaterialLibrary.make_surface("asphalt", Color(0.62, 0.59, 0.53), 0.94, 0.0, 0.65, 0.60)
	var meadow_mat := MaterialLibrary.make_surface("grass", Color(0.28, 0.50, 0.22), 0.94, 0.0, 0.22, 0.40)

	# Cleared grassy homestead yard
	MeshFactory.add_box(self, Vector3(96.0, 0.06, 98.0), Vector3(0.0, 0.01, 0.0), meadow_mat)

	# Gravel entry driveway turning off Hollow Road (Z=0) up to Farmhouse & Barn turnaround
	MeshFactory.add_box(self, Vector3(26.0, 0.09, 6.2), Vector3(28.0, 0.04, 0.0), gravel_mat)
	MeshFactory.add_box(self, Vector3(32.0, 0.09, 18.0), Vector3(6.0, 0.04, -8.0), gravel_mat)
	MeshFactory.add_box(self, Vector3(14.0, 0.09, 18.0), Vector3(16.0, 0.04, -22.0), gravel_mat)

	# Rural aluminum mailbox right at the Hollow Road turn-in!
	var mbox := MeshFactory.build_mailbox()
	mbox.position = Vector3(41.5, 0.0, 4.4)
	mbox.rotation_degrees.y = -90.0
	add_child(mbox)

	_add_sign(
		"PAPPY'S HOMESTEAD\nHOLLOW ROAD FARM (EST. 1910)",
		Vector3(41.0, 2.7, -5.8),
		90.0,
		Color(1.0, 0.92, 0.65),
		0.018
	)
	var post_mat := MaterialLibrary.make_surface("wood", Color(0.40, 0.26, 0.14), 0.90)
	MeshFactory.add_cyl(self, 0.11, 0.13, 2.6, Vector3(41.0, 1.3, -5.8), post_mat, Vector3.ZERO, "", 10)


func _build_1910_farmhouse() -> void:
	## Classic 1910 two-story white clapboard Virginia farmhouse with standing-seam metal roof,
	## dark green shutters, porch railings, wooden rocking chairs, potted plants, and hearth smoke!
	var house := Node3D.new()
	house.name = "Farmhouse1910"
	house.position = Vector3(-10.0, 0.0, -24.0)
	add_child(house)

	var clapboard_mat := MaterialLibrary.make_surface("wood", Color(0.94, 0.93, 0.88), 0.84, 0.0, 0.45, 0.35)
	var stone_mat := MaterialLibrary.make_surface("stone", Color(0.48, 0.46, 0.42), 0.92, 0.0, 0.55, 0.65)
	var metal_roof_mat := MaterialLibrary.make_surface("wood", Color(0.54, 0.59, 0.61), 0.36, 0.68, 0.80, 0.40)
	var porch_wood_mat := MaterialLibrary.make_surface("wood", Color(0.56, 0.41, 0.27), 0.85, 0.0, 0.55, 0.50)
	var trim_mat := MaterialLibrary.make_toon(Color(0.92, 0.90, 0.85), 0.72, 0.0, false)
	var shutter_mat := MaterialLibrary.make_toon(Color(0.18, 0.36, 0.24), 0.78, 0.0, true, 0.008)
	var brick_mat := MaterialLibrary.make_surface("stone", Color(0.60, 0.28, 0.20), 0.88, 0.0, 0.75, 0.60)
	var window_mat := MaterialLibrary.make_toon(Color(1.0, 0.88, 0.54), 0.16, 0.0, false, 0.0, "grain", 1.0, 0.0, 0.3, Color(1.0, 0.78, 0.36), 0.95)
	var door_mat := MaterialLibrary.make_toon(Color(0.40, 0.22, 0.12), 0.72, 0.0, true, 0.008, "wood", 3.5, 0.10)

	# Main structure collider
	var body := StaticBody3D.new()
	var col := CollisionShape3D.new()
	var bshape := BoxShape3D.new()
	bshape.size = Vector3(13.0, 8.2, 9.6)
	col.shape = bshape
	col.position = Vector3(0.0, 4.1, 0.0)
	body.add_child(col)
	house.add_child(body)

	# Stone foundation & two-story white clapboard body + corner trim boards
	MeshFactory.add_box(house, Vector3(13.2, 0.9, 9.8), Vector3(0.0, 0.45, 0.0), stone_mat)
	MeshFactory.add_box(house, Vector3(12.8, 6.4, 9.4), Vector3(0.0, 4.1, 0.0), clapboard_mat)
	for cx in [-6.38, 6.38]:
		for cz in [-4.68, 4.68]:
			MeshFactory.add_box(house, Vector3(0.24, 6.45, 0.24), Vector3(cx, 4.1, cz), trim_mat)

	# Pitched standing-seam metal roof + center front dormer + brick chimney with cozy hearth smoke!
	MeshFactory.add_box(house, Vector3(13.9, 0.30, 6.3), Vector3(0.0, 8.35, -2.2), metal_roof_mat, Vector3(32.0, 0.0, 0.0))
	MeshFactory.add_box(house, Vector3(13.9, 0.30, 6.3), Vector3(0.0, 8.35, 2.2), metal_roof_mat, Vector3(-32.0, 0.0, 0.0))
	MeshFactory.add_box(house, Vector3(3.4, 2.1, 2.8), Vector3(0.0, 8.2, 3.2), clapboard_mat)
	MeshFactory.add_box(house, Vector3(3.9, 0.24, 3.2), Vector3(0.0, 9.4, 3.2), metal_roof_mat, Vector3(-12.0, 0.0, 0.0))
	MeshFactory.add_box(house, Vector3(1.15, 3.6, 1.15), Vector3(4.6, 9.1, -1.6), brick_mat)
	MeshFactory.add_box(house, Vector3(1.38, 0.24, 1.38), Vector3(4.6, 10.95, -1.6), stone_mat)
	_add_chimney_smoke(house, Vector3(4.6, 11.2, -1.6))

	# Warm glowing farmhouse windows with classic frames, mullions, & forest-green shutters
	var win_spots: Array[Vector3] = [
		Vector3(-4.0, 2.45, 4.72), Vector3(4.0, 2.45, 4.72),
		Vector3(-4.0, 5.45, 4.72), Vector3(0.0, 5.45, 4.72), Vector3(4.0, 5.45, 4.72),
		Vector3(0.0, 8.25, 4.62),
	]
	for wp: Vector3 in win_spots:
		MeshFactory.add_box(house, Vector3(1.78, 2.18, 0.16), wp, trim_mat)
		MeshFactory.add_box(house, Vector3(1.54, 1.92, 0.20), wp, window_mat)
		MeshFactory.add_box(house, Vector3(1.56, 0.08, 0.23), wp, trim_mat)
		MeshFactory.add_box(house, Vector3(0.08, 1.94, 0.23), wp, trim_mat)
		if wp.y < 7.0:
			MeshFactory.add_box(house, Vector3(0.46, 2.04, 0.12), wp + Vector3(-1.14, 0.0, 0.02), shutter_mat)
			MeshFactory.add_box(house, Vector3(0.46, 2.04, 0.12), wp + Vector3(1.14, 0.0, 0.02), shutter_mat)

	# Panelled wooden front door + warm porch lantern light
	MeshFactory.add_box(house, Vector3(1.58, 2.55, 0.18), Vector3(0.0, 2.25, 4.72), trim_mat)
	MeshFactory.add_box(house, Vector3(1.36, 2.38, 0.22), Vector3(0.0, 2.22, 4.74), door_mat)
	var porch_light := OmniLight3D.new()
	porch_light.light_color = Color(1.0, 0.82, 0.48)
	porch_light.light_energy = 1.65
	porch_light.omni_range = 13.0
	porch_light.position = Vector3(0.0, 3.6, 6.2)
	house.add_child(porch_light)

	# Welcoming front wooden porch with turned columns, railings, steps, & rocking chairs!
	MeshFactory.add_box(house, Vector3(13.0, 0.36, 3.8), Vector3(0.0, 0.72, 6.6), porch_wood_mat)
	MeshFactory.add_box(house, Vector3(3.4, 0.22, 0.75), Vector3(0.0, 0.48, 8.75), porch_wood_mat)
	MeshFactory.add_box(house, Vector3(3.4, 0.22, 0.75), Vector3(0.0, 0.22, 9.35), porch_wood_mat)
	MeshFactory.add_box(house, Vector3(13.5, 0.22, 4.3), Vector3(0.0, 4.18, 6.7), metal_roof_mat, Vector3(-12.0, 0.0, 0.0))
	for px in [-6.0, -2.2, 2.2, 6.0]:
		MeshFactory.add_cyl(house, 0.11, 0.13, 3.25, Vector3(px, 2.45, 8.3), trim_mat, Vector3.ZERO, "", 12)
	# Porch handrails on left & right bays
	for rx in [-4.1, 4.1]:
		MeshFactory.add_box(house, Vector3(3.8, 0.10, 0.10), Vector3(rx, 1.65, 8.3), trim_mat)
		MeshFactory.add_box(house, Vector3(3.8, 0.08, 0.08), Vector3(rx, 1.05, 8.3), trim_mat)
		for b in range(-3, 4):
			MeshFactory.add_box(house, Vector3(0.06, 0.62, 0.06), Vector3(rx + float(b) * 0.50, 1.35, 8.3), trim_mat)

	# Pair of cozy Appalachian wooden rocking chairs on the front porch!
	var chair1 := MeshFactory.build_rocking_chair()
	chair1.position = Vector3(-4.2, 0.90, 6.6)
	chair1.rotation_degrees.y = 18.0
	house.add_child(chair1)
	var chair2 := MeshFactory.build_rocking_chair()
	chair2.position = Vector3(4.2, 0.90, 6.6)
	chair2.rotation_degrees.y = -22.0
	house.add_child(chair2)

	# Porch Rest / Advance Day Station
	var rest_spot := ChoreStation.new()
	rest_spot.chore_id = "farmhouse_rest"
	rest_spot.chore_title = "Rest on Farmhouse Porch"
	rest_spot.is_farmhouse_rest_spot = true
	rest_spot.position = Vector3(0.0, 0.1, 10.6)
	house.add_child(rest_spot)

	# Daily Chore: Sweep Front Porch
	var sweep := ChoreStation.new()
	sweep.chore_id = "sweep_porch"
	sweep.chore_title = "Sweep Farmhouse Porch"
	sweep.reward_points = 20
	sweep.reward_cash = 15
	sweep.position = Vector3(-5.8, 0.1, 10.2)
	house.add_child(sweep)


func _add_chimney_smoke(parent: Node3D, pos: Vector3) -> void:
	var smoke := GPUParticles3D.new()
	smoke.name = "ChimneySmoke"
	smoke.amount = 14
	smoke.lifetime = 3.2
	smoke.position = pos
	var proc := ParticleProcessMaterial.new()
	proc.direction = Vector3(0.18, 1.0, 0.08)
	proc.spread = 14.0
	proc.initial_velocity_min = 0.85
	proc.initial_velocity_max = 1.45
	proc.gravity = Vector3(0.15, 0.12, 0.0)
	proc.scale_min = 0.6
	proc.scale_max = 2.2
	smoke.process_material = proc
	var puff := SphereMesh.new()
	puff.radius = 0.24
	puff.height = 0.48
	puff.radial_segments = 8
	puff.rings = 5
	var pmat := StandardMaterial3D.new()
	pmat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	pmat.albedo_color = Color(0.92, 0.92, 0.94, 0.28)
	pmat.roughness = 0.95
	puff.material = pmat
	smoke.draw_pass_1 = puff
	parent.add_child(smoke)


func _build_detached_timber_barn() -> void:
	## Weathered timber barn & detached air-cooled VW workshop set back to the right of the farmhouse.
	var barn := Node3D.new()
	barn.name = "TimberBarnWorkshop"
	barn.position = Vector3(16.0, 0.0, -34.0)
	add_child(barn)

	var barn_wood_mat := MaterialLibrary.make_surface("wood", Color(0.47, 0.31, 0.19), 0.90, 0.0, 0.55, 0.65)
	var trim_mat := MaterialLibrary.make_surface("wood", Color(0.32, 0.20, 0.12), 0.90, 0.0, 0.65, 0.60)
	var metal_roof_mat := MaterialLibrary.make_surface("wood", Color(0.52, 0.48, 0.44), 0.48, 0.58, 0.75, 0.45)
	var hay_mat := MaterialLibrary.make_surface("grass", Color(0.84, 0.72, 0.30), 0.94, 0.0, 1.1, 0.60)
	var toolbox_mat := MaterialLibrary.make_toon(Color(0.82, 0.16, 0.14), 0.35, 0.55, true, 0.008)
	var tire_mat := MaterialLibrary.make_toon(Color(0.12, 0.12, 0.13), 0.88, 0.0, false)

	# Barn side & back walls (leaving front bay open so it feels like a real VW workshop!)
	for wall_def in [
		[Vector3(0.6, 6.2, 12.0), Vector3(-6.2, 3.1, 0.0)],
		[Vector3(0.6, 6.2, 12.0), Vector3(6.2, 3.1, 0.0)],
		[Vector3(12.8, 6.2, 0.6), Vector3(0.0, 3.1, -5.8)],
	]:
		var wb := StaticBody3D.new()
		var wc := CollisionShape3D.new()
		var ws := BoxShape3D.new()
		ws.size = wall_def[0]
		wc.shape = ws
		wc.position = wall_def[1]
		wb.add_child(wc)
		MeshFactory.add_box(wb, wall_def[0], wall_def[1], barn_wood_mat)
		barn.add_child(wb)

	# Gambrel-style sloped barn roof + open double doors swung outward with X-bracing
	MeshFactory.add_box(barn, Vector3(7.5, 0.28, 12.9), Vector3(-3.3, 7.6, 0.0), metal_roof_mat, Vector3(0.0, 0.0, 26.0))
	MeshFactory.add_box(barn, Vector3(7.5, 0.28, 12.9), Vector3(3.3, 7.6, 0.0), metal_roof_mat, Vector3(0.0, 0.0, -26.0))
	MeshFactory.add_box(barn, Vector3(12.8, 1.8, 0.5), Vector3(0.0, 5.4, 5.8), barn_wood_mat)
	MeshFactory.add_box(barn, Vector3(2.8, 4.4, 0.2), Vector3(-4.8, 2.2, 6.9), trim_mat, Vector3(0.0, -40.0, 0.0))
	MeshFactory.add_box(barn, Vector3(2.8, 4.4, 0.2), Vector3(4.8, 2.2, 6.9), trim_mat, Vector3(0.0, 40.0, 0.0))

	# Golden hay bales, VW wrenching bench, red mechanics toolbox & spare VW tires inside barn!
	MeshFactory.add_box(barn, Vector3(2.2, 1.1, 1.4), Vector3(-4.2, 0.55, -3.5), hay_mat)
	MeshFactory.add_box(barn, Vector3(2.2, 1.1, 1.4), Vector3(-4.0, 1.65, -3.6), hay_mat, Vector3(0.0, 12.0, 0.0))
	MeshFactory.add_box(barn, Vector3(3.6, 1.0, 1.25), Vector3(3.6, 0.5, -4.4), trim_mat)
	MeshFactory.add_box(barn, Vector3(0.95, 0.45, 0.48), Vector3(4.3, 1.24, -4.4), toolbox_mat)
	MeshFactory.add_torus(barn, 0.22, 0.40, Vector3(-5.2, 0.40, 1.2), tire_mat, Vector3(85.0, 12.0, 0.0))
	MeshFactory.add_torus(barn, 0.22, 0.40, Vector3(-5.1, 0.40, 2.1), tire_mat, Vector3(82.0, -8.0, 0.0))

	var barn_light := OmniLight3D.new()
	barn_light.light_color = Color(1.0, 0.84, 0.52)
	barn_light.light_energy = 1.7
	barn_light.omni_range = 14.0
	barn_light.position = Vector3(0.0, 5.2, 0.0)
	barn.add_child(barn_light)

	_add_sign("PAPPY'S BARN\n& AIR-COOLED VW SHOP", Vector3(16.0, 6.0, -27.8), 0.0, Color(1.0, 0.90, 0.58), 0.016)

	# Daily Chore: Tune the Barn VW Engine
	var tune_chore := ChoreStation.new()
	tune_chore.chore_id = "tune_barn_vw"
	tune_chore.chore_title = "Tune Air-Cooled VW Engine in Barn"
	tune_chore.reward_points = 35
	tune_chore.reward_cash = 25
	tune_chore.position = Vector3(3.2, 0.1, -1.5)
	barn.add_child(tune_chore)


func _build_trailer_full_of_stuff() -> void:
	## Long storage trailer packed with antiques & spare VW parts beside the barn!
	var trailer := JunkTrailer.new()
	trailer.name = "PappysTrailerFullOfStuff"
	trailer.position = Vector3(28.5, 0.0, -22.0)
	trailer.rotation_degrees.y = -18.0
	add_child(trailer)


func _build_produce_and_medicinal_garden() -> void:
	## Fenced sunlit garden beds growing heirloom produce & state-licensed medicinal marijuana!
	var garden := Node3D.new()
	garden.name = "HomesteadGarden"
	garden.position = Vector3(8.0, 0.0, 18.0)
	add_child(garden)

	var fence_mat := MaterialLibrary.make_surface("wood", Color(0.48, 0.34, 0.20), 0.90, 0.0, 0.8, 0.65)
	# Split-rail perimeter fence (with wide open entrance facing driveway on -Z side)
	for rail_y in [0.45, 0.95]:
		MeshFactory.add_box(garden, Vector3(22.0, 0.12, 0.12), Vector3(0.0, rail_y, 9.5), fence_mat)
		MeshFactory.add_box(garden, Vector3(0.12, 0.12, 19.0), Vector3(-11.0, rail_y, 0.0), fence_mat)
		MeshFactory.add_box(garden, Vector3(0.12, 0.12, 19.0), Vector3(11.0, rail_y, 0.0), fence_mat)
		MeshFactory.add_box(garden, Vector3(7.0, 0.12, 0.12), Vector3(-7.5, rail_y, -9.5), fence_mat)
		MeshFactory.add_box(garden, Vector3(7.0, 0.12, 0.12), Vector3(7.5, rail_y, -9.5), fence_mat)

	for fx in [-11.0, -4.0, 4.0, 11.0]:
		MeshFactory.add_cyl(garden, 0.11, 0.13, 1.38, Vector3(fx, 0.69, -9.5), fence_mat, Vector3.ZERO, "", 8)
		MeshFactory.add_cyl(garden, 0.11, 0.13, 1.38, Vector3(fx, 0.69, 9.5), fence_mat, Vector3.ZERO, "", 8)

	_add_sign(
		"PAPPY'S PRODUCE & LICENSED\nMEDICAL CANNABIS GARDEN\n(STATE PERMIT #VA-1910)",
		Vector3(8.0, 2.5, 8.2),
		180.0,
		Color(0.55, 1.0, 0.62),
		0.015
	)

	# Row 1 (West side): 3 Heirloom Produce Beds
	var produce_beds := [
		["heirloom_tomatoes", Vector3(-6.2, 0.0, -4.5), true],
		["sweet_corn", Vector3(-6.2, 0.0, 0.5), false],
		["giant_pumpkins", Vector3(-6.2, 0.0, 5.5), false],
	]
	for b in produce_beds:
		var plot := CropPlot.new()
		plot.crop_id = b[0]
		plot.position = b[1]
		plot.start_mature = b[2]
		garden.add_child(plot)

	# Row 2 (East side): 3 Legal Medicinal Marijuana Raised Beds
	var med_beds := [
		["blue_ridge_relief", Vector3(5.8, 0.0, -4.5), true],
		["patina_kush", Vector3(5.8, 0.0, 0.5), false],
		["mellow_maplewood_cbd", Vector3(5.8, 0.0, 5.5), false],
	]
	for b in med_beds:
		var plot := CropPlot.new()
		plot.crop_id = b[0]
		plot.position = b[1]
		plot.start_mature = b[2]
		garden.add_child(plot)

	# Daily Chore: Vintage Cast-Iron Hand Well Pump (waters ALL 6 beds at once!)
	var pump_mat := MaterialLibrary.make_toon(Color(0.20, 0.46, 0.34), 0.45, 0.58, true, 0.009)
	MeshFactory.add_cyl(garden, 0.18, 0.28, 1.15, Vector3(0.0, 0.58, -6.5), pump_mat, Vector3.ZERO, "", 16)
	MeshFactory.add_cyl(garden, 0.06, 0.06, 0.45, Vector3(0.0, 0.85, -6.22), pump_mat, Vector3(68.0, 0.0, 0.0), "", 10)
	MeshFactory.add_capsule(garden, 0.035, 0.62, Vector3(0.26, 0.96, -6.5), pump_mat, Vector3(0.0, 0.0, 55.0))
	var pump_chore := ChoreStation.new()
	pump_chore.chore_id = "pump_garden_water"
	pump_chore.chore_title = "Pump Well Water (Waters All Garden Beds!)"
	pump_chore.reward_points = 30
	pump_chore.reward_cash = 10
	pump_chore.waters_all_crops = true
	pump_chore.position = Vector3(0.0, 0.05, -5.2)
	garden.add_child(pump_chore)


func _build_woodshed_and_chores() -> void:
	## Firewood chopping block & stacked split logs beside the farmhouse.
	var wood_mat := MaterialLibrary.make_surface("wood", Color(0.46, 0.28, 0.14), 0.92, 0.0, 0.85, 0.70)
	var cut_mat := MaterialLibrary.make_toon(Color(0.76, 0.62, 0.42), 0.86, 0.0, false)
	var stump_pos := Vector3(-22.0, 0.0, -14.0)
	MeshFactory.add_cyl(self, 0.42, 0.48, 0.68, stump_pos + Vector3(0.0, 0.34, 0.0), wood_mat, Vector3.ZERO, "", 14)
	MeshFactory.add_cyl(self, 0.39, 0.39, 0.03, stump_pos + Vector3(0.0, 0.69, 0.0), cut_mat, Vector3.ZERO, "", 14)
	# Stacked round firewood logs
	for row in range(3):
		for col_i in range(5 - row):
			var lx := -2.6 + float(col_i) * 0.44 + float(row) * 0.22
			var ly := 0.22 + float(row) * 0.36
			MeshFactory.add_cyl(self, 0.19, 0.20, 0.92, stump_pos + Vector3(lx, ly, -1.6), wood_mat, Vector3(90.0, 0.0, 0.0), "", 10)

	var wood_chore := ChoreStation.new()
	wood_chore.chore_id = "chop_firewood"
	wood_chore.chore_title = "Chop & Stack Firewood"
	wood_chore.reward_points = 25
	wood_chore.reward_cash = 20
	wood_chore.position = stump_pos + Vector3(1.2, 0.05, 0.6)
	add_child(wood_chore)


func _build_wooded_foothill_perimeter() -> void:
	## Dense Appalachian oak & pine forest border surrounding the ~4.8-acre homestead clearing.
	var tree_spots: Array[Vector3] = [
		Vector3(-42.0, 0.0, -40.0), Vector3(-28.0, 0.0, -44.0), Vector3(-12.0, 0.0, -45.0),
		Vector3(4.0, 0.0, -46.0), Vector3(24.0, 0.0, -46.0), Vector3(38.0, 0.0, -40.0),
		Vector3(-44.0, 0.0, -24.0), Vector3(-44.0, 0.0, -8.0), Vector3(-44.0, 0.0, 10.0),
		Vector3(-44.0, 0.0, 28.0), Vector3(-32.0, 0.0, 38.0), Vector3(-14.0, 0.0, 40.0),
		Vector3(6.0, 0.0, 40.0), Vector3(24.0, 0.0, 38.0), Vector3(38.0, 0.0, 26.0),
		Vector3(42.0, 0.0, -16.0), Vector3(42.0, 0.0, 14.0),
	]
	for i in range(tree_spots.size()):
		var tree: Node3D
		if i % 3 == 0:
			tree = MeshFactory.build_pine_tree()
		else:
			tree = MeshFactory.build_hardwood_tree(i % 4 == 1)
		tree.position = tree_spots[i]
		tree.rotation_degrees.y = float(i) * 53.0
		var s := 0.90 + float(i % 4) * 0.08
		tree.scale = Vector3(s, s, s)
		add_child(tree)


func _scatter_homestead_meadow_details() -> void:
	## Single-draw-call MultiMeshInstance3D wildflowers & grass tufts + mossy Appalachian field boulders.
	var rng := RandomNumberGenerator.new()
	rng.seed = 1910
	var rock_mat := MaterialLibrary.make_surface("stone", Color(0.42, 0.40, 0.37), 0.94, 0.0, 0.6, 0.70)
	for rp in [Vector3(-30.0, 0.4, 14.0), Vector3(-25.0, 0.35, 26.0), Vector3(32.0, 0.4, 8.0), Vector3(-34.0, 0.45, -32.0)]:
		MeshFactory.add_boulder(self, 0.95, Vector3(1.3, 0.65, 1.05), rp, rock_mat, int(absf(rp.x)))

	var flower_transforms: Array[Transform3D] = []
	for _i in range(110):
		var fx := rng.randf_range(-40.0, 38.0)
		var fz := rng.randf_range(-38.0, 36.0)
		# Keep gravel drive, house, barn, and garden clear
		if absf(fz) < 4.5 and fx > -8.0:
			continue
		if fx > -19.0 and fx < 26.0 and fz > -42.0 and fz < 2.0:
			continue
		if fx > -5.0 and fx < 22.0 and fz > 7.0 and fz < 29.0:
			continue
		var s := rng.randf_range(0.75, 1.25)
		var b := Basis(Vector3.UP, rng.randf_range(0.0, TAU)).scaled(Vector3(s, s, s))
		flower_transforms.append(Transform3D(b, Vector3(fx, 0.20 * s, fz)))

	if not flower_transforms.is_empty():
		var mm := MultiMesh.new()
		mm.transform_format = MultiMesh.TRANSFORM_3D
		var flower := SphereMesh.new()
		flower.radius = 0.14
		flower.height = 0.24
		flower.radial_segments = 7
		flower.rings = 4
		mm.mesh = flower
		mm.instance_count = flower_transforms.size()
		for i in range(flower_transforms.size()):
			mm.set_instance_transform(i, flower_transforms[i])
		var mmi := MultiMeshInstance3D.new()
		mmi.name = "HomesteadWildflowers"
		mmi.multimesh = mm
		mmi.material_override = MaterialLibrary.make_foliage(Color(0.92, 0.78, 0.24), Color(1.0, 0.92, 0.48), 0.06, 2.5, 1.2)
		mmi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		add_child(mmi)


func _add_sign(text_val: String, pos: Vector3, rot_y_deg: float, tint: Color, pixel_sz: float = 0.018) -> void:
	var lbl := Label3D.new()
	lbl.text = text_val
	lbl.font_size = 38
	lbl.pixel_size = pixel_sz
	lbl.modulate = tint
	lbl.outline_size = 9
	lbl.outline_modulate = Color(0.08, 0.08, 0.10)
	lbl.position = pos
	lbl.rotation_degrees.y = rot_y_deg
	add_child(lbl)
