extends Node3D
class_name WhisperingCavernWorld
## Builds the dedicated subterranean Cave Level ("Whispering Hollow Cavern")
## and the hidden living civilization ("Sanctuary of the Whispering Valley")
## with textured limestone boulders, flowing animated water & waterfall shaders,
## pulsing crystal clusters, cave dust motes, flickering torches, and hearth fire embers.

signal portal_requested(destination_pos: Vector3, target_zone: String)
signal cave_vw_spawned(vw: VintageVWController)

const CAVERN_ORIGIN := Vector3(0.0, -50.0, -260.0)
const SANCTUARY_ORIGIN := Vector3(0.0, 0.0, -420.0)
const HOMESTEAD_CAVE_RETURN := Vector3(-125.0, 0.2, -55.0)
const HOMESTEAD_PORCH_RETURN := Vector3(-135.0, 0.2, -10.5)

var cavern_entry_spawn: Vector3 = CAVERN_ORIGIN + Vector3(0.0, 0.2, 36.0)
var sanctuary_entry_spawn: Vector3 = SANCTUARY_ORIGIN + Vector3(0.0, 0.2, 34.0)

var _crystal_lights: Array[OmniLight3D] = []
var _torch_lights: Array[OmniLight3D] = []
var _hearth_light: OmniLight3D = null
var _hearth_flame: Node3D = null
var _anim_time: float = 0.0


func _ready() -> void:
	_build_whispering_cavern()
	_build_hidden_sanctuary()


func _process(delta: float) -> void:
	_anim_time += delta
	for i in range(_crystal_lights.size()):
		_crystal_lights[i].light_energy = 1.65 + sin(_anim_time * 2.1 + float(i) * 1.1) * 0.35
	for i in range(_torch_lights.size()):
		var f := sin(_anim_time * 9.5 + float(i) * 2.3) * 0.20 + sin(_anim_time * 16.0 + float(i)) * 0.10
		_torch_lights[i].light_energy = 1.9 + f
	if _hearth_light != null:
		_hearth_light.light_energy = 2.75 + sin(_anim_time * 8.4) * 0.32 + cos(_anim_time * 14.2) * 0.16
	if _hearth_flame != null:
		var sy := 1.0 + sin(_anim_time * 11.0) * 0.14
		var sx := 1.0 + cos(_anim_time * 9.0) * 0.08
		_hearth_flame.scale = Vector3(sx, sy, sx)


func _build_whispering_cavern() -> void:
	var cav := Node3D.new()
	cav.name = "WhisperingHollowCavern"
	cav.position = CAVERN_ORIGIN
	add_child(cav)

	var floor_mat := MaterialLibrary.make_surface("stone", Color(0.24, 0.22, 0.20), 0.96, 0.0, 0.35, 0.70)
	var rock_mat := MaterialLibrary.make_surface("stone", Color(0.20, 0.18, 0.17), 0.95, 0.0, 0.32, 0.85)
	var river_mat := MaterialLibrary.make_water(Color(0.16, 0.64, 0.78, 0.92), Color(0.06, 0.30, 0.46, 0.96), Vector2(0.32, 0.0), 0.035, 0.68)
	var bridge_mat := MaterialLibrary.make_surface("wood", Color(0.46, 0.30, 0.16), 0.88, 0.0, 0.85, 0.65)
	var crystal_mat := MaterialLibrary.make_toon(Color(0.18, 0.88, 0.90), 0.14, 0.12, true, 0.012, "grain", 3.0, 0.06, 0.55, Color(0.18, 0.90, 0.94), 1.85)
	var stal_mat := MaterialLibrary.make_surface("stone", Color(0.32, 0.28, 0.24), 0.92, 0.0, 0.55, 0.75)
	var flame_mat := MaterialLibrary.make_toon(Color(1.0, 0.72, 0.20), 0.1, 0.0, false, 0.0, "grain", 1.0, 0.0, 0.3, Color(1.0, 0.62, 0.14), 2.8)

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

	# Sculpted organic limestone boulders lining both cave walls so the cavern feels natural, never boxy!
	for i in range(10):
		var bz := -40.0 + float(i) * 9.0
		MeshFactory.add_boulder(cav, 3.8, Vector3(1.15, 1.85, 1.45), Vector3(-20.2, 3.2, bz), rock_mat, 100 + i)
		MeshFactory.add_boulder(cav, 3.8, Vector3(1.15, 1.85, 1.45), Vector3(20.2, 3.2, bz + 2.5), rock_mat, 200 + i)

	# Subterranean Glowing Flowing River & Planked Timber Footbridge with Rope Posts (Chamber 2: Z = +10)
	var river_mesh := PlaneMesh.new()
	river_mesh.size = Vector2(44.0, 7.2)
	river_mesh.subdivide_width = 24
	river_mesh.subdivide_depth = 8
	var river_mi := MeshInstance3D.new()
	river_mi.mesh = river_mesh
	river_mi.material_override = river_mat
	river_mi.position = Vector3(0.0, 0.08, 10.0)
	cav.add_child(river_mi)

	# Planked rustic wooden bridge deck & vertical handrail posts
	for p_idx in range(11):
		var pz := 5.6 + float(p_idx) * 0.88
		MeshFactory.add_box(cav, Vector3(6.2, 0.16, 0.72), Vector3(0.0, 0.24, pz), bridge_mat)
	for rx in [-2.95, 2.95]:
		MeshFactory.add_box(cav, Vector3(0.16, 0.12, 9.2), Vector3(rx, 1.12, 10.0), bridge_mat)
		for pz in [5.6, 7.8, 10.0, 12.2, 14.4]:
			MeshFactory.add_cyl(cav, 0.09, 0.11, 1.15, Vector3(rx, 0.62, pz), bridge_mat, Vector3.ZERO, "", 8)

	# Twin Stalagmites flanking Chamber 3 (Z = -14) + Hanging Stalactites
	for stal_pos in [
		Vector3(-7.0, 2.8, -10.0), Vector3(7.0, 3.1, -10.0),
		Vector3(-14.0, 2.4, 24.0), Vector3(14.0, 2.6, -28.0),
	]:
		MeshFactory.add_cyl(cav, 0.14, 1.38, stal_pos.y * 2.0, stal_pos, stal_mat, Vector3.ZERO, "", 9)
	for ceil_pos in [
		Vector3(-9.0, 9.2, 30.0), Vector3(8.5, 9.0, 16.0), Vector3(-5.0, 8.8, 0.0),
		Vector3(10.0, 9.1, -18.0), Vector3(-11.0, 8.9, -32.0), Vector3(4.0, 9.3, -40.0),
	]:
		MeshFactory.add_cyl(cav, 1.15, 0.10, 3.6, ceil_pos, stal_mat, Vector3.ZERO, "", 9)

	# Glowing Hexagonal Turquoise Crystal Clusters lighting the chambers (animated pulse!)
	for cry_pos in [
		Vector3(-12.0, 0.0, 14.0), Vector3(11.0, 0.0, 7.0),
		Vector3(-13.5, 0.0, -14.0), Vector3(13.0, 0.0, -16.0),
		Vector3(-14.0, 0.0, -34.0), Vector3(12.5, 0.0, -38.0),
	]:
		MeshFactory.add_cyl(cav, 0.05, 0.42, 2.6, cry_pos + Vector3(0.0, 1.3, 0.0), crystal_mat, Vector3(8.0, 0.0, 12.0), "", 6)
		MeshFactory.add_cyl(cav, 0.04, 0.34, 1.9, cry_pos + Vector3(0.65, 0.95, 0.3), crystal_mat, Vector3(-12.0, 0.0, -18.0), "", 6)
		MeshFactory.add_cyl(cav, 0.03, 0.28, 1.5, cry_pos + Vector3(-0.55, 0.75, -0.35), crystal_mat, Vector3(14.0, 0.0, -10.0), "", 6)
		var cl := OmniLight3D.new()
		cl.light_color = Color(0.24, 0.90, 0.94)
		cl.light_energy = 1.65
		cl.omni_range = 15.5
		cl.position = cry_pos + Vector3(0.0, 2.3, 0.0)
		cav.add_child(cl)
		_crystal_lights.append(cl)

	# Warm Cavern Amber Torch Sconces down the main path (with visible flickering flames!)
	for tz in [34.0, 18.0, 2.0, -14.0, -30.0]:
		var tx := -4.8 if int(tz) % 4 == 2 else 4.8
		MeshFactory.add_cyl(cav, 0.09, 0.14, 2.5, Vector3(tx, 1.25, tz), bridge_mat, Vector3.ZERO, "", 8)
		MeshFactory.add_sphere(cav, 0.24, Vector3(tx, 2.65, tz), flame_mat, Vector3(0.85, 1.35, 0.85), "", 10, 8)
		var tl := OmniLight3D.new()
		tl.light_color = Color(1.0, 0.68, 0.30)
		tl.light_energy = 1.9
		tl.omni_range = 19.0
		tl.position = Vector3(tx, 3.2, tz)
		cav.add_child(tl)
		_torch_lights.append(tl)

	# Floating bioluminescent subterranean dust motes
	_add_cavern_dust_motes(cav)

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


func _add_cavern_dust_motes(parent: Node3D) -> void:
	var dust := GPUParticles3D.new()
	dust.name = "CavernDustMotes"
	dust.amount = 42
	dust.lifetime = 5.5
	dust.position = Vector3(0.0, 4.5, 0.0)
	var proc := ParticleProcessMaterial.new()
	proc.emission_shape = ParticleProcessMaterial.EMISSION_SHAPE_BOX
	proc.emission_box_extents = Vector3(16.0, 3.8, 38.0)
	proc.direction = Vector3(0.0, 1.0, 0.0)
	proc.spread = 180.0
	proc.initial_velocity_min = 0.08
	proc.initial_velocity_max = 0.25
	proc.gravity = Vector3(0.0, 0.02, 0.0)
	dust.process_material = proc
	var mote := SphereMesh.new()
	mote.radius = 0.045
	mote.height = 0.09
	mote.radial_segments = 6
	mote.rings = 4
	var mmat := StandardMaterial3D.new()
	mmat.albedo_color = Color(0.55, 0.96, 0.98)
	mmat.emission_enabled = true
	mmat.emission = Color(0.40, 0.92, 0.96)
	mmat.emission_energy_multiplier = 2.0
	mote.material = mmat
	dust.draw_pass_1 = mote
	parent.add_child(dust)


func _build_hidden_sanctuary() -> void:
	## The Hidden Living Native American Civilization: "Sanctuary of the Whispering Valley"
	## A peaceful, sunlit mountain-hollow bowl ringed by sculpted cliffs, cascading animated
	## waterfall & crystal pool, cedar lodges, flickering council hearth fire with smoke, and Elder Tala!
	var sanc := Node3D.new()
	sanc.name = "WhisperingValleySanctuary"
	sanc.position = SANCTUARY_ORIGIN
	add_child(sanc)

	var meadow_mat := MaterialLibrary.make_surface("grass", Color(0.24, 0.54, 0.24), 0.94, 0.0, 0.20, 0.40)
	var cliff_mat := MaterialLibrary.make_surface("stone", Color(0.38, 0.33, 0.27), 0.94, 0.0, 0.28, 0.80)
	var waterfall_mat := MaterialLibrary.make_water(Color(0.26, 0.78, 0.88, 0.90), Color(0.10, 0.48, 0.68, 0.94), Vector2(0.0, -1.6), 0.04, 0.55)
	var pool_mat := MaterialLibrary.make_water(Color(0.20, 0.74, 0.84, 0.90), Color(0.08, 0.44, 0.62, 0.94), Vector2(0.08, 0.14), 0.028, 0.45)
	var cedar_mat := MaterialLibrary.make_surface("wood", Color(0.50, 0.31, 0.18), 0.86, 0.0, 0.65, 0.60)
	var roof_mat := MaterialLibrary.make_surface("wood", Color(0.38, 0.24, 0.14), 0.90, 0.0, 0.75, 0.65)
	var turquoise_mat := MaterialLibrary.make_toon(Color(0.16, 0.76, 0.78), 0.36, 0.15, true, 0.010)
	var fire_mat := MaterialLibrary.make_toon(Color(1.0, 0.60, 0.14), 0.12, 0.0, false, 0.0, "grain", 1.0, 0.0, 0.3, Color(1.0, 0.54, 0.10), 3.0)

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

	# Organic mountain boulders lining the cliff edges so the sanctuary feels carved into nature
	for i in range(8):
		var bx := -34.0 + float(i) * 10.0
		if absf(bx) > 6.0:
			MeshFactory.add_boulder(sanc, 5.2, Vector3(1.4, 2.2, 1.2), Vector3(bx, 5.5, -42.5), cliff_mat, 300 + i)
		MeshFactory.add_boulder(sanc, 4.8, Vector3(1.2, 2.0, 1.5), Vector3(-42.5, 5.0, bx), cliff_mat, 400 + i)
		MeshFactory.add_boulder(sanc, 4.8, Vector3(1.2, 2.0, 1.5), Vector3(42.5, 5.0, bx), cliff_mat, 500 + i)

	# Cascading Animated Mountain Waterfall, Shimmering Crystal Pool, & Mist Spray!
	var wf_plane := PlaneMesh.new()
	wf_plane.size = Vector2(7.8, 16.2)
	wf_plane.subdivide_width = 10
	wf_plane.subdivide_depth = 16
	var wf_mi := MeshInstance3D.new()
	wf_mi.mesh = wf_plane
	wf_mi.material_override = waterfall_mat
	wf_mi.position = Vector3(0.0, 8.1, -43.2)
	wf_mi.rotation_degrees.x = 90.0
	sanc.add_child(wf_mi)

	MeshFactory.add_cyl(sanc, 11.8, 11.8, 0.14, Vector3(0.0, 0.08, -32.0), pool_mat, Vector3.ZERO, "", 32)
	_add_waterfall_mist(sanc, Vector3(0.0, 0.8, -42.0))

	# Three Painted Traditional Cedar Longhouses / Lodges with doorway arches & roof beams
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
		MeshFactory.add_cyl(lodge, 4.4, 4.6, 12.6, Vector3(0.0, 3.8, 0.0), roof_mat, Vector3(90.0, 0.0, 0.0), "", 16)
		# Carved entry arch facing the hearth
		MeshFactory.add_box(lodge, Vector3(2.2, 2.7, 0.5), Vector3(0.0, 1.35, 6.05), roof_mat)
		MeshFactory.add_box(lodge, Vector3(2.6, 0.24, 0.6), Vector3(0.0, 2.75, 6.05), turquoise_mat)
		sanc.add_child(lodge)

	# Central Ring of Hearth Stones + Animated Council Fire + Rising Embers & Smoke + Elder Tala!
	for st_i in range(10):
		var sa := float(st_i) * (TAU / 10.0)
		MeshFactory.add_boulder(sanc, 0.52, Vector3(1.1, 0.72, 1.0), Vector3(cos(sa) * 2.1, 0.25, sin(sa) * 2.1), cliff_mat, 600 + st_i)
	_hearth_flame = Node3D.new()
	_hearth_flame.position = Vector3(0.0, 0.25, 0.0)
	sanc.add_child(_hearth_flame)
	MeshFactory.add_cyl(_hearth_flame, 0.14, 0.82, 1.55, Vector3(0.0, 0.78, 0.0), fire_mat, Vector3.ZERO, "", 10)
	MeshFactory.add_cyl(_hearth_flame, 0.08, 0.48, 1.15, Vector3(0.32, 0.58, 0.18), fire_mat, Vector3(10.0, 0.0, -14.0), "", 8)
	MeshFactory.add_cyl(_hearth_flame, 0.08, 0.45, 1.05, Vector3(-0.28, 0.52, -0.22), fire_mat, Vector3(-12.0, 0.0, 12.0), "", 8)
	_add_hearth_embers(sanc, Vector3(0.0, 1.2, 0.0))

	_hearth_light = OmniLight3D.new()
	_hearth_light.light_color = Color(1.0, 0.68, 0.28)
	_hearth_light.light_energy = 2.75
	_hearth_light.omni_range = 26.0
	_hearth_light.position = Vector3(0.0, 2.9, 0.0)
	sanc.add_child(_hearth_light)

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


func _add_waterfall_mist(parent: Node3D, pos: Vector3) -> void:
	var mist := GPUParticles3D.new()
	mist.amount = 24
	mist.lifetime = 2.2
	mist.position = pos
	var proc := ParticleProcessMaterial.new()
	proc.emission_shape = ParticleProcessMaterial.EMISSION_SHAPE_BOX
	proc.emission_box_extents = Vector3(3.8, 0.5, 0.8)
	proc.direction = Vector3(0.0, 0.8, 0.6)
	proc.spread = 35.0
	proc.initial_velocity_min = 0.8
	proc.initial_velocity_max = 1.9
	proc.gravity = Vector3(0.0, -0.3, 0.0)
	mist.process_material = proc
	var puff := SphereMesh.new()
	puff.radius = 0.42
	puff.height = 0.84
	puff.radial_segments = 8
	puff.rings = 5
	var pmat := StandardMaterial3D.new()
	pmat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	pmat.albedo_color = Color(0.88, 0.97, 1.0, 0.28)
	pmat.roughness = 0.9
	puff.material = pmat
	mist.draw_pass_1 = puff
	parent.add_child(mist)


func _add_hearth_embers(parent: Node3D, pos: Vector3) -> void:
	var embers := GPUParticles3D.new()
	embers.amount = 22
	embers.lifetime = 2.8
	embers.position = pos
	var proc := ParticleProcessMaterial.new()
	proc.emission_shape = ParticleProcessMaterial.EMISSION_SHAPE_SPHERE
	proc.emission_sphere_radius = 0.65
	proc.direction = Vector3(0.0, 1.0, 0.0)
	proc.spread = 22.0
	proc.initial_velocity_min = 1.1
	proc.initial_velocity_max = 2.4
	proc.gravity = Vector3(0.15, 0.2, 0.0)
	embers.process_material = proc
	var spark := SphereMesh.new()
	spark.radius = 0.05
	spark.height = 0.10
	spark.radial_segments = 6
	spark.rings = 4
	var smat := StandardMaterial3D.new()
	smat.albedo_color = Color(1.0, 0.72, 0.20)
	smat.emission_enabled = true
	smat.emission = Color(1.0, 0.56, 0.12)
	smat.emission_energy_multiplier = 3.2
	spark.material = smat
	embers.draw_pass_1 = spark
	parent.add_child(embers)


func _relay_portal(dest: Vector3, zone: String) -> void:
	portal_requested.emit(dest, zone)
