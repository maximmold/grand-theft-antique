extends RefCounted
class_name MeshFactory
## Procedural stylized 3D mesh builders for Pappy, vintage air-cooled VW Bugs & Buses,
## HOA security golf carts, collectible antiques, palm trees, and San Patina buildings.


static func make_mat(color: Color, roughness: float = 0.72, metallic: float = 0.0, emission: Color = Color.BLACK, emission_energy: float = 0.0) -> StandardMaterial3D:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = color
	mat.roughness = roughness
	mat.metallic = metallic
	if emission_energy > 0.0:
		mat.emission_enabled = true
		mat.emission = emission
		mat.emission_energy_multiplier = emission_energy
	return mat


static func add_box(parent: Node3D, size: Vector3, pos: Vector3, mat: Material, rot_deg: Vector3 = Vector3.ZERO, node_name: String = "") -> MeshInstance3D:
	var mi := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = size
	mi.mesh = mesh
	mi.material_override = mat
	mi.position = pos
	mi.rotation_degrees = rot_deg
	if not node_name.is_empty():
		mi.name = node_name
	parent.add_child(mi)
	return mi


static func add_cyl(parent: Node3D, radius_top: float, radius_bottom: float, height: float, pos: Vector3, mat: Material, rot_deg: Vector3 = Vector3.ZERO, node_name: String = "") -> MeshInstance3D:
	var mi := MeshInstance3D.new()
	var mesh := CylinderMesh.new()
	mesh.top_radius = radius_top
	mesh.bottom_radius = radius_bottom
	mesh.height = height
	mesh.radial_segments = 16
	mi.mesh = mesh
	mi.material_override = mat
	mi.position = pos
	mi.rotation_degrees = rot_deg
	if not node_name.is_empty():
		mi.name = node_name
	parent.add_child(mi)
	return mi


static func add_sphere(parent: Node3D, radius: float, pos: Vector3, mat: Material, scale_vec: Vector3 = Vector3.ONE, node_name: String = "") -> MeshInstance3D:
	var mi := MeshInstance3D.new()
	var mesh := SphereMesh.new()
	mesh.radius = radius
	mesh.height = radius * 2.0
	mesh.radial_segments = 16
	mesh.rings = 10
	mi.mesh = mesh
	mi.material_override = mat
	mi.position = pos
	mi.scale = scale_vec
	if not node_name.is_empty():
		mi.name = node_name
	parent.add_child(mi)
	return mi


static func build_pappy_model() -> Node3D:
	## Builds Pappy: weathered mid-70s face, salt-and-pepper hair, white goatee,
	## wire-frame glasses, red-and-white Santa hat, CLEAN loose faded charcoal sweatshirt & relaxed jeans.
	var root := Node3D.new()
	root.name = "PappyVisual"

	var skin_mat := make_mat(Color(0.84, 0.67, 0.56), 0.82)
	var sweatshirt_mat := make_mat(Color(0.24, 0.26, 0.29), 0.90) # Clean, loose faded charcoal
	var jeans_mat := make_mat(Color(0.26, 0.36, 0.50), 0.88)      # Clean, relaxed faded blue jeans
	var sneaker_mat := make_mat(Color(0.88, 0.87, 0.83), 0.78)
	var salt_pepper_mat := make_mat(Color(0.38, 0.38, 0.40), 0.85)
	var white_beard_mat := make_mat(Color(0.93, 0.93, 0.91), 0.85)
	var santa_red_mat := make_mat(Color(0.82, 0.13, 0.16), 0.75)
	var santa_trim_mat := make_mat(Color(0.97, 0.96, 0.94), 0.92)
	var wire_glasses_mat := make_mat(Color(0.75, 0.75, 0.78), 0.25, 0.85)
	var lens_mat := make_mat(Color(0.85, 0.92, 0.98), 0.12, 0.1)

	# Loose relaxed legs & sneakers
	add_box(root, Vector3(0.24, 0.76, 0.26), Vector3(-0.16, 0.44, 0.0), jeans_mat, Vector3.ZERO, "LeftLeg")
	add_box(root, Vector3(0.24, 0.76, 0.26), Vector3(0.16, 0.44, 0.0), jeans_mat, Vector3.ZERO, "RightLeg")
	add_box(root, Vector3(0.22, 0.12, 0.34), Vector3(-0.16, 0.06, -0.04), sneaker_mat)
	add_box(root, Vector3(0.22, 0.12, 0.34), Vector3(0.16, 0.06, -0.04), sneaker_mat)

	# Clean, oversized, loose-fitting charcoal crewneck sweatshirt torso & sleeves
	add_box(root, Vector3(0.64, 0.68, 0.42), Vector3(0.0, 1.14, 0.0), sweatshirt_mat, Vector3.ZERO, "Torso")
	add_box(root, Vector3(0.20, 0.56, 0.22), Vector3(-0.42, 1.12, 0.0), sweatshirt_mat, Vector3(0.0, 0.0, 6.0), "LeftArm")
	add_box(root, Vector3(0.20, 0.56, 0.22), Vector3(0.42, 1.12, 0.0), sweatshirt_mat, Vector3(0.0, 0.0, -6.0), "RightArm")
	add_sphere(root, 0.08, Vector3(-0.45, 0.80, 0.0), skin_mat)
	add_sphere(root, 0.08, Vector3(0.45, 0.80, 0.0), skin_mat)

	# Head, salt-and-pepper hair curls, white goatee, wire-frame glasses, Santa hat
	var head := Node3D.new()
	head.name = "Head"
	head.position = Vector3(0.0, 1.66, 0.0)
	root.add_child(head)

	add_sphere(head, 0.20, Vector3.ZERO, skin_mat, Vector3(0.95, 1.05, 1.0))
	# Salt-and-pepper hair tufts around sides and back
	add_box(head, Vector3(0.42, 0.14, 0.26), Vector3(0.0, 0.02, 0.07), salt_pepper_mat)
	# White mustache & goatee (facing -Z forward)
	add_box(head, Vector3(0.16, 0.05, 0.07), Vector3(0.0, -0.04, -0.19), white_beard_mat)
	add_box(head, Vector3(0.13, 0.12, 0.08), Vector3(0.0, -0.12, -0.18), white_beard_mat)
	# Wire-frame glasses
	add_box(head, Vector3(0.09, 0.06, 0.02), Vector3(-0.07, 0.04, -0.20), lens_mat)
	add_box(head, Vector3(0.09, 0.06, 0.02), Vector3(0.07, 0.04, -0.20), lens_mat)
	add_box(head, Vector3(0.22, 0.015, 0.015), Vector3(0.0, 0.05, -0.205), wire_glasses_mat)

	# Iconic red-and-white Santa hat with pom-pom
	add_cyl(head, 0.22, 0.23, 0.09, Vector3(0.0, 0.14, 0.0), santa_trim_mat)
	add_cyl(head, 0.04, 0.20, 0.30, Vector3(0.0, 0.31, 0.04), santa_red_mat, Vector3(18.0, 0.0, -10.0))
	add_sphere(head, 0.065, Vector3(0.06, 0.44, 0.12), santa_trim_mat)

	# Anchor for carried antique when walking on foot
	var carry_anchor := Node3D.new()
	carry_anchor.name = "CarryAnchor"
	carry_anchor.position = Vector3(0.0, 1.12, -0.45)
	root.add_child(carry_anchor)

	return root


static func build_vw_bus_model(body_color: Color, top_color: Color, is_samba: bool = false, is_westy: bool = false) -> Node3D:
	## Iconic 1960s-70s Volkswagen Type 2 Split-Window / Bay-Window Microbus with chrome roof rack.
	var root := Node3D.new()
	root.name = "VehicleVisual"

	var body_mat := make_mat(body_color, 0.48, 0.18)
	var top_mat := make_mat(top_color, 0.52, 0.10)
	var chrome_mat := make_mat(Color(0.88, 0.90, 0.92), 0.18, 0.90)
	var glass_mat := make_mat(Color(0.24, 0.36, 0.46), 0.12, 0.25)
	var tire_mat := make_mat(Color(0.11, 0.11, 0.12), 0.90)
	var whitewall_mat := make_mat(Color(0.95, 0.94, 0.90), 0.70)
	var headlight_mat := make_mat(Color(1.0, 0.96, 0.80), 0.15, 0.0, Color(1.0, 0.92, 0.65), 1.4)
	var taillight_mat := make_mat(Color(0.85, 0.12, 0.10), 0.25, 0.0, Color(0.9, 0.1, 0.08), 0.6)

	# Lower colored body (tagged PrimaryBodyMesh so Pay 'n' Patina can repaint it!)
	add_box(root, Vector3(2.05, 0.92, 4.50), Vector3(0.0, 0.82, 0.0), body_mat, Vector3.ZERO, "PrimaryBodyMesh")
	# Upper cream/white greenhouse cabin
	add_box(root, Vector3(1.98, 0.86, 4.38), Vector3(0.0, 1.70, 0.0), top_mat, Vector3.ZERO, "UpperCabinMesh")
	# Rounded roof cap
	add_box(root, Vector3(1.84, 0.16, 4.18), Vector3(0.0, 2.18, 0.0), top_mat)

	# Iconic Split-Window front windshield + side windows
	add_box(root, Vector3(0.82, 0.58, 0.08), Vector3(-0.46, 1.72, -2.20), glass_mat)
	add_box(root, Vector3(0.82, 0.58, 0.08), Vector3(0.46, 1.72, -2.20), glass_mat)
	add_box(root, Vector3(2.02, 0.54, 3.60), Vector3(0.0, 1.72, 0.15), glass_mat)

	# Classic VW front V-nose emblem medallion & chrome bumpers
	add_cyl(root, 0.24, 0.24, 0.06, Vector3(0.0, 0.96, -2.26), chrome_mat, Vector3(90.0, 0.0, 0.0))
	add_box(root, Vector3(2.14, 0.16, 0.16), Vector3(0.0, 0.42, -2.32), chrome_mat)
	add_box(root, Vector3(2.14, 0.16, 0.16), Vector3(0.0, 0.42, 2.32), chrome_mat)

	# Round bug-eye headlights & taillights
	add_cyl(root, 0.17, 0.17, 0.08, Vector3(-0.70, 0.88, -2.26), headlight_mat, Vector3(90.0, 0.0, 0.0))
	add_cyl(root, 0.17, 0.17, 0.08, Vector3(0.70, 0.88, -2.26), headlight_mat, Vector3(90.0, 0.0, 0.0))
	add_cyl(root, 0.11, 0.11, 0.06, Vector3(-0.78, 0.80, 2.26), taillight_mat, Vector3(90.0, 0.0, 0.0))
	add_cyl(root, 0.11, 0.11, 0.06, Vector3(0.78, 0.80, 2.26), taillight_mat, Vector3(90.0, 0.0, 0.0))

	# Optional '62 23-Window Samba skylight roof windows
	if is_samba:
		for z_off in [-1.1, -0.35, 0.4, 1.15]:
			add_box(root, Vector3(0.14, 0.12, 0.56), Vector3(-0.90, 2.15, z_off), glass_mat, Vector3(0.0, 0.0, 25.0))
			add_box(root, Vector3(0.14, 0.12, 0.56), Vector3(0.90, 2.15, z_off), glass_mat, Vector3(0.0, 0.0, -25.0))

	# Optional '74 Westy Camper pop-top roof shell
	if is_westy:
		add_box(root, Vector3(1.68, 0.24, 3.00), Vector3(0.0, 2.34, 0.10), whitewall_mat)

	# Full-length Chrome Roof Rack for strapping antiques!
	var rack_y := 2.52 if is_westy else 2.32
	add_box(root, Vector3(1.66, 0.05, 0.05), Vector3(0.0, rack_y, -1.35), chrome_mat)
	add_box(root, Vector3(1.66, 0.05, 0.05), Vector3(0.0, rack_y, 1.35), chrome_mat)
	add_box(root, Vector3(0.05, 0.05, 2.75), Vector3(-0.82, rack_y, 0.0), chrome_mat)
	add_box(root, Vector3(0.05, 0.05, 2.75), Vector3(0.82, rack_y, 0.0), chrome_mat)
	for x_post in [-0.82, 0.82]:
		for z_post in [-1.2, 0.0, 1.2]:
			add_box(root, Vector3(0.05, 0.18, 0.05), Vector3(x_post, rack_y - 0.08, z_post), chrome_mat)

	# Four vintage whitewall tires
	_add_four_wheels(root, 0.40, 0.24, 1.02, 1.38, tire_mat, whitewall_mat, chrome_mat)

	var cargo_anchor := Node3D.new()
	cargo_anchor.name = "RoofRackCargoAnchor"
	cargo_anchor.position = Vector3(0.0, rack_y + 0.04, 0.0)
	root.add_child(cargo_anchor)

	return root


static func build_vw_bug_model(body_color: Color, is_baja: bool = false) -> Node3D:
	## Iconic classic air-cooled Volkswagen Beetle (VW Bug) or raised off-road Baja Bug.
	var root := Node3D.new()
	root.name = "VehicleVisual"

	var body_mat := make_mat(body_color, 0.38, 0.22)
	var chrome_mat := make_mat(Color(0.88, 0.90, 0.92), 0.18, 0.90)
	var dark_trim_mat := make_mat(Color(0.16, 0.16, 0.18), 0.80)
	var glass_mat := make_mat(Color(0.22, 0.34, 0.44), 0.12, 0.25)
	var tire_mat := make_mat(Color(0.11, 0.11, 0.12), 0.90)
	var whitewall_mat := make_mat(Color(0.95, 0.94, 0.90), 0.70)
	var headlight_mat := make_mat(Color(1.0, 0.96, 0.80), 0.15, 0.0, Color(1.0, 0.92, 0.65), 1.4)
	var taillight_mat := make_mat(Color(0.85, 0.12, 0.10), 0.25, 0.0, Color(0.9, 0.1, 0.08), 0.6)

	var lift_y := 0.18 if is_baja else 0.0

	# Lower chassis & sloped Beetle hood/trunk
	add_box(root, Vector3(1.62, 0.56, 3.60), Vector3(0.0, 0.64 + lift_y, 0.0), body_mat, Vector3.ZERO, "PrimaryBodyMesh")
	# Curved iconic Beetle domed roof
	add_sphere(root, 0.86, Vector3(0.0, 1.05 + lift_y, 0.12), body_mat, Vector3(0.92, 0.72, 1.38), "BugRoofDome")
	# Rounded front hood slope
	add_sphere(root, 0.62, Vector3(0.0, 0.74 + lift_y, -1.25), body_mat, Vector3(1.05, 0.55, 1.15), "BugFrontHood")
	# Windshield & side glass
	add_box(root, Vector3(1.22, 0.42, 0.08), Vector3(0.0, 1.24 + lift_y, -0.68), glass_mat, Vector3(-24.0, 0.0, 0.0))
	add_box(root, Vector3(1.48, 0.38, 1.35), Vector3(0.0, 1.22 + lift_y, 0.12), glass_mat)

	# Flared VW Bug fenders & running boards
	for x_side in [-0.82, 0.82]:
		add_box(root, Vector3(0.24, 0.34, 0.96), Vector3(x_side, 0.58 + lift_y, -1.16), body_mat)
		add_box(root, Vector3(0.24, 0.34, 0.96), Vector3(x_side, 0.58 + lift_y, 1.14), body_mat)
		add_box(root, Vector3(0.20, 0.08, 1.35), Vector3(x_side, 0.36 + lift_y, 0.0), dark_trim_mat)

	# Bug-eye headlights nestled in front fenders
	add_cyl(root, 0.14, 0.14, 0.08, Vector3(-0.74, 0.72 + lift_y, -1.66), headlight_mat, Vector3(90.0, 0.0, 0.0))
	add_cyl(root, 0.14, 0.14, 0.08, Vector3(0.74, 0.72 + lift_y, -1.66), headlight_mat, Vector3(90.0, 0.0, 0.0))
	add_cyl(root, 0.09, 0.09, 0.06, Vector3(-0.72, 0.68 + lift_y, 1.72), taillight_mat, Vector3(90.0, 0.0, 0.0))
	add_cyl(root, 0.09, 0.09, 0.06, Vector3(0.72, 0.68 + lift_y, 1.72), taillight_mat, Vector3(90.0, 0.0, 0.0))

	# Bumpers (tubular Baja pushbar vs classic chrome bumpers)
	var bumper_mat := dark_trim_mat if is_baja else chrome_mat
	add_box(root, Vector3(1.76, 0.12, 0.14), Vector3(0.0, 0.42 + lift_y, -1.88), bumper_mat)
	add_box(root, Vector3(1.76, 0.12, 0.14), Vector3(0.0, 0.42 + lift_y, 1.88), bumper_mat)
	if is_baja:
		# Exposed air-cooled Baja engine cage in rear
		add_box(root, Vector3(0.86, 0.36, 0.34), Vector3(0.0, 0.64 + lift_y, 1.92), chrome_mat)

	# Compact chrome roof basket
	add_box(root, Vector3(1.06, 0.04, 1.10), Vector3(0.0, 1.66 + lift_y, 0.14), chrome_mat)

	var wheel_radius := 0.48 if is_baja else 0.36
	var wheel_width := 0.30 if is_baja else 0.21
	_add_four_wheels(root, wheel_radius, wheel_width, 0.90, 1.15, tire_mat, whitewall_mat, chrome_mat)

	var cargo_anchor := Node3D.new()
	cargo_anchor.name = "RoofRackCargoAnchor"
	cargo_anchor.position = Vector3(0.0, 1.70 + lift_y, 0.14)
	root.add_child(cargo_anchor)

	return root


static func _add_four_wheels(root: Node3D, radius: float, width: float, x_off: float, z_off: float, tire_mat: Material, whitewall_mat: Material, hub_mat: Material) -> void:
	var wheels_root := Node3D.new()
	wheels_root.name = "Wheels"
	root.add_child(wheels_root)

	var positions := [
		Vector3(-x_off, radius, -z_off),
		Vector3(x_off, radius, -z_off),
		Vector3(-x_off, radius, z_off),
		Vector3(x_off, radius, z_off),
	]
	for i in range(positions.size()):
		var wheel_pivot := Node3D.new()
		wheel_pivot.name = "Wheel_%d" % i
		wheel_pivot.position = positions[i]
		wheels_root.add_child(wheel_pivot)
		add_cyl(wheel_pivot, radius, radius, width, Vector3.ZERO, tire_mat, Vector3(0.0, 0.0, 90.0))
		add_cyl(wheel_pivot, radius * 0.68, radius * 0.68, width + 0.02, Vector3.ZERO, whitewall_mat, Vector3(0.0, 0.0, 90.0))
		add_cyl(wheel_pivot, radius * 0.36, radius * 0.36, width + 0.04, Vector3.ZERO, hub_mat, Vector3(0.0, 0.0, 90.0))


static func build_hoa_golf_cart_model() -> Node3D:
	var root := Node3D.new()
	root.name = "HOACartVisual"

	var cream_mat := make_mat(Color(0.92, 0.91, 0.84), 0.55)
	var stripe_mat := make_mat(Color(0.14, 0.28, 0.52), 0.50)
	var dark_mat := make_mat(Color(0.15, 0.15, 0.16), 0.85)
	var seat_mat := make_mat(Color(0.68, 0.60, 0.48), 0.85)
	var amber_mat := make_mat(Color(1.0, 0.68, 0.05), 0.15, 0.0, Color(1.0, 0.65, 0.05), 2.6)
	var guard_shirt_mat := make_mat(Color(0.22, 0.36, 0.58), 0.80)
	var skin_mat := make_mat(Color(0.86, 0.72, 0.60), 0.80)

	# Body & blue HOA Security stripe
	add_box(root, Vector3(1.36, 0.54, 2.45), Vector3(0.0, 0.52, 0.0), cream_mat)
	add_box(root, Vector3(1.38, 0.14, 2.47), Vector3(0.0, 0.56, 0.0), stripe_mat)
	add_box(root, Vector3(1.16, 0.24, 0.62), Vector3(0.0, 0.86, 0.15), seat_mat)

	# Canopy & pillars
	add_box(root, Vector3(1.38, 0.09, 2.10), Vector3(0.0, 1.94, 0.0), cream_mat)
	for x_p in [-0.62, 0.62]:
		for z_p in [-0.88, 0.88]:
			add_box(root, Vector3(0.06, 1.15, 0.06), Vector3(x_p, 1.36, z_p), dark_mat)

	# HOA Security Guard seated at the wheel
	add_box(root, Vector3(0.46, 0.52, 0.30), Vector3(-0.22, 1.24, 0.15), guard_shirt_mat)
	add_sphere(root, 0.16, Vector3(-0.22, 1.64, 0.15), skin_mat)
	add_cyl(root, 0.17, 0.17, 0.08, Vector3(-0.22, 1.77, 0.15), stripe_mat)

	# Spinning Amber Lightbar
	var lightbar := Node3D.new()
	lightbar.name = "AmberLightbar"
	lightbar.position = Vector3(0.0, 2.08, -0.35)
	root.add_child(lightbar)
	add_box(lightbar, Vector3(0.58, 0.14, 0.16), Vector3.ZERO, amber_mat)

	_add_four_wheels(root, 0.28, 0.18, 0.70, 0.86, dark_mat, cream_mat, dark_mat)
	return root


static func build_antique_mesh(antique_id: String) -> Node3D:
	var root := Node3D.new()
	root.name = "AntiqueMesh"

	var brass_mat := make_mat(Color(0.88, 0.72, 0.28), 0.25, 0.85, Color(0.85, 0.65, 0.18), 0.25)
	var cream_mat := make_mat(Color(0.95, 0.92, 0.82), 0.65)
	var walnut_mat := make_mat(Color(0.36, 0.20, 0.10), 0.58)
	var teal_glass_mat := make_mat(Color(0.18, 0.76, 0.74), 0.18, 0.1, Color(0.22, 0.80, 0.76), 0.55)
	var vw_blue_mat := make_mat(Color(0.12, 0.36, 0.72), 0.30, 0.2, Color(0.18, 0.48, 0.88), 0.45)

	match antique_id:
		"atomic_starburst_clock_1958":
			# Iconic 1958 Mid-Century Modern Brass Starburst Wall Clock!
			add_cyl(root, 0.28, 0.28, 0.10, Vector3(0.0, 0.55, 0.0), cream_mat, Vector3(90.0, 0.0, 0.0))
			for i in range(12):
				var angle := float(i) * (TAU / 12.0)
				var ray_len := 0.56 if i % 2 == 0 else 0.42
				var ray_color := brass_mat if i % 3 != 1 else teal_glass_mat
				var pos := Vector3(cos(angle) * (0.28 + ray_len * 0.45), 0.55 + sin(angle) * (0.28 + ray_len * 0.45), 0.0)
				add_box(root, Vector3(ray_len, 0.045, 0.045), pos, ray_color, Vector3(0.0, 0.0, rad_to_deg(angle)))
		"cream_leather_lockbox_1952":
			add_box(root, Vector3(0.62, 0.38, 0.42), Vector3(0.0, 0.22, 0.0), cream_mat)
			add_box(root, Vector3(0.14, 0.10, 0.05), Vector3(0.0, 0.26, -0.22), brass_mat)
			add_box(root, Vector3(0.24, 0.05, 0.06), Vector3(0.0, 0.44, 0.0), brass_mat)
		"tiffany_dragonfly_lamp_1912":
			add_cyl(root, 0.08, 0.18, 0.48, Vector3(0.0, 0.24, 0.0), walnut_mat)
			add_cyl(root, 0.16, 0.42, 0.30, Vector3(0.0, 0.60, 0.0), teal_glass_mat)
		"grandfather_clock_1895":
			add_box(root, Vector3(0.56, 1.55, 0.38), Vector3(0.0, 0.78, 0.0), walnut_mat)
			add_cyl(root, 0.20, 0.20, 0.06, Vector3(0.0, 1.30, -0.19), cream_mat, Vector3(90.0, 0.0, 0.0))
			add_cyl(root, 0.08, 0.08, 0.06, Vector3(0.0, 0.64, -0.19), brass_mat, Vector3(90.0, 0.0, 0.0))
		"vw_porcelain_dealership_sign_1961":
			add_cyl(root, 0.52, 0.52, 0.10, Vector3(0.0, 0.58, 0.0), vw_blue_mat, Vector3(90.0, 0.0, 0.0))
			add_cyl(root, 0.42, 0.42, 0.12, Vector3(0.0, 0.58, 0.0), cream_mat, Vector3(90.0, 0.0, 0.0))
			add_cyl(root, 0.32, 0.32, 0.13, Vector3(0.0, 0.58, 0.0), vw_blue_mat, Vector3(90.0, 0.0, 0.0))
		"brass_miners_lantern_1888":
			var flame_mat := make_mat(Color(1.0, 0.88, 0.36), 0.1, 0.0, Color(1.0, 0.78, 0.20), 2.2)
			add_cyl(root, 0.22, 0.26, 0.18, Vector3(0.0, 0.10, 0.0), brass_mat)
			add_cyl(root, 0.16, 0.16, 0.36, Vector3(0.0, 0.36, 0.0), flame_mat)
			add_cyl(root, 0.10, 0.24, 0.16, Vector3(0.0, 0.62, 0.0), brass_mat)
		"blue_ridge_amethyst_geode":
			var crystal_mat := make_mat(Color(0.54, 0.26, 0.88), 0.18, 0.15, Color(0.45, 0.22, 0.82), 1.1)
			var stone_mat := make_mat(Color(0.32, 0.30, 0.28), 0.90)
			add_sphere(root, 0.34, Vector3(0.0, 0.32, 0.0), stone_mat, Vector3(1.1, 0.85, 0.9))
			add_cyl(root, 0.04, 0.12, 0.44, Vector3(-0.10, 0.56, 0.0), crystal_mat, Vector3(0.0, 0.0, 18.0))
			add_cyl(root, 0.04, 0.13, 0.52, Vector3(0.06, 0.60, 0.05), teal_glass_mat, Vector3(-12.0, 0.0, -14.0))
			add_cyl(root, 0.03, 0.10, 0.38, Vector3(0.16, 0.50, -0.06), crystal_mat, Vector3(14.0, 0.0, -24.0))
		"ceremonial_star_tapestry":
			var cloth_mat := make_mat(Color(0.78, 0.36, 0.20), 0.86)
			add_box(root, Vector3(0.82, 0.92, 0.06), Vector3(0.0, 0.52, 0.0), cloth_mat)
			add_box(root, Vector3(0.56, 0.56, 0.08), Vector3(0.0, 0.52, 0.0), teal_glass_mat, Vector3(0.0, 0.0, 45.0))
			add_cyl(root, 0.18, 0.18, 0.09, Vector3(0.0, 0.52, 0.0), brass_mat, Vector3(90.0, 0.0, 0.0))
		_:
			add_box(root, Vector3(0.45, 0.45, 0.45), Vector3(0.0, 0.25, 0.0), brass_mat)

	return root


static func build_donut_box() -> Node3D:
	var root := Node3D.new()
	var pink_box := make_mat(Color(0.96, 0.62, 0.72), 0.75, 0.0, Color(0.95, 0.55, 0.68), 0.25)
	var donut_mat := make_mat(Color(0.76, 0.48, 0.22), 0.65)
	add_box(root, Vector3(0.62, 0.18, 0.52), Vector3(0.0, 0.10, 0.0), pink_box)
	add_cyl(root, 0.12, 0.12, 0.08, Vector3(-0.14, 0.22, 0.0), donut_mat)
	add_cyl(root, 0.12, 0.12, 0.08, Vector3(0.14, 0.22, 0.0), donut_mat)
	return root


static func build_palm_tree() -> Node3D:
	var root := Node3D.new()
	var trunk_mat := make_mat(Color(0.46, 0.34, 0.24), 0.90)
	var frond_mat := make_mat(Color(0.24, 0.52, 0.22), 0.78)
	add_cyl(root, 0.16, 0.28, 6.2, Vector3(0.0, 3.1, 0.0), trunk_mat, Vector3(3.0, 0.0, 2.0))
	for i in range(7):
		var angle := float(i) * (TAU / 7.0)
		var frond := add_box(root, Vector3(2.8, 0.10, 0.62), Vector3(cos(angle) * 1.25, 6.1, sin(angle) * 1.25), frond_mat)
		frond.rotation = Vector3(0.0, -angle, -0.32)
	return root


static func build_hardwood_tree(autumn_tint: bool = false) -> Node3D:
	## Mature Blue Ridge foothill oak/maple tree for Pappy's Homestead woodline.
	var root := Node3D.new()
	var trunk_mat := make_mat(Color(0.36, 0.25, 0.16), 0.92)
	var canopy_col := Color(0.76, 0.44, 0.16) if autumn_tint else Color(0.20, 0.46, 0.18)
	var canopy_mat := make_mat(canopy_col, 0.86)
	add_cyl(root, 0.26, 0.42, 4.6, Vector3(0.0, 2.3, 0.0), trunk_mat)
	add_sphere(root, 2.5, Vector3(0.0, 5.8, 0.0), canopy_mat, Vector3(1.15, 0.90, 1.15))
	add_sphere(root, 1.8, Vector3(1.5, 5.0, 0.9), canopy_mat)
	add_sphere(root, 1.7, Vector3(-1.4, 5.2, -0.8), canopy_mat)
	return root


static func build_pine_tree() -> Node3D:
	var root := Node3D.new()
	var trunk_mat := make_mat(Color(0.34, 0.22, 0.14), 0.92)
	var pine_mat := make_mat(Color(0.14, 0.34, 0.18), 0.88)
	add_cyl(root, 0.18, 0.30, 3.2, Vector3(0.0, 1.6, 0.0), trunk_mat)
	add_cyl(root, 0.20, 2.1, 3.2, Vector3(0.0, 3.8, 0.0), pine_mat)
	add_cyl(root, 0.14, 1.6, 2.8, Vector3(0.0, 5.8, 0.0), pine_mat)
	add_cyl(root, 0.05, 1.1, 2.2, Vector3(0.0, 7.5, 0.0), pine_mat)
	return root
