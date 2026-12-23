extends Node3D
class_name JunkTrailer
## Pappy's long utility/storage trailer parked by the barn, jam-packed with
## antique furniture, vintage brass lamps, wooden crates, and spare VW Bug parts.
## Pappy can rummage through it once per day for surprise treasures & Homestead Points!

const SURPRISE_FINDS: Array[Dictionary] = [
	{
		"type": "antique",
		"antique_id": "cream_leather_lockbox_1952",
		"title": "DUG UP A FORGOTTEN LOCKBOX!",
		"desc": "Found a 1952 Cream Leather Collector's Lockbox buried behind three vintage VW hubcaps! Added to your Shop Inventory!",
	},
	{
		"type": "points_cash",
		"points": 45,
		"cash": 90,
		"title": "SPARE AIR-COOLED VW PARTS!",
		"desc": "Unearthed an original 1965 VW chrome roof-rack bracket and $90 in vintage silver dimes (+45 Homestead Pts)!",
	},
	{
		"type": "antique",
		"antique_id": "tiffany_dragonfly_lamp_1912",
		"title": "TRAILER TREASURE DISCOVERY!",
		"desc": "Wrapped in an old moving blanket—a genuine Tiffany Dragonfly Table Lamp! Sent straight to Pappy's Shop Inventory!",
	},
	{
		"type": "points_cash",
		"points": 55,
		"cash": 125,
		"title": "BOX OF MID-CENTURY CURIOSITIES!",
		"desc": "Sorted a crate of vintage brass clock gears & VW Bus emblems (+$125 & +55 Homestead Pts)!",
	},
]

var _find_idx: int = 0
var _label: Label3D


func _ready() -> void:
	add_to_group("junk_trailers")
	_build_packed_trailer_mesh()
	HomesteadManager.homestead_changed.connect(_refresh_label)
	_refresh_label()


func _build_packed_trailer_mesh() -> void:
	var steel_mat := MaterialLibrary.make_toon(Color(0.32, 0.34, 0.36), 0.62, 0.55, true, 0.009)
	var wood_mat := MaterialLibrary.make_surface("wood", Color(0.52, 0.36, 0.20), 0.88, 0.0, 0.85, 0.65)
	var crate_mat := MaterialLibrary.make_surface("wood", Color(0.68, 0.52, 0.32), 0.88, 0.0, 0.95, 0.55)
	var tire_mat := MaterialLibrary.make_toon(Color(0.11, 0.11, 0.12), 0.90, 0.0, true, 0.008)
	var tarp_mat := MaterialLibrary.make_toon(Color(0.20, 0.44, 0.66), 0.84, 0.0, true, 0.010, "fabric", 4.5, 0.08)
	var chrome_mat := MaterialLibrary.make_toon(Color(0.88, 0.90, 0.92), 0.16, 0.90, false)

	# Static collider so vehicles bump around the trailer
	var body := StaticBody3D.new()
	var col := CollisionShape3D.new()
	var bshape := BoxShape3D.new()
	bshape.size = Vector3(2.8, 2.2, 6.2)
	col.shape = bshape
	col.position = Vector3(0.0, 1.1, 0.0)
	body.add_child(col)
	add_child(body)

	# Long tandem-axle utility trailer frame, tongue, & wooden slatted sides
	MeshFactory.add_box(self, Vector3(2.55, 0.20, 5.4), Vector3(0.0, 0.62, 0.0), steel_mat)
	MeshFactory.add_box(self, Vector3(0.22, 0.14, 1.6), Vector3(0.0, 0.58, -3.4), steel_mat)
	MeshFactory.add_box(self, Vector3(0.12, 0.86, 5.4), Vector3(-1.22, 1.12, 0.0), wood_mat)
	MeshFactory.add_box(self, Vector3(0.12, 0.86, 5.4), Vector3(1.22, 1.12, 0.0), wood_mat)
	MeshFactory.add_box(self, Vector3(2.55, 0.86, 0.12), Vector3(0.0, 1.12, 2.66), wood_mat)
	MeshFactory.add_box(self, Vector3(2.55, 0.86, 0.12), Vector3(0.0, 1.12, -2.66), wood_mat)

	# Tandem trailer wheels with torus treads & chrome hubs
	for x_w in [-1.32, 1.32]:
		for z_w in [-0.55, 0.55]:
			MeshFactory.add_torus(self, 0.18, 0.36, Vector3(x_w, 0.36, z_w), tire_mat, Vector3(0.0, 0.0, 90.0))
			MeshFactory.add_cyl(self, 0.18, 0.18, 0.24, Vector3(x_w, 0.36, z_w), chrome_mat, Vector3(0.0, 0.0, 90.0), "", 16)

	# Overflowing pile of antique stuff, crates, lamps, draped blue tarp, and spare VW parts!
	MeshFactory.add_box(self, Vector3(1.1, 0.95, 1.2), Vector3(-0.45, 1.18, -1.5), crate_mat, Vector3(0.0, 8.0, 0.0))
	MeshFactory.add_box(self, Vector3(0.95, 1.15, 1.1), Vector3(0.50, 1.28, -0.8), wood_mat, Vector3(0.0, -12.0, 4.0))
	MeshFactory.add_sphere(self, 0.88, Vector3(0.0, 1.15, 0.95), tarp_mat, Vector3(1.08, 0.70, 1.15), "", 14, 10)
	MeshFactory.add_torus(self, 0.18, 0.36, Vector3(0.75, 1.55, 1.8), tire_mat, Vector3(20.0, 0.0, 75.0))
	MeshFactory.add_sphere(self, 0.24, Vector3(-0.75, 1.65, 1.9), chrome_mat, Vector3(1.0, 1.0, 0.28))

	# Iconic visible antiques peeking right out of the trailer!
	var lamp := MeshFactory.build_antique_mesh("tiffany_dragonfly_lamp_1912")
	lamp.position = Vector3(-0.55, 1.66, -1.45)
	add_child(lamp)
	var clock := MeshFactory.build_antique_mesh("atomic_starburst_clock_1958")
	clock.scale = Vector3(0.85, 0.85, 0.85)
	clock.position = Vector3(0.55, 1.55, -0.5)
	clock.rotation_degrees = Vector3(0.0, 35.0, 12.0)
	add_child(clock)

	_label = Label3D.new()
	_label.font_size = 30
	_label.pixel_size = 0.013
	_label.outline_size = 9
	_label.position = Vector3(0.0, 2.85, 0.0)
	_label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	add_child(_label)


func get_display_prompt() -> String:
	if HomesteadManager.trailer_rummaged_today:
		return "Pappy's Packed Trailer — Already Rummaged Today (Rest on Porch to Restock)"
	return "[E] Rummage Pappy's Trailer Full of Stuff (Daily Surprise Find!)"


func interact() -> void:
	if HomesteadManager.trailer_rummaged_today:
		GameManager.show_toast("Trailer Already Searched Today", "Rest on the Farmhouse Porch for tomorrow's hidden treasures!")
		return
	HomesteadManager.trailer_rummaged_today = true
	var find: Dictionary = SURPRISE_FINDS[_find_idx % SURPRISE_FINDS.size()]
	_find_idx += 1

	if find["type"] == "antique":
		EconomyManager.acquire_antique(find["antique_id"], 0, 0.90)
		HomesteadManager.homestead_points += 25
	else:
		HomesteadManager.homestead_points += int(find["points"])
		EconomyManager.cash_balance += int(find["cash"])
		EconomyManager.balance_changed.emit(EconomyManager.cash_balance)

	SoundFX.play_cash_register()
	HomesteadManager.homestead_changed.emit()
	GameManager.show_toast(find["title"], find["desc"])
	_refresh_label()


func _refresh_label() -> void:
	if _label == null:
		return
	if HomesteadManager.trailer_rummaged_today:
		_label.text = "TRAILER FULL OF STUFF\n(Checked Today)"
		_label.modulate = Color(0.72, 0.74, 0.76)
	else:
		_label.text = "📦 TRAILER FULL OF STUFF\nRummage for Treasures [E]"
		_label.modulate = Color(1.0, 0.88, 0.34)
