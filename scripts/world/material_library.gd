extends RefCounted
class_name MaterialLibrary
## Cached procedural NoiseTexture2D & stylized GTA comic-ink shader library.
## Gives characters, vintage VWs, architecture, foliage, and terrain rich tactile
## detail and painterly shading while staying lightweight on macOS Metal (Forward+).

static var _toon_shader: Shader = null
static var _outline_shader: Shader = null
static var _water_shader: Shader = null
static var _foliage_shader: Shader = null

static var _noise_cache: Dictionary = {}
static var _normal_cache: Dictionary = {}
static var _outline_cache: Dictionary = {}


static func _get_toon_shader() -> Shader:
	if _toon_shader == null:
		_toon_shader = load("res://shaders/comic_toon.gdshader") as Shader
	return _toon_shader


static func _get_outline_shader() -> Shader:
	if _outline_shader == null:
		_outline_shader = load("res://shaders/comic_outline.gdshader") as Shader
	return _outline_shader


static func _get_water_shader() -> Shader:
	if _water_shader == null:
		_water_shader = load("res://shaders/water_flow.gdshader") as Shader
	return _water_shader


static func _get_foliage_shader() -> Shader:
	if _foliage_shader == null:
		_foliage_shader = load("res://shaders/foliage_wind.gdshader") as Shader
	return _foliage_shader


static func get_noise_texture(kind: String, as_normal: bool = false) -> NoiseTexture2D:
	var cache: Dictionary = _normal_cache if as_normal else _noise_cache
	if cache.has(kind):
		return cache[kind] as NoiseTexture2D

	var noise := FastNoiseLite.new()
	noise.noise_type = FastNoiseLite.TYPE_SIMPLEX_SMOOTH
	noise.fractal_type = FastNoiseLite.FRACTAL_FBM
	noise.fractal_octaves = 3

	var tex := NoiseTexture2D.new()
	tex.seamless = true
	tex.width = 192
	tex.height = 192
	tex.as_normal_map = as_normal

	match kind:
		"wood":
			noise.seed = 1910
			noise.frequency = 0.045
			noise.fractal_octaves = 4
			noise.domain_warp_enabled = true
			noise.domain_warp_amplitude = 14.0
			tex.bump_strength = 4.5 if as_normal else 1.0
		"stone":
			noise.seed = 404
			noise.noise_type = FastNoiseLite.TYPE_CELLULAR
			noise.frequency = 0.055
			noise.cellular_return_type = FastNoiseLite.CELLULAR_RETURN_DISTANCE2_SUB
			tex.bump_strength = 7.0 if as_normal else 1.0
		"asphalt":
			noise.seed = 1965
			noise.noise_type = FastNoiseLite.TYPE_VALUE
			noise.frequency = 0.16
			noise.fractal_octaves = 4
			tex.bump_strength = 4.0 if as_normal else 1.0
		"grass":
			noise.seed = 2026
			noise.frequency = 0.032
			noise.fractal_octaves = 4
			tex.bump_strength = 3.0 if as_normal else 1.0
		"fabric":
			noise.seed = 77
			noise.noise_type = FastNoiseLite.TYPE_PERLIN
			noise.frequency = 0.12
			noise.fractal_octaves = 3
			tex.bump_strength = 2.5 if as_normal else 1.0
		"water":
			noise.seed = 888
			noise.noise_type = FastNoiseLite.TYPE_PERLIN
			noise.frequency = 0.042
			noise.fractal_octaves = 3
			tex.bump_strength = 2.0 if as_normal else 1.0
		_:
			# Subtle general painterly grain
			noise.seed = 1958
			noise.frequency = 0.055
			tex.bump_strength = 3.0 if as_normal else 1.0

	tex.noise = noise
	if not as_normal and kind != "water":
		var grad := Gradient.new()
		grad.set_color(0, Color(0.80, 0.80, 0.80, 1.0))
		grad.set_color(1, Color(1.0, 1.0, 1.0, 1.0))
		tex.color_ramp = grad
	cache[kind] = tex
	return tex


static func get_outline_pass(outline_width: float = 0.013, outline_color: Color = Color(0.09, 0.07, 0.11, 1.0)) -> ShaderMaterial:
	var key := "%.3f_%s" % [outline_width, outline_color.to_html()]
	if _outline_cache.has(key):
		return _outline_cache[key] as ShaderMaterial

	var om := ShaderMaterial.new()
	om.shader = _get_outline_shader()
	om.set_shader_parameter("outline_width", outline_width)
	om.set_shader_parameter("outline_color", outline_color)
	_outline_cache[key] = om
	return om


static func make_toon(
	color: Color,
	roughness: float = 0.65,
	metallic: float = 0.0,
	outlined: bool = true,
	outline_width: float = 0.012,
	noise_kind: String = "grain",
	noise_scale: float = 2.2,
	noise_strength: float = 0.07,
	rim_strength: float = 0.30,
	emission: Color = Color.BLACK,
	emission_energy: float = 0.0
) -> ShaderMaterial:
	var mat := ShaderMaterial.new()
	mat.shader = _get_toon_shader()
	mat.set_shader_parameter("albedo_color", color)
	mat.set_shader_parameter("detail_noise", get_noise_texture(noise_kind, false))
	mat.set_shader_parameter("use_detail_noise", noise_strength > 0.001)
	mat.set_shader_parameter("noise_scale", noise_scale)
	mat.set_shader_parameter("noise_strength", noise_strength)
	mat.set_shader_parameter("roughness_val", roughness)
	mat.set_shader_parameter("metallic_val", metallic)
	mat.set_shader_parameter("rim_strength", rim_strength)
	mat.set_shader_parameter("emission_color", emission)
	mat.set_shader_parameter("emission_energy", emission_energy)
	if outlined:
		mat.next_pass = get_outline_pass(outline_width)
	return mat


static func make_surface(
	kind: String,
	color: Color,
	roughness: float = 0.88,
	metallic: float = 0.0,
	uv_scale: float = 0.35,
	normal_scale: float = 0.45
) -> StandardMaterial3D:
	## Triplanar textured PBR material for architecture, terrain, roads, brick, timber & cliffs.
	var mat := StandardMaterial3D.new()
	mat.albedo_color = color
	mat.roughness = roughness
	mat.metallic = metallic
	mat.uv1_triplanar = true
	mat.uv1_world_triplanar = true
	mat.uv1_scale = Vector3(uv_scale, uv_scale, uv_scale)
	mat.detail_enabled = true
	mat.detail_blend_mode = BaseMaterial3D.BLEND_MODE_MUL
	mat.detail_albedo = get_noise_texture(kind, false)
	mat.detail_uv_layer = BaseMaterial3D.DETAIL_UV_1
	mat.normal_enabled = true
	mat.normal_texture = get_noise_texture(kind, true)
	mat.normal_scale = normal_scale
	return mat


static func make_glass(tint: Color = Color(0.28, 0.44, 0.56, 0.52), roughness: float = 0.08, metallic: float = 0.18) -> StandardMaterial3D:
	var mat := StandardMaterial3D.new()
	mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	mat.albedo_color = tint
	mat.roughness = roughness
	mat.metallic = metallic
	mat.rim_enabled = true
	mat.rim = 0.35
	mat.rim_tint = 0.65
	return mat


static func make_foliage(
	leaf_color: Color,
	tip_color: Color,
	wind_strength: float = 0.11,
	wind_speed: float = 1.85,
	height_influence: float = 0.65
) -> ShaderMaterial:
	var mat := ShaderMaterial.new()
	mat.shader = _get_foliage_shader()
	mat.set_shader_parameter("leaf_color", leaf_color)
	mat.set_shader_parameter("tip_color", tip_color)
	mat.set_shader_parameter("wind_strength", wind_strength)
	mat.set_shader_parameter("wind_speed", wind_speed)
	mat.set_shader_parameter("height_influence", height_influence)
	return mat


static func make_water(
	shallow_col: Color = Color(0.18, 0.72, 0.82, 0.88),
	deep_col: Color = Color(0.07, 0.34, 0.50, 0.94),
	flow_speed: Vector2 = Vector2(0.0, 0.45),
	wave_amp: float = 0.035,
	emission_strength: float = 0.42
) -> ShaderMaterial:
	var mat := ShaderMaterial.new()
	mat.shader = _get_water_shader()
	mat.set_shader_parameter("shallow_color", shallow_col)
	mat.set_shader_parameter("deep_color", deep_col)
	mat.set_shader_parameter("flow_speed", flow_speed)
	mat.set_shader_parameter("wave_amp", wave_amp)
	mat.set_shader_parameter("emission_strength", emission_strength)
	mat.set_shader_parameter("water_noise", get_noise_texture("water", false))
	return mat


static func set_material_albedo(mat: Material, new_color: Color) -> Material:
	## Safely duplicates and updates albedo color on either ShaderMaterial (toon) or StandardMaterial3D.
	if mat is ShaderMaterial:
		var dup := mat.duplicate() as ShaderMaterial
		dup.set_shader_parameter("albedo_color", new_color)
		return dup
	if mat is StandardMaterial3D:
		var dup := mat.duplicate() as StandardMaterial3D
		dup.albedo_color = new_color
		return dup
	return mat
