extends Node3D
class_name WhisperingCavernWorld
## Builds the dedicated subterranean Cave Level ("Whispering Hollow Cavern")
## and the hidden living civilization ("Sanctuary of the Whispering Valley")
## unlocked after Pappy decodes all 4 Ancient Hieroglyphics in sequence.

signal portal_requested(destination_pos: Vector3, target_zone: String)
signal cave_vw_spawned(vw: VintageVWController)

const CAVERN_ORIGIN := Vector3(0.0, -50.0, -260.0)
const SANCTUARY_ORIGIN := Vector3(0.0, 0.0, -420.0)
const HOMESTEAD_CAVE_RETURN := Vector3(-125.0, 0.2, -55.0)
const HOMESTEAD_PORCH_RETURN := Vector3(-135.0, 0.2, -10.5)

var cavern_entry_spawn: Vector3 = CAVERN_ORIGIN + Vector3(0.0, 0.2, 36.0)
var sanctuary_entry_spawn: Vector3 = SANCTUARY_ORIGIN + Vector3(0.0, 0.2, 34.0)


func _ready() -> void:
	_build_whispering_cavern()
	_build_hidden_sanctuary()


func _build_whispering_cavern() -> void:
	var cav := Node3D.new()
	cav.name = "WhisperingHollowCavern"
	cav.position = CAVERN_ORIGIN
	add_child(cav)

	var floor_mat := MeshFactory.make_mat(Color(0.24, 0.22, 0.20), 0.96)
	var rock_mat := MeshFactory.make_mat(Color(0.20, 0.18, 0.17), 0.95)
	var river_mat := MeshFactory.make_mat(Color(0.12, 0.46, 0.62), 0.16, 0.1, Color(0.10, 0.42, 0.56), 0.65)
	var bridge_mat := MeshFactory.make_mat(Color(0.46, 0.30, 0.16), 0.90)
	var crystal_mat := MeshFactory.make_mat(Color(0.18, 0.86, 0.88), 0.15, 0.1, Color(0.18, 0.88, 0.90), 1.6)
	var stal_mat := MeshFactory.make_mat(Color(0.32, 0.28, 0.24), 0.92)

	# Solid Cavern Floor + Enclosed Limestone Walls & Ceiling (44m wide x 96m long)
	var body := StaticBody3D.new()
	for box_def in [
		[Vector3(48.0, 1.0, 100.0), Vector3(0.0, -0.5, 0.0), floor_mat],     # Floor
		[Vector3(48.0, 1.0, 100.0), Vector3(0.0, 11.5, 0.0), rock_mat],      # Ceiling
		[Vector3(2.0, 12.0, 100.0), Vector3(-23.0, 5.5, 0.0), rock_mat],     # West Wall
		[Vector3(2.0, 12.0, 100.0), Vector3(23.0, 5.5, 0.0), rock_mat],      # East Wall
		[Vector3(48.0, 12.0, 2.0), Vector3(0.0, 5.5, 49.0), rock_mat],       # South Wall
		[Vector3(48.0, 12.0, 2.0), Vector3(0.0, 5.5, -49.0), rock_mat],      # North Wall
	]:
		var col := CollisionShape3D.new()
		var bs := BoxShape3D.new()
		bs.size = box_def[0]
		col.shape = bs
		col.position = box_def[1]
		body.add_child(col)
		MeshFactory.add_box(body, box_def[0], box_def[1], box_def[2])
	cav.add_child(body)

	# Subterranean Glowing River & Timber Footbridge (Chamber 2: Z = +10)
	MeshFactory.add_box(cav, Vector3(44.0, 0.14, 7.0), Vector3(0.0, 0.04, 10.0), river_mat)
	MeshFactory.add_box(cav, Vector3(6.4, 0.26, 9.2), Vector3(0.0, 0.20, 10.0), bridge_mat)
	MeshFactory.add_box(cav, Vector3(0.18, 0.95, 9.2), Vector3(-3.0, 0.68, 10.0), bridge_mat)
	MeshFactory.add_box(cav, Vector3(0.18, 0.95, 9.2), Vector3(3.0, 0.68, 10.0), bridge_mat)

	# Twin Stalagmites flanking Chamber 3 (Z = -14) + Hanging Stalactites
	for stal_pos in [
		Vector3(-7.0, 2.8, -10.0), Vector3(7.0, 3.1, -10.0),
		Vector3(-14.0, 2.4, 24.0), Vector3(14.0, 2.6, -28.0),
	]:
		MeshFactory.add_cyl(cav, 0.18, 1.35, stal_pos.y * 2.0, stal_pos, stal_mat)
	for ceil_pos in [
		Vector3(-9.0, 9.2, 30.0), Vector3(8.5, 9.0, 16.0), Vector3(-5.0, 8.8, 0.0),
		Vector3(10.0, 9.1, -18.0), Vector3(-11.0, 8.9, -32.0), Vector3(4.0, 9.3, -40.0),
	]:
		MeshFactory.add_cyl(cav, 1.1, 0.12, 3.6, ceil_pos, stal_mat)

	# Glowing Turquoise Crystal Clusters lighting the chambers
	for cry_pos in [
		Vector3(-12.0, 0.0, 14.0), Vector3(11.0, 0.0, 7.0),
		Vector3(-13.5, 0.0, -14.0), Vector3(13.0, 0.0, -16.0),
		Vector3(-14.0, 0.0, -34.0), Vector3(12.5, 0.0, -38.0),
	]:
		MeshFactory.add_cyl(cav, 0.08, 0.42, 2.4, cry_pos + Vector3(0.0, 1.2, 0.0), crystal_mat, Vector3(8.0, 0.0, 12.0))
		MeshFactory.add_cyl(cav, 0.06, 0.34, 1.8, cry_pos + Vector3(0.65, 0.9, 0.3), crystal_mat, Vector3(-12.0, 0.0, -18.0))
		var cl := OmniLight3D.new()
		cl.light_color = Color(0.24, 0.90, 0.94)
		cl.light_energy = 1.65
		cl.omni_range = 15.0
		cl.position = cry_pos + Vector3(0.0, 2.2, 0.0)
		cav.add_child(cl)

	# Warm Cavern Amber Torchlights down the main path
	for tz in [34.0, 18.0, 2.0, -14.0, -30.0]:
		var tl := OmniLight3D.new()
		tl.light_color = Color(1.0, 0.68, 0.32)
		tl.light_energy = 1.8
		tl.omni_range = 18.0
		tl.position = Vector3(0.0, 5.2, tz)
		cav.add_child(tl)

	# 4 Sequential Ancient Hieroglyphic Stone Panels!
	var glyphs: Array[Dictionary] = [
		{"id": "glyph_1_three_peaks", "pos": Vector3(-11.0, 0.0, 32.0), "rot_y": 55.0},
		{"id": "glyph_2_water_serpent", "pos": Vector3(11.5, 0.0, 14.5), "rot_y": -55.0},
		{"id": "glyph_3_starburst_bear", "pos": Vector3(12.0, 0.0, -14.0), "rot_y": -75.0},
		{"id": "glyph_4_great_owl", "pos": Vector3(10.5, 0.0, -35.0), "rot_y": -45.0},
	]
	for g in glyphs:
		var panel := HieroglyphPanel.new()
		panel.clue_id = g["id"]
		panel.position = g["pos"]
		panel.rotation_degrees.y = float(g["rot_y"])
		cav.add_child(panel)

	# 2 Rare Underground Collectible Antiques (Zero Heat!)
	var lantern := AntiquePickup.new()
	lantern.antique_id = "brass_miners_lantern_1888"
	lantern.triggers_polite_heat_stars = 0
	lantern.position = Vector3(-9.0, 0.2, 4.0)
	cav.add_child(lantern)

	var geode := AntiquePickup.new()
	geode.antique_id = "blue_ridge_amethyst_geode"
	geode.triggers_polite_heat_stars = 0
	geode.position = Vector3(-11.0, 0.2, -16.5)
	cav.add_child(geode)

	# Legendary Dusty 1955 Oval-Window Cave VW Bug parked in the West Grotto!
	var cave_vw := VintageVWController.new()
	cave_vw.vehicle_id = "vw_bug_55_oval"
	cave_vw.body_color = Color(0.62, 0.56, 0.44) # Cavern Sand Patina
	cave_vw.top_color = Color(0.62, 0.56, 0.44)
	cave_vw.position = Vector3(-12.0, 0.2, -33.0)
	cave_vw.rotation_degrees.y = -45.0
	cav.add_child(cave_vw)
	cave_vw_spawned.emit(cave_vw)

	# Portal 1 (South Wall): Exit back up to Pappy's Homestead Hillside
	var exit_portal := CavePortal.new()
	exit_portal.portal_title = "EXIT TO PAPPY'S HOMESTEAD"
	exit_portal.prompt_verb = "Return to Homestead"
	exit_portal.destination_pos = HOMESTEAD_CAVE_RETURN
	exit_portal.target_zone = "OVERWORLD"
	exit_portal.requires_all_clues = false
	exit_portal.position = Vector3(0.0, 0.0, 44.5)
	exit_portal.portal_activated.connect(_relay_portal)
	cav.add_child(exit_portal)

	# Portal 2 (North Wall): Ancient Sun-Stone Seal Archway -> Secret Living Civilization!
	var seal_portal := CavePortal.new()
	seal_portal.portal_title = "SUN-STONE ARCHWAY TO WHISPERING VALLEY"
	seal_portal.prompt_verb = "Enter Hidden Civilization"
	seal_portal.destination_pos = sanctuary_entry_spawn
	seal_portal.target_zone = "SANCTUARY"
	seal_portal.requires_all_clues = true
	seal_portal.position = Vector3(0.0, 0.0, -45.0)
	seal_portal.portal_activated.connect(_relay_portal)
	cav.add_child(seal_portal)


func _build_hidden_sanctuary() -> void:
	## The Hidden Living Native American Civilization: "Sanctuary of the Whispering Valley"
	## A peaceful, sunlit mountain-hollow bowl ringed by cliffs, waterfall, cedar lodges,
	## heirloom corn gardens, council hearth fire, and Elder Tala!
	var sanc := Node3D.new()
	sanc.name = "WhisperingValleySanctuary"
	sanc.position = SANCTUARY_ORIGIN
	add_child(sanc)

	var meadow_mat := MeshFactory.make_mat(Color(0.24, 0.54, 0.24), 0.94)
	var cliff_mat := MeshFactory.make_mat(Color(0.36, 0.31, 0.26), 0.94)
	var water_mat := MeshFactory.make_mat(Color(0.18, 0.64, 0.78), 0.14, 0.08, Color(0.14, 0.56, 0.72), 0.45)
	var cedar_mat := MeshFactory.make_mat(Color(0.50, 0.31, 0.18), 0.88)
	var roof_mat := MeshFactory.make_mat(Color(0.38, 0.24, 0.14), 0.92)
	var turquoise_mat := MeshFactory.make_mat(Color(0.16, 0.74, 0.76), 0.40)
	var fire_mat := MeshFactory.make_mat(Color(1.0, 0.56, 0.14), 0.2, 0.0, Color(1.0, 0.52, 0.10), 2.8)

	# Sunlit Valley Floor + Towering Ring of Mountain Cliffs
	var body := StaticBody3D.new()
	for bdef in [
		[Vector3(96.0, 1.0, 96.0), Vector3(0.0, -0.5, 0.0), meadow_mat],
		[Vector3(96.0, 18.0, 4.0), Vector3(0.0, 9.0, -46.0), cliff_mat],
		[Vector3(96.0, 18.0, 4.0), Vector3(0.0, 9.0, 46.0), cliff_mat],
		[Vector3(4.0, 18.0, 96.0), Vector3(-46.0, 9.0, 0.0), cliff_mat],
		[Vector3(4.0, 18.0, 96.0), Vector3(46.0, 9.0, 0.0), cliff_mat],
	]:
		var col := CollisionShape3D.new()
		var bs := BoxShape3D.new()
		bs.size = bdef[0]
		col.shape = bs
		col.position = bdef[1]
		body.add_child(col)
		MeshFactory.add_box(body, bdef[0], bdef[1], bdef[2])
	sanc.add_child(body)

	# Cascading Mountain Waterfall & Crystal Pool on the North Cliff
	MeshFactory.add_box(sanc, Vector3(7.5, 16.0, 1.4), Vector3(0.0, 8.0, -43.5), water_mat)
	MeshFactory.add_cyl(sanc, 11.5, 11.5, 0.14, Vector3(0.0, 0.08, -32.0), water_mat)

	# Three Painted Traditional Cedar Longhouses / Lodges
	for lodge_def in [
		[Vector3(-22.0, 0.0, -10.0), 28.0],
		[Vector3(22.0, 0.0, -10.0), -28.0],
		[Vector3(-20.0, 0.0, 14.0), 65.0],
	]:
		var lodge := Node3D.new()
		lodge.position = lodge_def[0]
		lodge.rotation_degrees.y = float(lodge_def[1])
		MeshFactory.add_box(lodge, Vector3(8.5, 3.8, 12.0), Vector3(0.0, 1.9, 0.0), cedar_mat)
		MeshFactory.add_box(lodge, Vector3(8.8, 0.45, 12.2), Vector3(0.0, 2.8, 0.0), turquoise_mat)
		MeshFactory.add_cyl(lodge, 4.4, 4.6, 12.4, Vector3(0.0, 3.8, 0.0), roof_mat, Vector3(90.0, 0.0, 0.0))
		sanc.add_child(lodge)

	# Central Stone Council Hearth Fire + Elder Tala
	MeshFactory.add_cyl(sanc, 2.2, 2.5, 0.45, Vector3(0.0, 0.22, 0.0), cliff_mat)
	MeshFactory.add_cyl(sanc, 0.22, 0.85, 1.4, Vector3(0.0, 0.95, 0.0), fire_mat)
	var hearth_light := OmniLight3D.new()
	hearth_light.light_color = Color(1.0, 0.68, 0.28)
	hearth_light.light_energy = 2.6
	hearth_light.omni_range = 24.0
	hearth_light.position = Vector3(0.0, 2.8, 0.0)
	sanc.add_child(hearth_light)

	var elder := SanctuaryElder.new()
	elder.position = Vector3(0.0, 0.0, -3.6)
	sanc.add_child(elder)

	# Lush Sanctuary Pines & Autumn Oaks
	for tpos in [
		Vector3(-34.0, 0.0, -30.0), Vector3(34.0, 0.0, -30.0),
		Vector3(-36.0, 0.0, 0.0), Vector3(36.0, 0.0, 2.0),
		Vector3(-30.0, 0.0, 32.0), Vector3(30.0, 0.0, 32.0),
		Vector3(18.0, 0.0, -34.0), Vector3(-18.0, 0.0, -34.0),
	]:
		var tr := MeshFactory.build_pine_tree() if int(absf(tpos.x)) % 4 == 0 else MeshFactory.build_hardwood_tree(true)
		tr.position = tpos
		sanc.add_child(tr)

	# Welcome Banner Sign above the Valley
	var lbl := Label3D.new()
	lbl.text = "SANCTUARY OF THE WHISPERING VALLEY\nKEEPERS OF ANCIENT CRAFT"
	lbl.font_size = 42
	lbl.pixel_size = 0.022
	lbl.modulate = Color(1.0, 0.94, 0.62)
	lbl.outline_size = 10
	lbl.position = Vector3(0.0, 6.2, -16.0)
	sanc.add_child(lbl)

	# Portal back into Whispering Hollow Cavern
	var back_cav := CavePortal.new()
	back_cav.portal_title = "RETURN TO WHISPERING CAVERN"
	back_cav.prompt_verb = "Re-enter Cavern"
	back_cav.destination_pos = CAVERN_ORIGIN + Vector3(0.0, 0.2, -39.0)
	back_cav.target_zone = "CAVERN"
	back_cav.position = Vector3(-7.0, 0.0, 41.0)
	back_cav.portal_activated.connect(_relay_portal)
	sanc.add_child(back_cav)

	# Secret Mountain Trail Shortcut straight back to Pappy's 1910 Farmhouse!
	var home_portal := CavePortal.new()
	home_portal.portal_title = "SECRET RIDGE TRAIL TO PAPPY'S FARMHOUSE"
	home_portal.prompt_verb = "Take Shortcut Home"
	home_portal.destination_pos = HOMESTEAD_PORCH_RETURN
	home_portal.target_zone = "OVERWORLD"
	home_portal.position = Vector3(7.0, 0.0, 41.0)
	home_portal.portal_activated.connect(_relay_portal)
	sanc.add_child(home_portal)


func _relay_portal(dest: Vector3, zone: String) -> void:
	portal_requested.emit(dest, zone)
