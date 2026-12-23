extends Node3D
class_name PappysHomestead
## Pappy's primary residence outside of San Patina — a wooded ~4.8-acre Blue Ridge
## foothill homestead modeled on a classic 1910 Virginia metal-roof farmhouse layout:
## gravel driveway curving off Hollow Road, two-story clapboard farmhouse with front porch,
## detached timber barn & VW workshop, overflowing storage trailer full of antiques,
## split-rail fenced produce & state-licensed medicinal marijuana garden, and daily chores.


func _ready() -> void:
	_build_gravel_driveway_and_yard()
	_build_1910_farmhouse()
	_build_detached_timber_barn()
	_build_trailer_full_of_stuff()
	_build_produce_and_medicinal_garden()
	_build_woodshed_and_chores()
	_build_wooded_foothill_perimeter()


func _build_gravel_driveway_and_yard() -> void:
	var gravel_mat := MeshFactory.make_mat(Color(0.60, 0.57, 0.51), 0.95)
	var meadow_mat := MeshFactory.make_mat(Color(0.29, 0.50, 0.22), 0.94)

	# Cleared grassy homestead yard
	MeshFactory.add_box(self, Vector3(96.0, 0.06, 98.0), Vector3(0.0, 0.01, 0.0), meadow_mat)

	# Gravel entry driveway turning off Hollow Road (Z=0) up to Farmhouse & Barn turnaround
	MeshFactory.add_box(self, Vector3(26.0, 0.09, 6.2), Vector3(28.0, 0.04, 0.0), gravel_mat)
	MeshFactory.add_box(self, Vector3(32.0, 0.09, 18.0), Vector3(6.0, 0.04, -8.0), gravel_mat)
	MeshFactory.add_box(self, Vector3(14.0, 0.09, 18.0), Vector3(16.0, 0.04, -22.0), gravel_mat)

	_add_sign(
		"PAPPY'S HOMESTEAD\nHOLLOW ROAD FARM (EST. 1910)",
		Vector3(41.0, 2.6, -5.8),
		90.0,
		Color(1.0, 0.92, 0.65),
		0.018
	)
	var post_mat := MeshFactory.make_mat(Color(0.40, 0.26, 0.14), 0.90)
	MeshFactory.add_box(self, Vector3(0.20, 2.5, 0.20), Vector3(41.0, 1.25, -5.8), post_mat)


func _build_1910_farmhouse() -> void:
	## Classic 1910 two-story white clapboard Virginia farmhouse with standing-seam metal roof
	## and welcoming front porch overlooking the gravel drive and garden.
	var house := Node3D.new()
	house.name = "Farmhouse1910"
	house.position = Vector3(-10.0, 0.0, -24.0)
	add_child(house)

	var clapboard_mat := MeshFactory.make_mat(Color(0.93, 0.92, 0.87), 0.84)
	var stone_mat := MeshFactory.make_mat(Color(0.46, 0.44, 0.41), 0.92)
	var metal_roof_mat := MeshFactory.make_mat(Color(0.54, 0.58, 0.60), 0.42, 0.65)
	var porch_wood_mat := MeshFactory.make_mat(Color(0.56, 0.42, 0.28), 0.86)
	var trim_mat := MeshFactory.make_mat(Color(0.86, 0.84, 0.78), 0.78)
	var brick_mat := MeshFactory.make_mat(Color(0.58, 0.28, 0.20), 0.88)
	var window_mat := MeshFactory.make_mat(Color(1.0, 0.86, 0.52), 0.18, 0.0, Color(1.0, 0.78, 0.36), 0.85)
	var door_mat := MeshFactory.make_mat(Color(0.38, 0.22, 0.12), 0.75)

	# Main structure collider
	var body := StaticBody3D.new()
	var col := CollisionShape3D.new()
	var bshape := BoxShape3D.new()
	bshape.size = Vector3(13.0, 8.2, 9.6)
	col.shape = bshape
	col.position = Vector3(0.0, 4.1, 0.0)
	body.add_child(col)
	house.add_child(body)

	# Stone foundation & two-story white clapboard body
	MeshFactory.add_box(house, Vector3(13.2, 0.9, 9.8), Vector3(0.0, 0.45, 0.0), stone_mat)
	MeshFactory.add_box(house, Vector3(12.8, 6.4, 9.4), Vector3(0.0, 4.1, 0.0), clapboard_mat)

	# Pitched standing-seam metal roof + center front dormer + brick chimney
	MeshFactory.add_box(house, Vector3(13.8, 0.32, 6.2), Vector3(0.0, 8.3, -2.2), metal_roof_mat, Vector3(32.0, 0.0, 0.0))
	MeshFactory.add_box(house, Vector3(13.8, 0.32, 6.2), Vector3(0.0, 8.3, 2.2), metal_roof_mat, Vector3(-32.0, 0.0, 0.0))
	MeshFactory.add_box(house, Vector3(3.4, 2.0, 2.8), Vector3(0.0, 8.2, 3.2), clapboard_mat)
	MeshFactory.add_box(house, Vector3(1.1, 3.4, 1.1), Vector3(4.6, 9.0, -1.6), brick_mat)

	# Warm glowing farmhouse windows & front door (facing +Z toward driveway & garden)
	for wx in [-4.0, 4.0]:
		MeshFactory.add_box(house, Vector3(1.6, 2.0, 0.16), Vector3(wx, 2.4, 4.72), window_mat)
		MeshFactory.add_box(house, Vector3(1.6, 2.0, 0.16), Vector3(wx, 5.4, 4.72), window_mat)
	MeshFactory.add_box(house, Vector3(1.6, 2.0, 0.16), Vector3(0.0, 5.4, 4.72), window_mat)
	MeshFactory.add_box(house, Vector3(1.4, 2.4, 0.18), Vector3(0.0, 2.2, 4.72), door_mat)

	# Welcoming front wooden porch with posts, steps, & metal porch awning
	MeshFactory.add_box(house, Vector3(13.0, 0.36, 3.8), Vector3(0.0, 0.72, 6.6), porch_wood_mat)
	MeshFactory.add_box(house, Vector3(3.2, 0.36, 1.2), Vector3(0.0, 0.36, 8.9), porch_wood_mat)
	MeshFactory.add_box(house, Vector3(13.4, 0.24, 4.2), Vector3(0.0, 4.15, 6.7), metal_roof_mat, Vector3(-12.0, 0.0, 0.0))
	for px in [-6.0, -2.2, 2.2, 6.0]:
		MeshFactory.add_box(house, Vector3(0.24, 3.2, 0.24), Vector3(px, 2.4, 8.3), trim_mat)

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


func _build_detached_timber_barn() -> void:
	## Weathered timber barn & detached air-cooled VW workshop set back to the right of the farmhouse.
	var barn := Node3D.new()
	barn.name = "TimberBarnWorkshop"
	barn.position = Vector3(16.0, 0.0, -34.0)
	add_child(barn)

	var barn_wood_mat := MeshFactory.make_mat(Color(0.46, 0.31, 0.19), 0.90)
	var trim_mat := MeshFactory.make_mat(Color(0.32, 0.20, 0.12), 0.92)
	var metal_roof_mat := MeshFactory.make_mat(Color(0.52, 0.48, 0.44), 0.55, 0.55)
	var hay_mat := MeshFactory.make_mat(Color(0.84, 0.72, 0.30), 0.95)

	# Barn side & back walls (leaving front bay open so it feels like a real workshop!)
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

	# Gambrel-style sloped barn roof + open double doors swung outward
	MeshFactory.add_box(barn, Vector3(7.4, 0.30, 12.8), Vector3(-3.3, 7.6, 0.0), metal_roof_mat, Vector3(0.0, 0.0, 26.0))
	MeshFactory.add_box(barn, Vector3(7.4, 0.30, 12.8), Vector3(3.3, 7.6, 0.0), metal_roof_mat, Vector3(0.0, 0.0, -26.0))
	MeshFactory.add_box(barn, Vector3(12.8, 1.8, 0.5), Vector3(0.0, 5.4, 5.8), barn_wood_mat)
	MeshFactory.add_box(barn, Vector3(2.8, 4.4, 0.2), Vector3(-4.8, 2.2, 6.9), trim_mat, Vector3(0.0, -40.0, 0.0))
	MeshFactory.add_box(barn, Vector3(2.8, 4.4, 0.2), Vector3(4.8, 2.2, 6.9), trim_mat, Vector3(0.0, 40.0, 0.0))

	# Golden hay bales & VW wrenching bench inside barn
	MeshFactory.add_box(barn, Vector3(2.2, 1.1, 1.4), Vector3(-4.2, 0.55, -3.5), hay_mat)
	MeshFactory.add_box(barn, Vector3(2.2, 1.1, 1.4), Vector3(-4.0, 1.65, -3.6), hay_mat, Vector3(0.0, 12.0, 0.0))
	MeshFactory.add_box(barn, Vector3(3.4, 1.0, 1.2), Vector3(3.6, 0.5, -4.4), trim_mat)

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

	var fence_mat := MeshFactory.make_mat(Color(0.48, 0.34, 0.20), 0.90)
	# Split-rail perimeter fence (with wide open entrance facing driveway on -Z side)
	for rail_y in [0.45, 0.95]:
		MeshFactory.add_box(garden, Vector3(22.0, 0.12, 0.12), Vector3(0.0, rail_y, 9.5), fence_mat)
		MeshFactory.add_box(garden, Vector3(0.12, 0.12, 19.0), Vector3(-11.0, rail_y, 0.0), fence_mat)
		MeshFactory.add_box(garden, Vector3(0.12, 0.12, 19.0), Vector3(11.0, rail_y, 0.0), fence_mat)
		MeshFactory.add_box(garden, Vector3(7.0, 0.12, 0.12), Vector3(-7.5, rail_y, -9.5), fence_mat)
		MeshFactory.add_box(garden, Vector3(7.0, 0.12, 0.12), Vector3(7.5, rail_y, -9.5), fence_mat)

	for fx in [-11.0, -4.0, 4.0, 11.0]:
		MeshFactory.add_box(garden, Vector3(0.22, 1.35, 0.22), Vector3(fx, 0.68, -9.5), fence_mat)
		MeshFactory.add_box(garden, Vector3(0.22, 1.35, 0.22), Vector3(fx, 0.68, 9.5), fence_mat)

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

	# Daily Chore: Pump Well Water (waters ALL 6 beds at once + awards 30 Homestead Points!)
	var pump_mat := MeshFactory.make_mat(Color(0.22, 0.44, 0.34), 0.60, 0.5)
	MeshFactory.add_cyl(garden, 0.22, 0.28, 1.1, Vector3(0.0, 0.55, -6.5), pump_mat)
	var pump_chore := ChoreStation.new()
	pump_chore.chore_id = "pump_garden_water"
	pump_chore.chore_title = "Pump Well Water (Waters All Garden Beds!)"
	pump_chore.reward_points = 30
	pump_chore.reward_cash = 10
	pump_chore.waters_all_crops = true
	pump_chore.position = Vector3(0.0, 0.05, -5.2)
	garden.add_child(pump_chore)


func _build_woodshed_and_chores() -> void:
	## Firewood chopping block & stacked logs beside the farmhouse.
	var wood_mat := MeshFactory.make_mat(Color(0.46, 0.28, 0.14), 0.92)
	var stump_pos := Vector3(-22.0, 0.0, -14.0)
	MeshFactory.add_cyl(self, 0.42, 0.46, 0.68, stump_pos + Vector3(0.0, 0.34, 0.0), wood_mat)
	MeshFactory.add_box(self, Vector3(3.0, 1.1, 0.9), stump_pos + Vector3(-1.8, 0.55, -1.6), wood_mat)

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
		add_child(tree)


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
