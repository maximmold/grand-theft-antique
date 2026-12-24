extends RefCounted
class_name MeshFactory
## Procedural stylized 3D mesh & rig builders for Grand Theft Antique.
## Uses smooth lofted silhouettes, lathed curves, articulated character rigs,
## comic-ink toon shaders, and multi-layered architectural & botanical details.


static func make_mat(color: Color, roughness: float = 0.72, metallic: float = 0.0, emission: Color = Color.BLACK, emission_energy: float = 0.0) -> StandardMaterial3D:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = color
	mat.roughness = roughness
	mat.metallic = metallic
	mat.rim_enabled = true
	mat.rim = 0.14
	mat.rim_tint = 0.45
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


static func add_cyl(parent: Node3D, radius_top: float, radius_bottom: float, height: float, pos: Vector3, mat: Material, rot_deg: Vector3 = Vector3.ZERO, node_name: String = "", segments: int = 22) -> MeshInstance3D:
	var mi := MeshInstance3D.new()
	var mesh := CylinderMesh.new()
	mesh.top_radius = radius_top
	mesh.bottom_radius = radius_bottom
	mesh.height = height
	mesh.radial_segments = segments
	mi.mesh = mesh
	mi.material_override = mat
	mi.position = pos
	mi.rotation_degrees = rot_deg
	if not node_name.is_empty():
		mi.name = node_name
	parent.add_child(mi)
	return mi


static func add_sphere(parent: Node3D, radius: float, pos: Vector3, mat: Material, scale_vec: Vector3 = Vector3.ONE, node_name: String = "", segments: int = 24, rings: int = 14) -> MeshInstance3D:
	var mi := MeshInstance3D.new()
	var mesh := SphereMesh.new()
	mesh.radius = radius
	mesh.height = radius * 2.0
	mesh.radial_segments = segments
	mesh.rings = rings
	mi.mesh = mesh
	mi.material_override = mat
	mi.position = pos
	mi.scale = scale_vec
	if not node_name.is_empty():
		mi.name = node_name
	parent.add_child(mi)
	return mi


static func add_capsule(parent: Node3D, radius: float, height: float, pos: Vector3, mat: Material, rot_deg: Vector3 = Vector3.ZERO, node_name: String = "") -> MeshInstance3D:
	var mi := MeshInstance3D.new()
	var mesh := CapsuleMesh.new()
	mesh.radius = radius
	mesh.height = maxf(height, radius * 2.02)
	mesh.radial_segments = 20
	mesh.rings = 8
	mi.mesh = mesh
	mi.material_override = mat
	mi.position = pos
	mi.rotation_degrees = rot_deg
	if not node_name.is_empty():
		mi.name = node_name
	parent.add_child(mi)
	return mi


static func add_torus(parent: Node3D, inner_radius: float, outer_radius: float, pos: Vector3, mat: Material, rot_deg: Vector3 = Vector3.ZERO, node_name: String = "") -> MeshInstance3D:
	var mi := MeshInstance3D.new()
	var mesh := TorusMesh.new()
	mesh.inner_radius = inner_radius
	mesh.outer_radius = outer_radius
	mesh.rings = 24
	mesh.ring_segments = 14
	mi.mesh = mesh
	mi.material_override = mat
	mi.position = pos
	mi.rotation_degrees = rot_deg
	if not node_name.is_empty():
		mi.name = node_name
	parent.add_child(mi)
	return mi


static func add_lathe(parent: Node3D, profile_ry: Array[Vector2], pos: Vector3, mat: Material, segments: int = 24, rot_deg: Vector3 = Vector3.ZERO, node_name: String = "") -> MeshInstance3D:
	## Revolves a 2D profile (x = radius, y = height, ordered bottom-to-top) around Y with smooth normals.
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	st.set_smooth_group(0)

	var ring_count := profile_ry.size()
	for r_idx in range(ring_count - 1):
		var p0 := profile_ry[r_idx]
		var p1 := profile_ry[r_idx + 1]
		var v0_uv := float(r_idx) / float(maxi(ring_count - 1, 1))
		var v1_uv := float(r_idx + 1) / float(maxi(ring_count - 1, 1))
		for s in range(segments):
			var a0 := float(s) * TAU / float(segments)
			var a1 := float(s + 1) * TAU / float(segments)
			var u0 := float(s) / float(segments)
			var u1 := float(s + 1) / float(segments)

			var b_r := Vector3(cos(a0) * p0.x, p0.y, sin(a0) * p0.x)
			var b_l := Vector3(cos(a1) * p0.x, p0.y, sin(a1) * p0.x)
			var t_r := Vector3(cos(a0) * p1.x, p1.y, sin(a0) * p1.x)
			var t_l := Vector3(cos(a1) * p1.x, p1.y, sin(a1) * p1.x)

			# Clockwise outward-facing quads
			if p1.x > 0.0005 or p0.x > 0.0005:
				st.set_uv(Vector2(u1, v1_uv))
				st.add_vertex(t_l)
				st.set_uv(Vector2(u0, v1_uv))
				st.add_vertex(t_r)
				st.set_uv(Vector2(u0, v0_uv))
				st.add_vertex(b_r)

				st.set_uv(Vector2(u1, v1_uv))
				st.add_vertex(t_l)
				st.set_uv(Vector2(u0, v0_uv))
				st.add_vertex(b_r)
				st.set_uv(Vector2(u1, v0_uv))
				st.add_vertex(b_l)

	st.generate_normals()
	var mi := MeshInstance3D.new()
	mi.mesh = st.commit()
	mi.material_override = mat
	mi.position = pos
	mi.rotation_degrees = rot_deg
	if not node_name.is_empty():
		mi.name = node_name
	parent.add_child(mi)
	return mi


static func add_extruded_x(parent: Node3D, profile_zy: Array[Vector2], half_width: float, bevel: float, pos: Vector3, mat: Material, rot_deg: Vector3 = Vector3.ZERO, node_name: String = "") -> MeshInstance3D:
	## Lofts a smooth 2D car/roof side silhouette (Vector2(z, y), going front-bottom -> hood -> roof -> rear-bottom)
	## along X with softly rounded chamfered shoulders so vehicles & props look sculpted instead of boxy.
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	st.set_smooth_group(0)

	var n := profile_zy.size()
	if n < 3:
		return add_box(parent, Vector3(half_width * 2.0, 0.5, 1.0), pos, mat, rot_deg, node_name)

	var center := Vector2.ZERO
	for pt in profile_zy:
		center += pt
	center /= float(n)

	# 4 X-slices with rounded shoulder inset at the outer faces
	var slices_x: Array[float] = [-half_width, -half_width + bevel, half_width - bevel, half_width]
	var slices_inset: Array[float] = [bevel * 0.85, 0.0, 0.0, bevel * 0.85]
	if bevel <= 0.002:
		slices_x = [-half_width, half_width]
		slices_inset = [0.0, 0.0]

	var rings: Array = []
	for s_idx in range(slices_x.size()):
		var ring: Array[Vector3] = []
		var sx: float = slices_x[s_idx]
		var inset: float = slices_inset[s_idx]
		for pt in profile_zy:
			var to_c := center - pt
			var len_c := to_c.length()
			var p_adj := pt
			if inset > 0.0 and len_c > 0.001:
				var shrink := minf(inset, len_c * 0.35)
				p_adj = pt + (to_c / len_c) * shrink
			ring.append(Vector3(sx, p_adj.y, p_adj.x))
		rings.append(ring)

	# Connect adjacent X-slices
	for s_idx in range(rings.size() - 1):
		var r0: Array = rings[s_idx]
		var r1: Array = rings[s_idx + 1]
		for i in range(n):
			var j := (i + 1) % n
			var p0: Vector3 = r0[i]
			var p1: Vector3 = r0[j]
			var q0: Vector3 = r1[i]
			var q1: Vector3 = r1[j]

			st.set_uv(Vector2(float(i) / float(n), float(s_idx) / float(rings.size())))
			st.add_vertex(p0)
			st.set_uv(Vector2(float(i) / float(n), float(s_idx + 1) / float(rings.size())))
			st.add_vertex(q0)
			st.set_uv(Vector2(float(j) / float(n), float(s_idx + 1) / float(rings.size())))
			st.add_vertex(q1)

			st.set_uv(Vector2(float(i) / float(n), float(s_idx) / float(rings.size())))
			st.add_vertex(p0)
			st.set_uv(Vector2(float(j) / float(n), float(s_idx + 1) / float(rings.size())))
			st.add_vertex(q1)
			st.set_uv(Vector2(float(j) / float(n), float(s_idx) / float(rings.size())))
			st.add_vertex(p1)

	# Left cap (-X, facing -X)
	var left_ring: Array = rings[0]
	var left_center := Vector3(slices_x[0], center.y, center.x)
	for i in range(n):
		var j := (i + 1) % n
		st.set_uv(Vector2(0.5, 0.5))
		st.add_vertex(left_center)
		st.set_uv(Vector2(0.0, float(i) / float(n)))
		st.add_vertex(left_ring[i])
		st.set_uv(Vector2(0.0, float(j) / float(n)))
		st.add_vertex(left_ring[j])

	# Right cap (+X, facing +X)
	var right_ring: Array = rings[rings.size() - 1]
	var right_center := Vector3(slices_x[slices_x.size() - 1], center.y, center.x)
	for i in range(n):
		var j := (i + 1) % n
		st.set_uv(Vector2(0.5, 0.5))
		st.add_vertex(right_center)
		st.set_uv(Vector2(1.0, float(j) / float(n)))
		st.add_vertex(right_ring[j])
		st.set_uv(Vector2(1.0, float(i) / float(n)))
		st.add_vertex(right_ring[i])

	st.generate_normals()
	var mi := MeshInstance3D.new()
	mi.mesh = st.commit()
	mi.material_override = mat
	mi.position = pos
	mi.rotation_degrees = rot_deg
	if not node_name.is_empty():
		mi.name = node_name
	parent.add_child(mi)
	return mi


static func add_boulder(parent: Node3D, radius: float, scale_vec: Vector3, pos: Vector3, mat: Material, seed_val: int = 1, node_name: String = "") -> MeshInstance3D:
	## Organic sculpted rock boulder with deterministic low-frequency surface displacement.
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	st.set_smooth_group(0)

	var lat_steps := 8
	var lon_steps := 12
	var pts: Array = []
	for la in range(lat_steps + 1):
		var phi := float(la) * PI / float(lat_steps)
		var row: Array[Vector3] = []
		for lo in range(lon_steps + 1):
			var theta := float(lo) * TAU / float(lon_steps)
			var dir := Vector3(sin(phi) * cos(theta), cos(phi), sin(phi) * sin(theta))
			var n_disp := sin(dir.x * 3.1 + float(seed_val)) * cos(dir.z * 2.7 - float(seed_val) * 0.5) * 0.18 + sin(dir.y * 4.3 + float(seed_val) * 1.7) * 0.10
			var r := radius * (1.0 + n_disp)
			var p := Vector3(dir.x * r * scale_vec.x, dir.y * r * scale_vec.y, dir.z * r * scale_vec.z)
			if p.y < -radius * scale_vec.y * 0.55:
				p.y = -radius * scale_vec.y * 0.55
			row.append(p)
		pts.append(row)

	for la in range(lat_steps):
		for lo in range(lon_steps):
			var p00: Vector3 = pts[la][lo]
			var p01: Vector3 = pts[la][lo + 1]
			var p10: Vector3 = pts[la + 1][lo]
			var p11: Vector3 = pts[la + 1][lo + 1]

			st.add_vertex(p01)
			st.add_vertex(p00)
			st.add_vertex(p10)

			st.add_vertex(p01)
			st.add_vertex(p10)
			st.add_vertex(p11)

	st.generate_normals()
	var mi := MeshInstance3D.new()
	mi.mesh = st.commit()
	mi.material_override = mat
	mi.position = pos
	if not node_name.is_empty():
		mi.name = node_name
	parent.add_child(mi)
	return mi


static func build_pappy_model(is_seated_driver: bool = false) -> Node3D:
	## Articulated stylized rig for Pappy: weathered mid-70s face with nose/ears/brows/eyes,
	## scruffy salt-and-pepper hair, layered white mustache & goatee, wire-frame glasses,
	## floppy red-and-white Santa hat with swinging pom-pom, CLEAN loose faded charcoal
	## crewneck sweatshirt & relaxed blue jeans, and classic walking sneakers.
	var root := Node3D.new()
	root.name = "PappySeatedVisual" if is_seated_driver else "PappyVisual"

	var skin_mat := MaterialLibrary.make_toon(Color(0.84, 0.66, 0.54), 0.78, 0.0, true, 0.010, "grain", 4.5, 0.075, 0.25)
	var cheek_mat := MaterialLibrary.make_toon(Color(0.82, 0.60, 0.50), 0.80, 0.0, false, 0.0, "grain", 5.0, 0.06, 0.15)
	var sweatshirt_mat := MaterialLibrary.make_toon(Color(0.24, 0.26, 0.29), 0.90, 0.0, true, 0.013, "fabric", 5.5, 0.065, 0.24)
	var sweatshirt_rib_mat := MaterialLibrary.make_toon(Color(0.20, 0.22, 0.25), 0.92, 0.0, true, 0.010, "fabric", 6.5, 0.06, 0.18)
	var jeans_mat := MaterialLibrary.make_toon(Color(0.26, 0.37, 0.52), 0.88, 0.0, true, 0.013, "fabric", 5.0, 0.075, 0.22)
	var sneaker_upper_mat := MaterialLibrary.make_toon(Color(0.90, 0.89, 0.85), 0.72, 0.0, true, 0.010, "grain", 4.0, 0.04, 0.20)
	var sneaker_sole_mat := MaterialLibrary.make_toon(Color(0.96, 0.95, 0.92), 0.80, 0.0, true, 0.009, "grain", 4.0, 0.03, 0.12)
	var sneaker_trim_mat := MaterialLibrary.make_toon(Color(0.18, 0.25, 0.38), 0.72, 0.0, false)
	var salt_pepper_mat := MaterialLibrary.make_toon(Color(0.42, 0.42, 0.44), 0.86, 0.0, true, 0.010, "grain", 9.0, 0.16, 0.25)
	var silver_tuft_mat := MaterialLibrary.make_toon(Color(0.70, 0.70, 0.72), 0.86, 0.0, false, 0.0, "grain", 9.0, 0.12, 0.20)
	var white_beard_mat := MaterialLibrary.make_toon(Color(0.93, 0.92, 0.89), 0.86, 0.0, true, 0.009, "grain", 7.0, 0.08, 0.22)
	var santa_red_mat := MaterialLibrary.make_toon(Color(0.84, 0.13, 0.16), 0.78, 0.0, true, 0.012, "fabric", 5.0, 0.07, 0.32)
	var santa_trim_mat := MaterialLibrary.make_toon(Color(0.97, 0.96, 0.93), 0.92, 0.0, true, 0.011, "grain", 8.0, 0.08, 0.25)
	var wire_glasses_mat := MaterialLibrary.make_toon(Color(0.76, 0.76, 0.80), 0.22, 0.85, false)
	var lens_mat := MaterialLibrary.make_glass(Color(0.82, 0.91, 0.98, 0.32), 0.06, 0.15)
	var eye_white_mat := make_mat(Color(0.96, 0.95, 0.92), 0.30)
	var eye_pupil_mat := make_mat(Color(0.14, 0.13, 0.16), 0.18)
	var mouth_mat := make_mat(Color(0.54, 0.32, 0.28), 0.75)

	var rig_root := Node3D.new()
	rig_root.name = "RigRoot"
	root.add_child(rig_root)

	var hips := Node3D.new()
	hips.name = "Hips"
	hips.position = Vector3(0.0, 0.86, 0.0)
	rig_root.add_child(hips)

	# Pelvis / clean loose sweatshirt lower hem
	var pelvis_prof: Array[Vector2] = [
		Vector2(0.0, -0.09),
		Vector2(0.24, -0.08),
		Vector2(0.27, 0.02),
		Vector2(0.26, 0.10),
		Vector2(0.0, 0.10),
	]
	var pelvis_mesh := add_lathe(hips, pelvis_prof, Vector3.ZERO, sweatshirt_rib_mat, 20, Vector3.ZERO, "HemBand")
	pelvis_mesh.scale = Vector3(1.16, 1.0, 0.82)

	# Spine & Chest (clean, loose-fitting faded charcoal crewneck sweatshirt)
	var spine := Node3D.new()
	spine.name = "Spine"
	spine.position = Vector3(0.0, 0.08, 0.0)
	hips.add_child(spine)

	var torso_prof: Array[Vector2] = [
		Vector2(0.0, -0.04),
		Vector2(0.27, -0.02),
		Vector2(0.30, 0.14), # Relaxed comfortable elder midsection
		Vector2(0.29, 0.32),
		Vector2(0.28, 0.48), # Broad loose shoulders
		Vector2(0.18, 0.56),
		Vector2(0.11, 0.58),
		Vector2(0.0, 0.58),
	]
	var torso_mi := add_lathe(spine, torso_prof, Vector3.ZERO, sweatshirt_mat, 24, Vector3.ZERO, "Torso")
	torso_mi.scale = Vector3(1.16, 1.0, 0.84)

	# Ribbed crewneck collar
	add_torus(spine, 0.085, 0.135, Vector3(0.0, 0.56, -0.01), sweatshirt_rib_mat, Vector3(8.0, 0.0, 0.0), "CrewCollar")

	# Neck & Sculpted Head Pivot
	var head_pivot := Node3D.new()
	head_pivot.name = "Head"
	head_pivot.position = Vector3(0.0, 0.66, -0.02)
	spine.add_child(head_pivot)

	# Neck
	add_cyl(head_pivot, 0.082, 0.098, 0.14, Vector3(0.0, -0.04, 0.01), skin_mat, Vector3.ZERO, "Neck", 16)

	# Sculpted Cranium & Jawline (non-blocky tapered head silhouette)
	var head_prof: Array[Vector2] = [
		Vector2(0.0, -0.15),
		Vector2(0.11, -0.13),
		Vector2(0.165, -0.06),
		Vector2(0.185, 0.02),
		Vector2(0.190, 0.11),
		Vector2(0.165, 0.19),
		Vector2(0.10, 0.235),
		Vector2(0.0, 0.25),
	]
	var head_mi := add_lathe(head_pivot, head_prof, Vector3(0.0, 0.08, 0.0), skin_mat, 24, Vector3.ZERO, "Cranium")
	head_mi.scale = Vector3(0.94, 1.0, 1.02)

	# Subtle warm weathered cheeks, nose, and ears
	add_sphere(head_pivot, 0.055, Vector3(-0.095, 0.065, -0.13), cheek_mat, Vector3(1.1, 0.85, 0.75))
	add_sphere(head_pivot, 0.055, Vector3(0.095, 0.065, -0.13), cheek_mat, Vector3(1.1, 0.85, 0.75))
	add_capsule(head_pivot, 0.026, 0.085, Vector3(0.0, 0.085, -0.188), skin_mat, Vector3(24.0, 0.0, 0.0), "NoseBridge")
	add_sphere(head_pivot, 0.032, Vector3(0.0, 0.055, -0.205), cheek_mat, Vector3(1.15, 0.85, 0.95), "NoseTip")
	add_sphere(head_pivot, 0.042, Vector3(-0.175, 0.09, 0.01), skin_mat, Vector3(0.48, 1.15, 0.80), "LeftEar")
	add_sphere(head_pivot, 0.042, Vector3(0.175, 0.09, 0.01), skin_mat, Vector3(0.48, 1.15, 0.80), "RightEar")

	# Friendly eyes + bushy salt-and-pepper eyebrows
	for x_side: float in [-1.0, 1.0]:
		var ex: float = x_side * 0.064
		add_sphere(head_pivot, 0.023, Vector3(ex, 0.125, -0.168), eye_white_mat, Vector3(1.1, 0.88, 0.65))
		add_sphere(head_pivot, 0.012, Vector3(ex, 0.125, -0.181), eye_pupil_mat, Vector3(1.0, 1.0, 0.6))
		add_capsule(head_pivot, 0.015, 0.075, Vector3(ex, 0.162, -0.172), salt_pepper_mat, Vector3(0.0, x_side * 12.0, 90.0 - x_side * 8.0))

	# Warm smile line beneath full white mustache & goatee
	add_capsule(head_pivot, 0.012, 0.07, Vector3(0.0, 0.008, -0.166), mouth_mat, Vector3(0.0, 0.0, 90.0))

	# Layered White Mustache & Goatee (curved organic tufts, not blocks!)
	add_capsule(head_pivot, 0.025, 0.095, Vector3(-0.042, 0.026, -0.186), white_beard_mat, Vector3(0.0, 18.0, 74.0), "MustacheL")
	add_capsule(head_pivot, 0.025, 0.095, Vector3(0.042, 0.026, -0.186), white_beard_mat, Vector3(0.0, -18.0, -74.0), "MustacheR")
	add_sphere(head_pivot, 0.068, Vector3(0.0, -0.045, -0.168), white_beard_mat, Vector3(1.15, 1.18, 0.78), "GoateeMain")
	add_sphere(head_pivot, 0.045, Vector3(0.0, -0.098, -0.158), white_beard_mat, Vector3(0.95, 0.85, 0.72), "GoateeTip")
	add_sphere(head_pivot, 0.036, Vector3(-0.062, -0.025, -0.155), white_beard_mat, Vector3(0.8, 1.1, 0.7))
	add_sphere(head_pivot, 0.036, Vector3(0.062, -0.025, -0.155), white_beard_mat, Vector3(0.8, 1.1, 0.7))

	# Scruffy Salt-and-Pepper Hair Tufts around temples, ears, and nape
	var hair_tufts: Array = [
		[Vector3(-0.155, 0.14, 0.03), Vector3(0.75, 0.95, 1.10), salt_pepper_mat],
		[Vector3(0.155, 0.14, 0.03), Vector3(0.75, 0.95, 1.10), salt_pepper_mat],
		[Vector3(-0.145, 0.06, 0.08), Vector3(0.70, 0.85, 0.95), silver_tuft_mat],
		[Vector3(0.145, 0.06, 0.08), Vector3(0.70, 0.85, 0.95), silver_tuft_mat],
		[Vector3(0.0, 0.12, 0.155), Vector3(1.55, 1.10, 0.85), salt_pepper_mat],
		[Vector3(-0.08, 0.05, 0.150), Vector3(1.00, 0.95, 0.85), silver_tuft_mat],
		[Vector3(0.08, 0.05, 0.150), Vector3(1.00, 0.95, 0.85), salt_pepper_mat],
	]
	for t in hair_tufts:
		add_sphere(head_pivot, 0.075, t[0], t[2], t[1])

	# Detailed Wire-Frame Glasses (thin rims, translucent lenses, nose bridge & side temples)
	for x_side: float in [-1.0, 1.0]:
		var gx: float = x_side * 0.068
		add_torus(head_pivot, 0.034, 0.043, Vector3(gx, 0.122, -0.194), wire_glasses_mat, Vector3(90.0, 0.0, 0.0))
		add_cyl(head_pivot, 0.036, 0.036, 0.008, Vector3(gx, 0.122, -0.194), lens_mat, Vector3(90.0, 0.0, 0.0), "", 16)
		add_cyl(head_pivot, 0.006, 0.006, 0.21, Vector3(x_side * 0.125, 0.125, -0.095), wire_glasses_mat, Vector3(90.0, x_side * -14.0, 0.0), "", 8)
	add_cyl(head_pivot, 0.006, 0.006, 0.056, Vector3(0.0, 0.130, -0.198), wire_glasses_mat, Vector3(0.0, 0.0, 90.0), "", 8)

	# Rumpled Iconic Red-and-White Santa Hat with animated HatPivot & bouncing PomPomPivot!
	var hat_pivot := Node3D.new()
	hat_pivot.name = "HatPivot"
	hat_pivot.position = Vector3(0.0, 0.22, 0.01)
	head_pivot.add_child(hat_pivot)

	# Plush fluffy white trim ring
	add_torus(hat_pivot, 0.135, 0.215, Vector3(0.0, 0.01, 0.0), santa_trim_mat, Vector3(-8.0, 0.0, 0.0), "SantaTrim")
	# Curved floppy red velvet hat body (3 smoothly tapered segments curving back-right)
	add_cyl(hat_pivot, 0.145, 0.185, 0.15, Vector3(0.0, 0.09, 0.015), santa_red_mat, Vector3(12.0, 0.0, -6.0))
	add_cyl(hat_pivot, 0.085, 0.145, 0.17, Vector3(0.03, 0.21, 0.065), santa_red_mat, Vector3(32.0, 0.0, -18.0))
	add_cyl(hat_pivot, 0.025, 0.085, 0.16, Vector3(0.09, 0.28, 0.155), santa_red_mat, Vector3(62.0, 0.0, -30.0))

	var pom_pivot := Node3D.new()
	pom_pivot.name = "PomPomPivot"
	pom_pivot.position = Vector3(0.14, 0.30, 0.23)
	hat_pivot.add_child(pom_pivot)
	add_sphere(pom_pivot, 0.064, Vector3.ZERO, santa_trim_mat, Vector3(1.05, 0.98, 1.05), "PomPom")

	# Articulated Arms (clean loose charcoal sweatshirt sleeves + cuffed wrists + sculpted hands)
	for side_def in [["Left", -1.0], ["Right", 1.0]]:
		var sname: String = side_def[0]
		var sgn: float = side_def[1]

		var shoulder := Node3D.new()
		shoulder.name = "%sShoulder" % sname
		shoulder.position = Vector3(sgn * 0.36, 0.47, 0.0)
		spine.add_child(shoulder)

		# Rounded loose shoulder cap + upper sleeve
		add_sphere(shoulder, 0.115, Vector3(0.0, -0.01, 0.0), sweatshirt_mat)
		add_capsule(shoulder, 0.102, 0.34, Vector3(sgn * 0.02, -0.15, 0.0), sweatshirt_mat, Vector3(0.0, 0.0, -sgn * 6.0), "%sUpperArm" % sname)

		var elbow := Node3D.new()
		elbow.name = "%sElbow" % sname
		elbow.position = Vector3(sgn * 0.04, -0.31, 0.0)
		shoulder.add_child(elbow)

		add_capsule(elbow, 0.088, 0.30, Vector3(0.0, -0.13, 0.0), sweatshirt_mat, Vector3.ZERO, "%sForearm" % sname)
		add_torus(elbow, 0.052, 0.082, Vector3(0.0, -0.25, 0.0), sweatshirt_rib_mat)

		var hand := Node3D.new()
		hand.name = "%sHand" % sname
		hand.position = Vector3(0.0, -0.30, 0.0)
		elbow.add_child(hand)
		add_sphere(hand, 0.068, Vector3(0.0, -0.02, 0.0), skin_mat, Vector3(0.88, 1.05, 0.72))
		add_capsule(hand, 0.022, 0.07, Vector3(-sgn * 0.048, -0.02, -0.028), skin_mat, Vector3(32.0, 0.0, sgn * 28.0))

		if is_seated_driver:
			shoulder.rotation_degrees = Vector3(58.0, 0.0, -sgn * 14.0)
			elbow.rotation_degrees = Vector3(28.0, 0.0, 0.0)
		elif sname == "Right":
			# Physical Brass Miner's Lantern mount (auto-shown inside Whispering Hollow Cavern)
			var lantern_mount := Node3D.new()
			lantern_mount.name = "CaveLanternProp"
			lantern_mount.position = Vector3(0.0, -0.12, -0.08)
			lantern_mount.visible = false
			hand.add_child(lantern_mount)
			var lantern_mesh := build_antique_mesh("brass_miners_lantern_1888")
			lantern_mesh.scale = Vector3(0.48, 0.48, 0.48)
			lantern_mesh.position = Vector3(0.0, -0.24, 0.0)
			lantern_mount.add_child(lantern_mesh)

	# CarryAnchor attached to Spine so carried antiques move smoothly with Pappy's torso!
	var carry_anchor := Node3D.new()
	carry_anchor.name = "CarryAnchor"
	carry_anchor.position = Vector3(0.0, 0.24, -0.48)
	spine.add_child(carry_anchor)

	# Articulated Legs & Classic Walking Sneakers (omitted for seated cab driver to keep interior clean)
	if not is_seated_driver:
		for side_def in [["Left", -1.0], ["Right", 1.0]]:
			var sname: String = side_def[0]
			var sgn: float = side_def[1]

			var hip_joint := Node3D.new()
			hip_joint.name = "%sHip" % sname
			hip_joint.position = Vector3(sgn * 0.16, -0.02, 0.0)
			hips.add_child(hip_joint)

			# Relaxed clean faded blue denim thigh
			add_capsule(hip_joint, 0.122, 0.44, Vector3(0.0, -0.20, 0.0), jeans_mat, Vector3.ZERO, "%sThigh" % sname)

			var knee := Node3D.new()
			knee.name = "%sKnee" % sname
			knee.position = Vector3(0.0, -0.41, 0.0)
			hip_joint.add_child(knee)

			add_capsule(knee, 0.106, 0.42, Vector3(0.0, -0.19, 0.0), jeans_mat, Vector3.ZERO, "%sShin" % sname)
			add_torus(knee, 0.074, 0.106, Vector3(0.0, -0.35, 0.0), jeans_mat)

			var foot := Node3D.new()
			foot.name = "%sFoot" % sname
			foot.position = Vector3(0.0, -0.39, 0.0)
			knee.add_child(foot)

			# Classic Dad walking sneaker: cushioned rubber sole + rounded upper + navy side accent
			add_capsule(foot, 0.068, 0.30, Vector3(0.0, -0.015, -0.045), sneaker_sole_mat, Vector3(90.0, 0.0, 0.0))
			add_sphere(foot, 0.088, Vector3(0.0, 0.025, -0.04), sneaker_upper_mat, Vector3(1.05, 0.72, 1.65))
			add_box(foot, Vector3(0.185, 0.032, 0.10), Vector3(0.0, 0.025, -0.02), sneaker_trim_mat)

	return root


static func build_vw_bus_model(body_color: Color, top_color: Color, is_samba: bool = false, is_westy: bool = false) -> Node3D:
	## Sculpted 1960s-70s Volkswagen Type 2 Split-Window / Bay-Window Microbus:
	## curved rounded nose, V-trim molding, translucent tinted glass cabin with visible
	## dashboard & Pappy driver seat, chrome VW roundel, wood-slat roof rack, whitewall tires.
	var root := Node3D.new()
	root.name = "VehicleVisual"

	var body_pivot := Node3D.new()
	body_pivot.name = "BodyPivot"
	root.add_child(body_pivot)

	var body_mat := MaterialLibrary.make_toon(body_color, 0.36, 0.22, true, 0.015, "grain", 2.0, 0.05, 0.42)
	var top_mat := MaterialLibrary.make_toon(top_color, 0.44, 0.10, true, 0.014, "grain", 2.0, 0.04, 0.36)
	var chrome_mat := MaterialLibrary.make_toon(Color(0.90, 0.92, 0.95), 0.14, 0.92, true, 0.008, "grain", 3.0, 0.02, 0.55)
	var dark_trim_mat := MaterialLibrary.make_toon(Color(0.16, 0.17, 0.19), 0.78, 0.10, false)
	var wood_slat_mat := MaterialLibrary.make_toon(Color(0.58, 0.38, 0.20), 0.76, 0.0, false, 0.0, "wood", 2.5, 0.10, 0.20)
	var interior_mat := MaterialLibrary.make_toon(Color(0.52, 0.44, 0.34), 0.85, 0.0, false)
	var glass_mat := MaterialLibrary.make_glass(Color(0.26, 0.44, 0.54, 0.48), 0.07, 0.22)
	var tire_mat := MaterialLibrary.make_toon(Color(0.12, 0.12, 0.13), 0.88, 0.0, true, 0.010, "asphalt", 6.0, 0.05, 0.12)
	var whitewall_mat := MaterialLibrary.make_toon(Color(0.95, 0.94, 0.90), 0.65, 0.0, false)
	var headlight_mat := MaterialLibrary.make_toon(Color(1.0, 0.97, 0.84), 0.12, 0.0, false, 0.0, "grain", 1.0, 0.0, 0.2, Color(1.0, 0.92, 0.68), 1.9)
	var taillight_mat := MaterialLibrary.make_toon(Color(0.88, 0.14, 0.10), 0.22, 0.0, false, 0.0, "grain", 1.0, 0.0, 0.2, Color(0.95, 0.12, 0.08), 0.7)
	var turn_amber_mat := MaterialLibrary.make_toon(Color(0.96, 0.58, 0.10), 0.22, 0.0, false, 0.0, "grain", 1.0, 0.0, 0.2, Color(1.0, 0.60, 0.10), 0.5)

	# Sculpted Lower Body Shell (curved iconic VW Type 2 nose & tapered sills)
	var lower_profile: Array[Vector2] = [
		Vector2(-2.16, 0.40),
		Vector2(-2.28, 0.64),
		Vector2(-2.26, 1.05),
		Vector2(-2.14, 1.32),
		Vector2(2.14, 1.32),
		Vector2(2.26, 1.08),
		Vector2(2.26, 0.58),
		Vector2(2.12, 0.40),
	]
	add_extruded_x(body_pivot, lower_profile, 1.04, 0.14, Vector3.ZERO, body_mat, Vector3.ZERO, "PrimaryBodyMesh")

	# Classic VW Front V-Nose Color Accent Panel
	add_box(body_pivot, Vector3(1.56, 0.07, 0.06), Vector3(0.0, 1.24, -2.23), chrome_mat)
	add_box(body_pivot, Vector3(0.86, 0.06, 0.06), Vector3(-0.34, 1.04, -2.25), chrome_mat, Vector3(0.0, 0.0, -28.0))
	add_box(body_pivot, Vector3(0.86, 0.06, 0.06), Vector3(0.34, 1.04, -2.25), chrome_mat, Vector3(0.0, 0.0, 28.0))

	# Sculpted Upper Cream Greenhouse & Rounded Roof Crown
	var roof_profile: Array[Vector2] = [
		Vector2(-2.06, 2.00),
		Vector2(-1.90, 2.22),
		Vector2(-1.40, 2.30),
		Vector2(1.40, 2.30),
		Vector2(1.94, 2.22),
		Vector2(2.10, 2.00),
		Vector2(2.10, 1.92),
		Vector2(-2.06, 1.92),
	]
	add_extruded_x(body_pivot, roof_profile, 0.99, 0.16, Vector3.ZERO, top_mat, Vector3.ZERO, "UpperCabinMesh")

	# Window Pillars (Split-Window front center post, A/B/C/D pillars, rear surround)
	add_box(body_pivot, Vector3(0.10, 0.72, 0.12), Vector3(0.0, 1.66, -2.08), top_mat)
	for x_side in [-0.95, 0.95]:
		add_box(body_pivot, Vector3(0.12, 0.74, 0.16), Vector3(x_side, 1.66, -2.04), top_mat, Vector3(10.0, 0.0, 0.0))
		add_box(body_pivot, Vector3(0.11, 0.72, 0.18), Vector3(x_side, 1.66, -0.78), top_mat)
		add_box(body_pivot, Vector3(0.11, 0.72, 0.18), Vector3(x_side, 1.66, 0.56), top_mat)
		add_box(body_pivot, Vector3(0.14, 0.74, 0.34), Vector3(x_side, 1.66, 1.92), top_mat)
		# Side mirrors & chrome door handles
		add_cyl(body_pivot, 0.015, 0.015, 0.24, Vector3(x_side * 1.15, 1.46, -1.65), chrome_mat, Vector3(0.0, 0.0, 75.0 * signf(x_side)), "", 10)
		add_box(body_pivot, Vector3(0.04, 0.18, 0.12), Vector3(x_side * 1.24, 1.54, -1.65), chrome_mat)
		add_box(body_pivot, Vector3(0.05, 0.04, 0.18), Vector3(x_side * 1.07, 1.16, -1.12), chrome_mat)
		# Rear engine air-cooling louvers
		for lv in range(4):
			add_box(body_pivot, Vector3(0.04, 0.04, 0.42), Vector3(x_side * 1.06, 0.86 + float(lv) * 0.09, 1.72), dark_trim_mat)

	# Translucent Wraparound Glass Windows
	add_box(body_pivot, Vector3(0.84, 0.62, 0.06), Vector3(-0.47, 1.66, -2.07), glass_mat, Vector3(10.0, 0.0, 0.0))
	add_box(body_pivot, Vector3(0.84, 0.62, 0.06), Vector3(0.47, 1.66, -2.07), glass_mat, Vector3(10.0, 0.0, 0.0))
	add_box(body_pivot, Vector3(0.05, 0.60, 3.70), Vector3(-0.96, 1.66, -0.02), glass_mat)
	add_box(body_pivot, Vector3(0.05, 0.60, 3.70), Vector3(0.96, 1.66, -0.02), glass_mat)
	add_box(body_pivot, Vector3(1.66, 0.56, 0.06), Vector3(0.0, 1.66, 2.08), glass_mat)

	# Visible Interior (Dashboard, Steering Wheel, Bench Seats, & Seated Pappy Driver Anchor!)
	add_box(body_pivot, Vector3(1.78, 0.26, 0.42), Vector3(0.0, 1.26, -1.78), dark_trim_mat)
	add_box(body_pivot, Vector3(1.68, 0.22, 0.68), Vector3(0.0, 1.04, -1.10), interior_mat)
	add_box(body_pivot, Vector3(1.68, 0.62, 0.16), Vector3(0.0, 1.38, -0.78), interior_mat)
	add_torus(body_pivot, 0.14, 0.175, Vector3(-0.46, 1.40, -1.56), dark_trim_mat, Vector3(58.0, 0.0, 0.0))

	var driver_anchor := Node3D.new()
	driver_anchor.name = "DriverSeatAnchor"
	driver_anchor.position = Vector3(-0.46, 0.34, -1.16)
	driver_anchor.visible = false
	body_pivot.add_child(driver_anchor)
	driver_anchor.add_child(build_pappy_model(true))

	# Iconic Raised Chrome VW Front Emblem Medallion
	var vw_emblem := Node3D.new()
	vw_emblem.position = Vector3(0.0, 0.96, -2.29)
	body_pivot.add_child(vw_emblem)
	add_torus(vw_emblem, 0.19, 0.23, Vector3.ZERO, chrome_mat, Vector3(90.0, 0.0, 0.0))
	add_cyl(vw_emblem, 0.19, 0.19, 0.03, Vector3(0.0, 0.0, 0.01), dark_trim_mat, Vector3(90.0, 0.0, 0.0))
	add_box(vw_emblem, Vector3(0.04, 0.20, 0.04), Vector3(-0.045, 0.03, -0.015), chrome_mat, Vector3(0.0, 0.0, 22.0))
	add_box(vw_emblem, Vector3(0.04, 0.20, 0.04), Vector3(0.045, 0.03, -0.015), chrome_mat, Vector3(0.0, 0.0, -22.0))
	add_box(vw_emblem, Vector3(0.04, 0.18, 0.04), Vector3(-0.08, -0.04, -0.015), chrome_mat, Vector3(0.0, 0.0, -18.0))
	add_box(vw_emblem, Vector3(0.04, 0.18, 0.04), Vector3(0.08, -0.04, -0.015), chrome_mat, Vector3(0.0, 0.0, 18.0))

	# Rounded Chrome Bumpers with Vertical Overrider Guards
	for z_b in [-2.36, 2.36]:
		add_capsule(body_pivot, 0.095, 2.18, Vector3(0.0, 0.44, z_b), chrome_mat, Vector3(0.0, 0.0, 90.0))
		for x_ov in [-0.62, 0.62]:
			add_capsule(body_pivot, 0.055, 0.30, Vector3(x_ov, 0.50, z_b + signf(z_b) * 0.05), chrome_mat)

	# Chrome-Ringed Bug-Eye Headlights, Turn Signals & Taillights
	for x_side in [-0.72, 0.72]:
		add_torus(body_pivot, 0.145, 0.185, Vector3(x_side, 0.86, -2.27), chrome_mat, Vector3(90.0, 0.0, 0.0))
		add_sphere(body_pivot, 0.155, Vector3(x_side, 0.86, -2.25), headlight_mat, Vector3(1.0, 1.0, 0.45))
		add_sphere(body_pivot, 0.065, Vector3(x_side * 1.02, 1.12, -2.25), turn_amber_mat, Vector3(1.0, 0.75, 0.5))
		add_capsule(body_pivot, 0.065, 0.22, Vector3(x_side * 1.06, 0.84, 2.26), taillight_mat, Vector3.ZERO, "BrakeLight_%s" % ("L" if x_side < 0.0 else "R"))

	# Chrome Exhaust Tailpipe + Anchor
	add_cyl(body_pivot, 0.045, 0.045, 0.34, Vector3(-0.56, 0.32, 2.32), chrome_mat, Vector3(90.0, 0.0, 0.0), "", 12)
	var exhaust_anchor := Node3D.new()
	exhaust_anchor.name = "ExhaustAnchor"
	exhaust_anchor.position = Vector3(-0.56, 0.32, 2.52)
	body_pivot.add_child(exhaust_anchor)

	# Optional '62 23-Window Samba Skylight Windows
	if is_samba:
		for z_off in [-1.15, -0.38, 0.38, 1.15]:
			add_box(body_pivot, Vector3(0.16, 0.12, 0.58), Vector3(-0.88, 2.18, z_off), glass_mat, Vector3(0.0, 0.0, 28.0))
			add_box(body_pivot, Vector3(0.16, 0.12, 0.58), Vector3(0.88, 2.18, z_off), glass_mat, Vector3(0.0, 0.0, -28.0))

	# Optional '74 Westy Camper Pop-Top Roof Shell
	if is_westy:
		var westy_prof: Array[Vector2] = [
			Vector2(-1.45, 2.28),
			Vector2(-1.25, 2.54),
			Vector2(1.35, 2.54),
			Vector2(1.55, 2.28),
		]
		add_extruded_x(body_pivot, westy_prof, 0.84, 0.08, Vector3(0.0, 0.0, 0.12), whitewall_mat)

	# Detailed Tubular Chrome & Hardwood-Slat Roof Rack
	var rack_y := 2.66 if is_westy else 2.44
	add_capsule(body_pivot, 0.030, 1.72, Vector3(0.0, rack_y, -1.35), chrome_mat, Vector3(0.0, 0.0, 90.0))
	add_capsule(body_pivot, 0.030, 1.72, Vector3(0.0, rack_y, 1.35), chrome_mat, Vector3(0.0, 0.0, 90.0))
	add_capsule(body_pivot, 0.030, 2.74, Vector3(-0.84, rack_y, 0.0), chrome_mat, Vector3(90.0, 0.0, 0.0))
	add_capsule(body_pivot, 0.030, 2.74, Vector3(0.84, rack_y, 0.0), chrome_mat, Vector3(90.0, 0.0, 0.0))
	for slat_x in [-0.62, -0.31, 0.0, 0.31, 0.62]:
		add_box(body_pivot, Vector3(0.12, 0.03, 2.62), Vector3(slat_x, rack_y - 0.07, 0.0), wood_slat_mat)
	for x_post in [-0.84, 0.84]:
		for z_post in [-1.18, 0.0, 1.18]:
			add_cyl(body_pivot, 0.026, 0.026, 0.20, Vector3(x_post, rack_y - 0.10, z_post), chrome_mat, Vector3.ZERO, "", 10)

	# Four sculpted whitewall tires with independent front steering pivots!
	_add_four_wheels(root, 0.41, 0.24, 1.02, 1.40, tire_mat, whitewall_mat, body_mat, chrome_mat)

	var cargo_anchor := Node3D.new()
	cargo_anchor.name = "RoofRackCargoAnchor"
	cargo_anchor.position = Vector3(0.0, rack_y - 0.04, 0.0)
	body_pivot.add_child(cargo_anchor)

	return root


static func build_vw_bug_model(body_color: Color, is_baja: bool = false) -> Node3D:
	## Sculpted classic air-cooled Volkswagen Beetle (or lifted off-road Baja Bug):
	## authentic curved fastback silhouette, sweeping teardrop fenders, running boards,
	## recessed bug-eye headlights, translucent glass cabin with seated Pappy, chrome roof basket.
	var root := Node3D.new()
	root.name = "VehicleVisual"

	var body_pivot := Node3D.new()
	body_pivot.name = "BodyPivot"
	root.add_child(body_pivot)

	var body_mat := MaterialLibrary.make_toon(body_color, 0.30, 0.26, true, 0.015, "grain", 2.0, 0.045, 0.46)
	var chrome_mat := MaterialLibrary.make_toon(Color(0.90, 0.92, 0.95), 0.14, 0.92, true, 0.008, "grain", 3.0, 0.02, 0.55)
	var dark_trim_mat := MaterialLibrary.make_toon(Color(0.15, 0.16, 0.18), 0.80, 0.12, false)
	var interior_mat := MaterialLibrary.make_toon(Color(0.42, 0.34, 0.26), 0.86, 0.0, false)
	var glass_mat := MaterialLibrary.make_glass(Color(0.24, 0.42, 0.52, 0.48), 0.07, 0.22)
	var tire_mat := MaterialLibrary.make_toon(Color(0.11, 0.11, 0.12), 0.90, 0.0, true, 0.010, "asphalt", 6.0, 0.05, 0.12)
	var whitewall_mat := MaterialLibrary.make_toon(Color(0.95, 0.94, 0.90), 0.65, 0.0, false)
	var headlight_mat := MaterialLibrary.make_toon(Color(1.0, 0.97, 0.84), 0.12, 0.0, false, 0.0, "grain", 1.0, 0.0, 0.2, Color(1.0, 0.92, 0.68), 1.9)
	var taillight_mat := MaterialLibrary.make_toon(Color(0.88, 0.14, 0.10), 0.22, 0.0, false, 0.0, "grain", 1.0, 0.0, 0.2, Color(0.95, 0.12, 0.08), 0.7)

	var lift_y := 0.20 if is_baja else 0.0

	# Authentic Curved Beetle Lower Chassis + Sloped Hood + Fastback Decklid
	var bug_body_profile: Array[Vector2] = [
		Vector2(-1.82, 0.44 + lift_y),
		Vector2(-1.76, 0.72 + lift_y),
		Vector2(-1.42, 0.92 + lift_y),
		Vector2(-0.88, 1.00 + lift_y),
		Vector2(0.86, 1.02 + lift_y),
		Vector2(1.48, 0.90 + lift_y),
		Vector2(1.80, 0.64 + lift_y),
		Vector2(1.74, 0.40 + lift_y),
	]
	add_extruded_x(body_pivot, bug_body_profile, 0.74, 0.16, Vector3.ZERO, body_mat, Vector3.ZERO, "PrimaryBodyMesh")

	# Sculpted Curved Beetle Greenhouse Arch (classic rounded Bug roofline!)
	var bug_roof_profile: Array[Vector2] = [
		Vector2(-0.84, 0.98 + lift_y),
		Vector2(-0.56, 1.48 + lift_y),
		Vector2(-0.18, 1.62 + lift_y),
		Vector2(0.42, 1.60 + lift_y),
		Vector2(0.92, 1.40 + lift_y),
		Vector2(1.36, 0.96 + lift_y),
	]
	add_extruded_x(body_pivot, bug_roof_profile, 0.64, 0.14, Vector3.ZERO, body_mat, Vector3.ZERO, "BugRoofDome")

	# Sculpted Teardrop Front & Rear Fenders (sweeping curved wheel arches!)
	var front_fender_prof: Array[Vector2] = [
		Vector2(-1.72, 0.46 + lift_y),
		Vector2(-1.66, 0.80 + lift_y),
		Vector2(-1.32, 0.92 + lift_y),
		Vector2(-0.86, 0.84 + lift_y),
		Vector2(-0.58, 0.40 + lift_y),
		Vector2(-0.92, 0.44 + lift_y),
		Vector2(-1.16, 0.68 + lift_y),
		Vector2(-1.44, 0.46 + lift_y),
	]
	var rear_fender_prof: Array[Vector2] = [
		Vector2(0.56, 0.40 + lift_y),
		Vector2(0.86, 0.86 + lift_y),
		Vector2(1.32, 0.90 + lift_y),
		Vector2(1.68, 0.72 + lift_y),
		Vector2(1.74, 0.44 + lift_y),
		Vector2(1.44, 0.46 + lift_y),
		Vector2(1.16, 0.68 + lift_y),
		Vector2(0.88, 0.44 + lift_y),
	]
	var fender_idx := 0
	for x_side in [-0.79, 0.79]:
		add_extruded_x(body_pivot, front_fender_prof, 0.21, 0.06, Vector3(x_side, 0.0, 0.0), body_mat, Vector3.ZERO, "BugFenderF_%d" % fender_idx)
		add_extruded_x(body_pivot, rear_fender_prof, 0.21, 0.06, Vector3(x_side, 0.0, 0.0), body_mat, Vector3.ZERO, "BugFenderR_%d" % fender_idx)
		fender_idx += 1
		# Classic rubber-topped running boards & chrome trim strip
		add_box(body_pivot, Vector3(0.24, 0.07, 1.24), Vector3(x_side * 1.03, 0.39 + lift_y, 0.0), dark_trim_mat)
		add_box(body_pivot, Vector3(0.03, 0.035, 1.85), Vector3(x_side * 0.96, 0.92 + lift_y, -0.02), chrome_mat)
		add_box(body_pivot, Vector3(0.05, 0.04, 0.16), Vector3(x_side * 0.96, 0.96 + lift_y, 0.24), chrome_mat)

	# Windshield, Side Windows, & Oval Rear Window
	add_box(body_pivot, Vector3(1.06, 0.48, 0.05), Vector3(0.0, 1.26 + lift_y, -0.71), glass_mat, Vector3(-28.0, 0.0, 0.0))
	add_box(body_pivot, Vector3(0.05, 0.42, 1.32), Vector3(-0.66, 1.26 + lift_y, 0.10), glass_mat)
	add_box(body_pivot, Vector3(0.05, 0.42, 1.32), Vector3(0.66, 1.26 + lift_y, 0.10), glass_mat)
	add_cyl(body_pivot, 0.28, 0.28, 0.06, Vector3(0.0, 1.24 + lift_y, 1.12), glass_mat, Vector3(54.0, 0.0, 0.0), "", 20)

	# Visible Interior + Seated Pappy Driver Anchor!
	add_box(body_pivot, Vector3(1.10, 0.18, 0.56), Vector3(0.0, 0.72 + lift_y, 0.08), interior_mat)
	add_torus(body_pivot, 0.12, 0.15, Vector3(-0.30, 1.08 + lift_y, -0.34), dark_trim_mat, Vector3(64.0, 0.0, 0.0))
	var driver_anchor := Node3D.new()
	driver_anchor.name = "DriverSeatAnchor"
	driver_anchor.position = Vector3(-0.30, 0.10 + lift_y, 0.08)
	driver_anchor.scale = Vector3(0.84, 0.84, 0.84)
	driver_anchor.visible = false
	body_pivot.add_child(driver_anchor)
	driver_anchor.add_child(build_pappy_model(true))

	# Iconic Bug-Eye Chrome Headlights Nestled in Front Fenders + Hood Crest + Taillights
	add_cyl(body_pivot, 0.08, 0.08, 0.03, Vector3(0.0, 0.84 + lift_y, -1.62), chrome_mat, Vector3(68.0, 0.0, 0.0), "", 16)
	for x_side in [-0.74, 0.74]:
		add_torus(body_pivot, 0.125, 0.16, Vector3(x_side, 0.76 + lift_y, -1.68), chrome_mat, Vector3(90.0, 0.0, 0.0))
		add_sphere(body_pivot, 0.132, Vector3(x_side, 0.76 + lift_y, -1.66), headlight_mat, Vector3(1.0, 1.0, 0.52))
		add_capsule(body_pivot, 0.055, 0.18, Vector3(x_side * 1.02, 0.72 + lift_y, 1.66), taillight_mat, Vector3.ZERO, "BrakeLight_%s" % ("L" if x_side < 0.0 else "R"))

	# Chrome Twin Peashooter Exhaust Tips + ExhaustAnchor
	add_cyl(body_pivot, 0.034, 0.034, 0.30, Vector3(-0.32, 0.36 + lift_y, 1.80), chrome_mat, Vector3(90.0, 0.0, 0.0), "", 10)
	add_cyl(body_pivot, 0.034, 0.034, 0.30, Vector3(0.32, 0.36 + lift_y, 1.80), chrome_mat, Vector3(90.0, 0.0, 0.0), "", 10)
	var exhaust_anchor := Node3D.new()
	exhaust_anchor.name = "ExhaustAnchor"
	exhaust_anchor.position = Vector3(-0.32, 0.36 + lift_y, 1.98)
	body_pivot.add_child(exhaust_anchor)

	# Bumpers (Tubular Baja Pushbar & Exposed Flat-Four vs Classic Chrome Towel-Bar Bumpers)
	var bumper_mat := dark_trim_mat if is_baja else chrome_mat
	for z_b in [-1.92, 1.92]:
		add_capsule(body_pivot, 0.075, 1.78, Vector3(0.0, 0.44 + lift_y, z_b), bumper_mat, Vector3(0.0, 0.0, 90.0))
		for x_ov in [-0.52, 0.52]:
			add_capsule(body_pivot, 0.045, 0.24, Vector3(x_ov, 0.48 + lift_y, z_b + signf(z_b) * 0.04), bumper_mat)

	if is_baja:
		# Exposed air-cooled Baja dual-port engine cage & stinger exhaust in rear!
		add_box(body_pivot, Vector3(0.84, 0.34, 0.34), Vector3(0.0, 0.64 + lift_y, 1.90), chrome_mat)
		add_cyl(body_pivot, 0.05, 0.09, 0.72, Vector3(0.0, 0.90 + lift_y, 2.08), dark_trim_mat, Vector3(-52.0, 0.0, 0.0))
		add_capsule(body_pivot, 0.045, 1.10, Vector3(0.0, 0.62 + lift_y, -1.96), dark_trim_mat, Vector3(0.0, 0.0, 90.0))

	# Vintage Chrome Roof Basket
	var rack_y := 1.72 + lift_y
	add_capsule(body_pivot, 0.022, 1.06, Vector3(0.0, rack_y, -0.52), chrome_mat, Vector3(0.0, 0.0, 90.0))
	add_capsule(body_pivot, 0.022, 1.06, Vector3(0.0, rack_y, 0.62), chrome_mat, Vector3(0.0, 0.0, 90.0))
	add_capsule(body_pivot, 0.022, 1.14, Vector3(-0.52, rack_y, 0.05), chrome_mat, Vector3(90.0, 0.0, 0.0))
	add_capsule(body_pivot, 0.022, 1.14, Vector3(0.52, rack_y, 0.05), chrome_mat, Vector3(90.0, 0.0, 0.0))

	var wheel_radius := 0.47 if is_baja else 0.36
	var wheel_width := 0.30 if is_baja else 0.21
	var ww_mat := dark_trim_mat if is_baja else whitewall_mat
	_add_four_wheels(root, wheel_radius, wheel_width, 0.90, 1.16, tire_mat, ww_mat, body_mat, chrome_mat)

	var cargo_anchor := Node3D.new()
	cargo_anchor.name = "RoofRackCargoAnchor"
	cargo_anchor.position = Vector3(0.0, rack_y + 0.02, 0.05)
	body_pivot.add_child(cargo_anchor)

	return root


static func _add_four_wheels(
	root: Node3D,
	radius: float,
	width: float,
	x_off: float,
	z_off: float,
	tire_mat: Material,
	whitewall_mat: Material,
	rim_mat: Material,
	hub_mat: Material
) -> void:
	## Builds 4 detailed multi-piece vintage VW wheels with rounded torus treads,
	## whitewall bands, painted steel wheels, chrome moon hubcaps, and independent
	## SteerPivot (front) + SpinPivot (all 4) nodes for realistic wheel animations!
	var wheels_root := Node3D.new()
	wheels_root.name = "Wheels"
	root.add_child(wheels_root)

	var positions := [
		Vector3(-x_off, radius, -z_off), # 0: Front-Left
		Vector3(x_off, radius, -z_off),  # 1: Front-Right
		Vector3(-x_off, radius, z_off),  # 2: Rear-Left
		Vector3(x_off, radius, z_off),   # 3: Rear-Right
	]
	for i in range(positions.size()):
		var steer_pivot := Node3D.new()
		steer_pivot.name = "WheelSteer_%d" % i
		steer_pivot.position = positions[i]
		wheels_root.add_child(steer_pivot)

		var spin_pivot := Node3D.new()
		spin_pivot.name = "WheelSpin_%d" % i
		steer_pivot.add_child(spin_pivot)

		# Rounded tire torus + inner sidewall cylinder
		var torus_tube := width * 0.44
		add_torus(spin_pivot, maxf(radius - torus_tube * 2.0, radius * 0.45), radius, Vector3.ZERO, tire_mat, Vector3(0.0, 0.0, 90.0))
		add_cyl(spin_pivot, radius * 0.88, radius * 0.88, width * 0.86, Vector3.ZERO, tire_mat, Vector3(0.0, 0.0, 90.0), "", 20)
		# Crisp whitewall ring & painted steel rim
		add_cyl(spin_pivot, radius * 0.72, radius * 0.72, width * 0.94, Vector3.ZERO, whitewall_mat, Vector3(0.0, 0.0, 90.0), "", 20)
		add_cyl(spin_pivot, radius * 0.56, radius * 0.56, width * 0.99, Vector3.ZERO, rim_mat, Vector3(0.0, 0.0, 90.0), "", 20)
		# Domed VW chrome moon hubcap facing outward
		var out_sgn := -1.0 if i % 2 == 0 else 1.0
		add_sphere(spin_pivot, radius * 0.36, Vector3(out_sgn * (width * 0.48), 0.0, 0.0), hub_mat, Vector3(0.45, 1.0, 1.0), "", 16, 10)
		# Subtle lug spoke marker so wheel rotation is super readable while driving!
		add_box(spin_pivot, Vector3(width + 0.03, radius * 0.42, 0.035), Vector3.ZERO, hub_mat)


static func build_hoa_golf_cart_model() -> Node3D:
	## Detailed San Patina HOA Security Golf Cart with curved cowl, clear windshield,
	## padded bench seats, tubular canopy, flashing beacon light, and articulated HOA Guard!
	var root := Node3D.new()
	root.name = "HOACartVisual"

	var body_pivot := Node3D.new()
	body_pivot.name = "BodyPivot"
	root.add_child(body_pivot)

	var cream_mat := MaterialLibrary.make_toon(Color(0.93, 0.92, 0.85), 0.46, 0.08, true, 0.012, "grain", 2.5, 0.04, 0.35)
	var stripe_mat := MaterialLibrary.make_toon(Color(0.14, 0.30, 0.56), 0.44, 0.12, true, 0.010, "grain", 2.5, 0.04, 0.30)
	var dark_mat := MaterialLibrary.make_toon(Color(0.15, 0.16, 0.18), 0.82, 0.12, false)
	var seat_mat := MaterialLibrary.make_toon(Color(0.68, 0.58, 0.44), 0.80, 0.0, true, 0.009, "fabric", 4.5, 0.06, 0.18)
	var glass_mat := MaterialLibrary.make_glass(Color(0.75, 0.88, 0.95, 0.34), 0.06, 0.15)
	var amber_mat := MaterialLibrary.make_toon(Color(1.0, 0.70, 0.06), 0.14, 0.0, false, 0.0, "grain", 1.0, 0.0, 0.3, Color(1.0, 0.65, 0.05), 2.8)
	var guard_shirt_mat := MaterialLibrary.make_toon(Color(0.20, 0.36, 0.60), 0.82, 0.0, true, 0.010, "fabric", 5.0, 0.06, 0.22)
	var skin_mat := MaterialLibrary.make_toon(Color(0.85, 0.70, 0.58), 0.78, 0.0, true, 0.009)
	var chrome_mat := MaterialLibrary.make_toon(Color(0.88, 0.90, 0.92), 0.16, 0.88, false)
	var clipboard_mat := MaterialLibrary.make_toon(Color(0.54, 0.36, 0.18), 0.82, 0.0, false)

	# Curved golf cart lower cowl & rear deck
	var cart_profile: Array[Vector2] = [
		Vector2(-1.26, 0.32),
		Vector2(-1.22, 0.72),
		Vector2(-0.74, 0.84),
		Vector2(-0.54, 0.42),
		Vector2(0.18, 0.42),
		Vector2(0.28, 0.78),
		Vector2(1.18, 0.78),
		Vector2(1.24, 0.34),
	]
	add_extruded_x(body_pivot, cart_profile, 0.68, 0.08, Vector3.ZERO, cream_mat)
	add_box(body_pivot, Vector3(1.40, 0.12, 2.38), Vector3(0.0, 0.56, 0.0), stripe_mat)

	# Cushioned bench seat, backrest, armrests & steering column
	add_capsule(body_pivot, 0.12, 1.18, Vector3(0.0, 0.86, 0.28), seat_mat, Vector3(0.0, 0.0, 90.0))
	add_box(body_pivot, Vector3(1.16, 0.48, 0.16), Vector3(0.0, 1.14, 0.58), seat_mat, Vector3(-8.0, 0.0, 0.0))
	add_cyl(body_pivot, 0.032, 0.038, 0.62, Vector3(-0.28, 0.98, -0.44), dark_mat, Vector3(28.0, 0.0, 0.0))
	add_torus(body_pivot, 0.11, 0.145, Vector3(-0.28, 1.24, -0.32), dark_mat, Vector3(60.0, 0.0, 0.0))

	# Clear Windshield + Sculpted Canopy Roof & Tubular Struts
	add_box(body_pivot, Vector3(1.18, 0.72, 0.04), Vector3(0.0, 1.44, -0.78), glass_mat, Vector3(-12.0, 0.0, 0.0))
	var canopy_prof: Array[Vector2] = [
		Vector2(-1.05, 1.92),
		Vector2(-0.92, 2.02),
		Vector2(0.95, 2.02),
		Vector2(1.08, 1.92),
	]
	add_extruded_x(body_pivot, canopy_prof, 0.70, 0.06, Vector3.ZERO, cream_mat)
	for x_p in [-0.62, 0.62]:
		add_cyl(body_pivot, 0.028, 0.028, 1.20, Vector3(x_p, 1.36, -0.82), dark_mat, Vector3(8.0, 0.0, 0.0), "", 10)
		add_cyl(body_pivot, 0.028, 0.028, 1.20, Vector3(x_p, 1.36, 0.82), dark_mat, Vector3.ZERO, "", 10)

	# Articulated HOA Security Guard (bounces, steers, waves citation clipboard!)
	var guard := Node3D.new()
	guard.name = "GuardPivot"
	guard.position = Vector3(-0.26, 0.94, 0.28)
	body_pivot.add_child(guard)

	add_capsule(guard, 0.17, 0.48, Vector3(0.0, 0.24, 0.0), guard_shirt_mat)
	add_sphere(guard, 0.045, Vector3(0.09, 0.34, -0.15), chrome_mat, Vector3(1.0, 1.0, 0.35)) # HOA Badge!

	var guard_head := Node3D.new()
	guard_head.name = "GuardHead"
	guard_head.position = Vector3(0.0, 0.56, 0.0)
	guard.add_child(guard_head)
	add_sphere(guard_head, 0.145, Vector3(0.0, 0.06, 0.0), skin_mat, Vector3(0.95, 1.05, 1.0))
	add_box(guard_head, Vector3(0.20, 0.05, 0.04), Vector3(0.0, 0.08, -0.135), dark_mat) # Aviator sunglasses!
	add_cyl(guard_head, 0.15, 0.155, 0.08, Vector3(0.0, 0.17, 0.0), stripe_mat)
	add_box(guard_head, Vector3(0.18, 0.025, 0.14), Vector3(0.0, 0.14, -0.14), dark_mat, Vector3(10.0, 0.0, 0.0))

	var g_left_arm := Node3D.new()
	g_left_arm.name = "GuardLeftArm"
	g_left_arm.position = Vector3(-0.20, 0.40, -0.02)
	g_left_arm.rotation_degrees = Vector3(58.0, 0.0, 10.0)
	guard.add_child(g_left_arm)
	add_capsule(g_left_arm, 0.058, 0.38, Vector3(0.0, -0.17, 0.0), guard_shirt_mat)
	add_sphere(g_left_arm, 0.05, Vector3(0.0, -0.35, 0.0), skin_mat)

	var g_right_arm := Node3D.new()
	g_right_arm.name = "GuardRightArm"
	g_right_arm.position = Vector3(0.20, 0.40, -0.02)
	g_right_arm.rotation_degrees = Vector3(52.0, 0.0, -14.0)
	guard.add_child(g_right_arm)
	add_capsule(g_right_arm, 0.058, 0.38, Vector3(0.0, -0.17, 0.0), guard_shirt_mat)
	add_sphere(g_right_arm, 0.05, Vector3(0.0, -0.35, 0.0), skin_mat)
	# HOA Citation Clipboard in right hand!
	add_box(g_right_arm, Vector3(0.18, 0.24, 0.025), Vector3(0.0, -0.38, -0.06), clipboard_mat)

	# Spinning Amber Lightbar + Real Flashing Beacon OmniLight3D
	var lightbar := Node3D.new()
	lightbar.name = "AmberLightbar"
	lightbar.position = Vector3(0.0, 2.11, -0.28)
	body_pivot.add_child(lightbar)
	add_capsule(lightbar, 0.085, 0.56, Vector3.ZERO, amber_mat, Vector3(0.0, 0.0, 90.0))
	add_cyl(lightbar, 0.09, 0.09, 0.14, Vector3.ZERO, chrome_mat, Vector3(0.0, 0.0, 90.0))
	var beacon_light := OmniLight3D.new()
	beacon_light.name = "BeaconLight"
	beacon_light.light_color = Color(1.0, 0.68, 0.12)
	beacon_light.light_energy = 1.1
	beacon_light.omni_range = 7.5
	beacon_light.position = Vector3(0.0, 0.14, 0.0)
	lightbar.add_child(beacon_light)

	_add_four_wheels(root, 0.28, 0.18, 0.70, 0.88, dark_mat, cream_mat, stripe_mat, chrome_mat)
	return root


static func build_antique_mesh(antique_id: String) -> Node3D:
	## Sculpted collector-grade stylized antiques with comic-ink outlines & metallic/glass sheen.
	var root := Node3D.new()
	root.name = "AntiqueMesh"

	var brass_mat := MaterialLibrary.make_toon(Color(0.90, 0.73, 0.28), 0.22, 0.86, true, 0.008, "grain", 3.0, 0.04, 0.55, Color(0.88, 0.68, 0.18), 0.22)
	var cream_mat := MaterialLibrary.make_toon(Color(0.95, 0.92, 0.82), 0.55, 0.0, true, 0.009, "grain", 4.0, 0.05, 0.30)
	var walnut_mat := MaterialLibrary.make_toon(Color(0.38, 0.21, 0.11), 0.52, 0.0, true, 0.010, "wood", 3.5, 0.12, 0.28)
	var teal_glass_mat := MaterialLibrary.make_toon(Color(0.18, 0.78, 0.75), 0.16, 0.10, true, 0.008, "grain", 4.0, 0.06, 0.45, Color(0.22, 0.84, 0.78), 0.65)
	var vw_blue_mat := MaterialLibrary.make_toon(Color(0.12, 0.38, 0.76), 0.24, 0.22, true, 0.009, "grain", 3.0, 0.04, 0.45, Color(0.18, 0.52, 0.92), 0.48)
	var dark_metal_mat := MaterialLibrary.make_toon(Color(0.16, 0.16, 0.18), 0.45, 0.65, false)

	match antique_id:
		"atomic_starburst_clock_1958":
			# Iconic 1958 Mid-Century Modern Brass & Teak Starburst Wall Clock!
			add_torus(root, 0.23, 0.29, Vector3(0.0, 0.58, 0.0), brass_mat, Vector3(90.0, 0.0, 0.0))
			add_cyl(root, 0.24, 0.24, 0.08, Vector3(0.0, 0.58, 0.0), cream_mat, Vector3(90.0, 0.0, 0.0))
			# Clock hands
			add_box(root, Vector3(0.025, 0.16, 0.02), Vector3(0.0, 0.64, -0.05), dark_metal_mat)
			add_box(root, Vector3(0.12, 0.022, 0.02), Vector3(0.05, 0.58, -0.05), dark_metal_mat)
			for i in range(12):
				var angle := float(i) * (TAU / 12.0)
				var ray_len := 0.58 if i % 2 == 0 else 0.40
				var mid_r := 0.26 + ray_len * 0.46
				var pos := Vector3(cos(angle) * mid_r, 0.58 + sin(angle) * mid_r, 0.0)
				add_cyl(root, 0.010, 0.028, ray_len, pos, brass_mat, Vector3(0.0, 0.0, rad_to_deg(angle) - 90.0), "", 10)
				var tip_r := 0.26 + ray_len * 0.95
				var tip_mat := teal_glass_mat if i % 3 == 0 else walnut_mat
				add_sphere(root, 0.048, Vector3(cos(angle) * tip_r, 0.58 + sin(angle) * tip_r, 0.0), tip_mat, Vector3(1.2, 0.7, 0.7))
		"cream_leather_lockbox_1952":
			var box_prof: Array[Vector2] = [
				Vector2(-0.22, 0.04), Vector2(-0.22, 0.40), Vector2(0.22, 0.40), Vector2(0.22, 0.04),
			]
			add_extruded_x(root, box_prof, 0.32, 0.04, Vector3.ZERO, cream_mat)
			add_box(root, Vector3(0.66, 0.03, 0.45), Vector3(0.0, 0.28, 0.0), brass_mat)
			add_box(root, Vector3(0.14, 0.11, 0.05), Vector3(0.0, 0.27, -0.23), brass_mat)
			add_torus(root, 0.07, 0.095, Vector3(0.0, 0.43, 0.0), brass_mat, Vector3(0.0, 0.0, 0.0))
		"tiffany_dragonfly_lamp_1912":
			# Lathed antique bronze pedestal + domed leaded stained-glass shade!
			var base_prof: Array[Vector2] = [
				Vector2(0.0, 0.0), Vector2(0.20, 0.0), Vector2(0.18, 0.06),
				Vector2(0.09, 0.14), Vector2(0.055, 0.34), Vector2(0.08, 0.52), Vector2(0.0, 0.54),
			]
			add_lathe(root, base_prof, Vector3.ZERO, walnut_mat, 20)
			var shade_prof: Array[Vector2] = [
				Vector2(0.42, 0.46), Vector2(0.40, 0.58), Vector2(0.30, 0.72),
				Vector2(0.15, 0.80), Vector2(0.06, 0.82), Vector2(0.0, 0.83),
			]
			add_lathe(root, shade_prof, Vector3.ZERO, teal_glass_mat, 22)
			add_torus(root, 0.39, 0.43, Vector3(0.0, 0.47, 0.0), brass_mat)
			add_sphere(root, 0.055, Vector3(0.0, 0.85, 0.0), brass_mat)
		"grandfather_clock_1895":
			# Molded walnut tall-case clock with arched crown pediment, glass door & brass pendulum
			add_box(root, Vector3(0.64, 0.24, 0.44), Vector3(0.0, 0.12, 0.0), walnut_mat)
			add_box(root, Vector3(0.52, 1.18, 0.36), Vector3(0.0, 0.82, 0.0), walnut_mat)
			add_box(root, Vector3(0.62, 0.38, 0.42), Vector3(0.0, 1.48, 0.0), walnut_mat)
			add_cyl(root, 0.26, 0.26, 0.42, Vector3(0.0, 1.66, 0.0), walnut_mat, Vector3(90.0, 0.0, 0.0))
			add_cyl(root, 0.20, 0.20, 0.05, Vector3(0.0, 1.46, -0.21), cream_mat, Vector3(90.0, 0.0, 0.0))
			add_torus(root, 0.18, 0.21, Vector3(0.0, 1.46, -0.22), brass_mat, Vector3(90.0, 0.0, 0.0))
			add_cyl(root, 0.015, 0.015, 0.56, Vector3(0.0, 0.90, -0.19), brass_mat)
			add_cyl(root, 0.09, 0.09, 0.04, Vector3(0.0, 0.60, -0.19), brass_mat, Vector3(90.0, 0.0, 0.0))
		"vw_porcelain_dealership_sign_1961":
			# Classic Blue & Cream Porcelain Neon VW Dealership Roundel with actual VW bars!
			add_cyl(root, 0.54, 0.54, 0.10, Vector3(0.0, 0.60, 0.0), vw_blue_mat, Vector3(90.0, 0.0, 0.0))
			add_torus(root, 0.46, 0.52, Vector3(0.0, 0.60, -0.05), cream_mat, Vector3(90.0, 0.0, 0.0))
			add_box(root, Vector3(0.08, 0.42, 0.06), Vector3(-0.10, 0.68, -0.06), cream_mat, Vector3(0.0, 0.0, 22.0))
			add_box(root, Vector3(0.08, 0.42, 0.06), Vector3(0.10, 0.68, -0.06), cream_mat, Vector3(0.0, 0.0, -22.0))
			add_box(root, Vector3(0.08, 0.40, 0.06), Vector3(-0.18, 0.52, -0.06), cream_mat, Vector3(0.0, 0.0, -18.0))
			add_box(root, Vector3(0.08, 0.40, 0.06), Vector3(0.18, 0.52, -0.06), cream_mat, Vector3(0.0, 0.0, 18.0))
		"brass_miners_lantern_1888":
			var flame_mat := MaterialLibrary.make_toon(Color(1.0, 0.90, 0.42), 0.10, 0.0, false, 0.0, "grain", 1.0, 0.0, 0.3, Color(1.0, 0.80, 0.24), 2.5)
			var fount_prof: Array[Vector2] = [
				Vector2(0.0, 0.0), Vector2(0.24, 0.0), Vector2(0.26, 0.12), Vector2(0.19, 0.20), Vector2(0.0, 0.20),
			]
			add_lathe(root, fount_prof, Vector3.ZERO, brass_mat, 18)
			add_cyl(root, 0.15, 0.15, 0.34, Vector3(0.0, 0.37, 0.0), flame_mat, Vector3.ZERO, "", 16)
			for i in range(4):
				var ang := float(i) * (TAU / 4.0)
				add_cyl(root, 0.014, 0.014, 0.38, Vector3(cos(ang) * 0.19, 0.37, sin(ang) * 0.19), brass_mat, Vector3.ZERO, "", 8)
			var cap_prof: Array[Vector2] = [
				Vector2(0.24, 0.54), Vector2(0.18, 0.64), Vector2(0.09, 0.72), Vector2(0.0, 0.74),
			]
			add_lathe(root, cap_prof, Vector3.ZERO, brass_mat, 18)
			add_torus(root, 0.16, 0.185, Vector3(0.0, 0.72, 0.0), brass_mat, Vector3(90.0, 0.0, 0.0))
		"blue_ridge_amethyst_geode":
			var crystal_mat := MaterialLibrary.make_toon(Color(0.56, 0.28, 0.92), 0.16, 0.15, true, 0.008, "grain", 4.0, 0.06, 0.5, Color(0.50, 0.24, 0.88), 1.35)
			var stone_mat := MaterialLibrary.make_toon(Color(0.32, 0.30, 0.28), 0.92, 0.0, true, 0.010, "stone", 3.0, 0.10, 0.15)
			add_boulder(root, 0.34, Vector3(1.15, 0.85, 0.92), Vector3(0.0, 0.30, 0.0), stone_mat, 7)
			add_cyl(root, 0.02, 0.11, 0.48, Vector3(-0.10, 0.58, 0.02), crystal_mat, Vector3(0.0, 0.0, 18.0), "", 6)
			add_cyl(root, 0.02, 0.13, 0.58, Vector3(0.06, 0.64, 0.05), teal_glass_mat, Vector3(-12.0, 0.0, -14.0), "", 6)
			add_cyl(root, 0.02, 0.10, 0.42, Vector3(0.17, 0.52, -0.06), crystal_mat, Vector3(14.0, 0.0, -24.0), "", 6)
			add_cyl(root, 0.015, 0.08, 0.36, Vector3(-0.04, 0.50, -0.14), crystal_mat, Vector3(-20.0, 0.0, 6.0), "", 6)
		"ceremonial_star_tapestry":
			var cloth_mat := MaterialLibrary.make_toon(Color(0.80, 0.36, 0.20), 0.86, 0.0, true, 0.009, "fabric", 5.0, 0.09, 0.22)
			add_cyl(root, 0.03, 0.03, 1.02, Vector3(0.0, 1.00, 0.0), walnut_mat, Vector3(0.0, 0.0, 90.0))
			add_box(root, Vector3(0.84, 0.94, 0.05), Vector3(0.0, 0.52, 0.0), cloth_mat)
			add_box(root, Vector3(0.56, 0.56, 0.07), Vector3(0.0, 0.52, 0.0), teal_glass_mat, Vector3(0.0, 0.0, 45.0))
			add_torus(root, 0.12, 0.18, Vector3(0.0, 0.52, -0.04), brass_mat, Vector3(90.0, 0.0, 0.0))
		_:
			add_sphere(root, 0.26, Vector3(0.0, 0.28, 0.0), brass_mat)

	return root


static func build_donut_box() -> Node3D:
	## Iconic pink bakery box with popped lid and glazed/sprinkled torus donuts inside!
	var root := Node3D.new()
	var pink_box := MaterialLibrary.make_toon(Color(0.96, 0.62, 0.72), 0.72, 0.0, true, 0.009, "grain", 4.0, 0.04, 0.25, Color(0.95, 0.55, 0.68), 0.22)
	var donut_mat := MaterialLibrary.make_toon(Color(0.78, 0.50, 0.24), 0.58, 0.0, true, 0.006)
	var glaze_pink := MaterialLibrary.make_toon(Color(0.95, 0.45, 0.65), 0.24, 0.0, false)
	var glaze_choc := MaterialLibrary.make_toon(Color(0.32, 0.18, 0.10), 0.24, 0.0, false)
	add_box(root, Vector3(0.64, 0.16, 0.52), Vector3(0.0, 0.08, 0.0), pink_box)
	add_box(root, Vector3(0.64, 0.03, 0.52), Vector3(0.0, 0.34, 0.26), pink_box, Vector3(-62.0, 0.0, 0.0))
	for i in range(4):
		var dx := -0.15 if i % 2 == 0 else 0.15
		var dz := -0.11 if i < 2 else 0.11
		add_torus(root, 0.045, 0.11, Vector3(dx, 0.19, dz), donut_mat)
		add_torus(root, 0.052, 0.105, Vector3(dx, 0.215, dz), glaze_pink if i % 2 == 0 else glaze_choc)
	return root


static func build_palm_tree() -> Node3D:
	## Gently curving segmented California coastal palm with coconuts & swaying multi-blade fronds!
	var root := Node3D.new()
	var trunk_mat := MaterialLibrary.make_surface("wood", Color(0.50, 0.37, 0.26), 0.90, 0.0, 0.9, 0.65)
	var frond_mat := MaterialLibrary.make_foliage(Color(0.22, 0.52, 0.22), Color(0.42, 0.68, 0.26), 0.14, 2.0, 0.55)
	var coconut_mat := MaterialLibrary.make_toon(Color(0.42, 0.28, 0.14), 0.85, 0.0, false)

	var cur_pos := Vector3.ZERO
	var lean_x := 0.06
	var seg_h := 1.08
	for s in range(6):
		var r_bot := lerpf(0.30, 0.17, float(s) / 6.0)
		var r_top := lerpf(0.27, 0.15, float(s) / 6.0)
		var seg_tilt := float(s) * 2.2
		add_cyl(root, r_top, r_bot, seg_h, cur_pos + Vector3(0.0, seg_h * 0.5, 0.0), trunk_mat, Vector3(seg_tilt * 0.5, 0.0, -seg_tilt), "", 12)
		cur_pos += Vector3(lean_x * float(s) * 0.38, seg_h * 0.96, lean_x * float(s) * 0.16)

	# Coconut cluster beneath crown
	for c in range(3):
		var ca := float(c) * (TAU / 3.0)
		add_sphere(root, 0.16, cur_pos + Vector3(cos(ca) * 0.20, -0.18, sin(ca) * 0.20), coconut_mat, Vector3(0.9, 1.15, 0.9), "", 10, 8)

	# 9 gracefully arching multi-segment palm fronds
	for i in range(9):
		var angle := float(i) * (TAU / 9.0)
		var pitch_offset := -0.12 if i % 2 == 0 else -0.34
		var frond_pivot := Node3D.new()
		frond_pivot.position = cur_pos + Vector3(0.0, 0.08, 0.0)
		frond_pivot.rotation = Vector3(0.0, -angle, pitch_offset)
		root.add_child(frond_pivot)

		add_capsule(frond_pivot, 0.08, 1.65, Vector3(0.75, 0.12, 0.0), frond_mat, Vector3(0.0, 0.0, 76.0))
		add_sphere(frond_pivot, 0.36, Vector3(1.10, 0.18, 0.0), frond_mat, Vector3(3.1, 0.16, 1.15), "", 12, 6)
		add_sphere(frond_pivot, 0.30, Vector3(2.25, -0.22, 0.0), frond_mat, Vector3(2.8, 0.14, 0.95), "", 10, 6)
		# Drooping tip
		var tip := add_sphere(frond_pivot, 0.22, Vector3(3.05, -0.78, 0.0), frond_mat, Vector3(2.0, 0.12, 0.65), "", 8, 5)
		tip.rotation_degrees.z = -38.0

	return root


static func build_hardwood_tree(autumn_tint: bool = false) -> Node3D:
	## Mature Blue Ridge foothill oak/maple tree with flared roots, branching boughs,
	## and rich multi-toned wind-swaying canopy clusters.
	var root := Node3D.new()
	var trunk_mat := MaterialLibrary.make_surface("wood", Color(0.36, 0.25, 0.16), 0.92, 0.0, 0.75, 0.70)
	var base_leaf := Color(0.78, 0.42, 0.14) if autumn_tint else Color(0.18, 0.45, 0.18)
	var tip_leaf := Color(0.94, 0.68, 0.22) if autumn_tint else Color(0.34, 0.64, 0.24)
	var canopy_mat := MaterialLibrary.make_foliage(base_leaf, tip_leaf, 0.11, 1.65, 0.45)
	var deep_canopy_mat := MaterialLibrary.make_foliage(base_leaf.darkened(0.18), tip_leaf.darkened(0.10), 0.10, 1.55, 0.45)

	# Flared rooted trunk + 3 visible ascending boughs
	var trunk_prof: Array[Vector2] = [
		Vector2(0.58, 0.0), Vector2(0.42, 0.65), Vector2(0.34, 2.2), Vector2(0.28, 4.2), Vector2(0.18, 4.8),
	]
	add_lathe(root, trunk_prof, Vector3.ZERO, trunk_mat, 12)
	add_cyl(root, 0.10, 0.18, 2.4, Vector3(0.75, 4.7, 0.45), trunk_mat, Vector3(14.0, 0.0, -32.0), "", 10)
	add_cyl(root, 0.10, 0.18, 2.3, Vector3(-0.78, 4.8, -0.40), trunk_mat, Vector3(-12.0, 0.0, 34.0), "", 10)
	add_cyl(root, 0.09, 0.16, 2.1, Vector3(0.10, 4.9, -0.82), trunk_mat, Vector3(-32.0, 0.0, 4.0), "", 10)

	# Lush layered foliage puffs (varied scale & tonal depth!)
	add_sphere(root, 2.45, Vector3(0.0, 6.4, 0.0), canopy_mat, Vector3(1.18, 0.88, 1.15), "", 16, 10)
	add_sphere(root, 1.85, Vector3(1.65, 5.5, 0.95), canopy_mat, Vector3(1.10, 0.84, 1.05), "", 14, 9)
	add_sphere(root, 1.75, Vector3(-1.55, 5.6, -0.85), deep_canopy_mat, Vector3(1.12, 0.86, 1.08), "", 14, 9)
	add_sphere(root, 1.65, Vector3(0.25, 5.7, -1.65), deep_canopy_mat, Vector3(1.05, 0.82, 1.02), "", 12, 8)
	add_sphere(root, 1.55, Vector3(-1.15, 5.4, 1.35), canopy_mat, Vector3(1.08, 0.80, 1.04), "", 12, 8)
	add_sphere(root, 1.45, Vector3(0.4, 7.6, -0.2), canopy_mat, Vector3(1.15, 0.78, 1.10), "", 12, 8)
	return root


static func build_pine_tree() -> Node3D:
	## Tall Appalachian evergreen pine with textured bark & 5 swaying tiered bough cones.
	var root := Node3D.new()
	var trunk_mat := MaterialLibrary.make_surface("wood", Color(0.34, 0.22, 0.14), 0.92, 0.0, 0.8, 0.65)
	var pine_mat := MaterialLibrary.make_foliage(Color(0.12, 0.34, 0.18), Color(0.22, 0.48, 0.24), 0.09, 1.45, 0.38)
	var pine_dark := MaterialLibrary.make_foliage(Color(0.09, 0.26, 0.15), Color(0.18, 0.40, 0.21), 0.08, 1.4, 0.38)

	add_cyl(root, 0.14, 0.36, 4.2, Vector3(0.0, 2.1, 0.0), trunk_mat, Vector3.ZERO, "", 12)
	var tiers := [
		[0.24, 2.35, 2.6, 3.3, pine_dark],
		[0.20, 2.00, 2.5, 4.7, pine_mat],
		[0.16, 1.65, 2.4, 6.0, pine_dark],
		[0.10, 1.25, 2.2, 7.2, pine_mat],
		[0.03, 0.82, 1.9, 8.3, pine_mat],
	]
	for t in tiers:
		add_cyl(root, t[0], t[1], t[2], Vector3(0.0, t[3], 0.0), t[4], Vector3.ZERO, "", 12)
	return root


static func build_rocking_chair() -> Node3D:
	## Classic Appalachian wooden rocking chair for Pappy's 1910 Farmhouse front porch.
	var root := Node3D.new()
	var wood_mat := MaterialLibrary.make_toon(Color(0.48, 0.28, 0.14), 0.78, 0.0, true, 0.008, "wood", 3.5, 0.10, 0.22)
	# Curved rockers
	for x_s in [-0.30, 0.30]:
		add_box(root, Vector3(0.05, 0.06, 0.96), Vector3(x_s, 0.04, 0.0), wood_mat)
		add_cyl(root, 0.025, 0.025, 0.46, Vector3(x_s, 0.28, -0.26), wood_mat, Vector3.ZERO, "", 10)
		add_cyl(root, 0.025, 0.025, 0.96, Vector3(x_s, 0.52, 0.24), wood_mat, Vector3(-8.0, 0.0, 0.0), "", 10)
		add_box(root, Vector3(0.06, 0.04, 0.56), Vector3(x_s, 0.64, -0.02), wood_mat)
	# Seat & backrest slats
	add_box(root, Vector3(0.64, 0.06, 0.56), Vector3(0.0, 0.46, 0.0), wood_mat)
	for sy in [0.68, 0.82, 0.96]:
		add_box(root, Vector3(0.58, 0.08, 0.04), Vector3(0.0, sy, 0.27), wood_mat, Vector3(-8.0, 0.0, 0.0))
	return root


static func build_vintage_streetlamp(with_light: bool = false) -> Node3D:
	## Mid-century wrought-iron California boulevard lamp with warm glowing globe.
	var root := Node3D.new()
	var iron_mat := MaterialLibrary.make_toon(Color(0.18, 0.22, 0.24), 0.48, 0.65, false)
	var globe_mat := MaterialLibrary.make_toon(Color(1.0, 0.94, 0.72), 0.12, 0.0, false, 0.0, "grain", 1.0, 0.0, 0.3, Color(1.0, 0.88, 0.52), 1.8)
	var base_prof: Array[Vector2] = [
		Vector2(0.30, 0.0), Vector2(0.26, 0.22), Vector2(0.16, 0.65), Vector2(0.09, 1.0),
	]
	add_lathe(root, base_prof, Vector3.ZERO, iron_mat, 12)
	add_cyl(root, 0.065, 0.095, 4.4, Vector3(0.0, 3.1, 0.0), iron_mat, Vector3.ZERO, "", 12)
	add_torus(root, 0.14, 0.22, Vector3(0.0, 5.26, 0.0), iron_mat)
	add_sphere(root, 0.24, Vector3(0.0, 5.52, 0.0), globe_mat, Vector3(1.0, 1.12, 1.0), "", 14, 10)
	if with_light:
		var l := OmniLight3D.new()
		l.light_color = Color(1.0, 0.86, 0.54)
		l.light_energy = 1.25
		l.omni_range = 14.0
		l.position = Vector3(0.0, 5.4, 0.0)
		root.add_child(l)
	return root


static func build_mailbox() -> Node3D:
	## Classic rounded rural aluminum mailbox on timber post with red flag.
	var root := Node3D.new()
	var post_mat := MaterialLibrary.make_surface("wood", Color(0.44, 0.30, 0.18), 0.90)
	var metal_mat := MaterialLibrary.make_toon(Color(0.76, 0.79, 0.82), 0.35, 0.72, true, 0.008)
	var flag_mat := MaterialLibrary.make_toon(Color(0.86, 0.18, 0.14), 0.55, 0.0, false)
	add_box(root, Vector3(0.14, 1.25, 0.14), Vector3(0.0, 0.625, 0.0), post_mat)
	add_box(root, Vector3(0.26, 0.14, 0.56), Vector3(0.0, 1.28, 0.0), metal_mat)
	add_cyl(root, 0.13, 0.13, 0.56, Vector3(0.0, 1.35, 0.0), metal_mat, Vector3(90.0, 0.0, 0.0), "", 14)
	add_box(root, Vector3(0.03, 0.24, 0.06), Vector3(0.15, 1.44, -0.10), flag_mat)
	return root
