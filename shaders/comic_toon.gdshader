shader_type spatial;
render_mode blend_mix, depth_draw_opaque, cull_back;

uniform vec4 albedo_color : source_color = vec4(0.85, 0.85, 0.85, 1.0);
uniform sampler2D detail_noise : filter_linear_mipmap, repeat_enable;
uniform bool use_detail_noise = true;
uniform float noise_scale = 2.0;
uniform float noise_strength = 0.08;
uniform float roughness_val : hint_range(0.05, 1.0) = 0.65;
uniform float metallic_val : hint_range(0.0, 1.0) = 0.0;
uniform vec4 shadow_tint : source_color = vec4(0.28, 0.24, 0.36, 1.0);
uniform vec4 rim_color : source_color = vec4(1.0, 0.93, 0.78, 1.0);
uniform float rim_strength : hint_range(0.0, 1.5) = 0.28;
uniform float rim_power : hint_range(1.0, 8.0) = 3.2;
uniform float cel_smoothness : hint_range(0.01, 0.45) = 0.14;
uniform vec4 emission_color : source_color = vec4(0.0, 0.0, 0.0, 1.0);
uniform float emission_energy : hint_range(0.0, 6.0) = 0.0;

varying vec3 v_world_pos;
varying vec3 v_world_normal;

void vertex() {
	v_world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	v_world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
}

void fragment() {
	vec3 base = albedo_color.rgb;
	if (use_detail_noise) {
		// Triplanar-blended procedural grain so sculpted meshes never show stretched UVs
		vec3 blend = abs(v_world_normal);
		blend = pow(blend, vec3(4.0));
		blend /= max(blend.x + blend.y + blend.z, 0.0001);
		float nx = texture(detail_noise, v_world_pos.zy * noise_scale).r;
		float ny = texture(detail_noise, v_world_pos.xz * noise_scale).r;
		float nz = texture(detail_noise, v_world_pos.xy * noise_scale).r;
		float grain = ((nx * blend.x + ny * blend.y + nz * blend.z) - 0.90) * 4.5;
		base = clamp(base + vec3(grain * noise_strength), vec3(0.0), vec3(1.0));
		ROUGHNESS = clamp(roughness_val - grain * noise_strength * 0.6, 0.05, 1.0);
	} else {
		ROUGHNESS = roughness_val;
	}
	ALBEDO = base;
	METALLIC = metallic_val;
	if (emission_energy > 0.001) {
		EMISSION = emission_color.rgb * emission_energy;
	}
}

void light() {
	float ndl = dot(NORMAL, LIGHT);
	float atten = ATTENUATION;
	// Two-band painterly cel ramp with warm lit side and rich stylized shadow tint
	float lit_main = smoothstep(0.02 - cel_smoothness, 0.08 + cel_smoothness, ndl * atten);
	float lit_mid = smoothstep(-0.35, 0.25, ndl) * 0.35 + 0.65;
	vec3 shadow_col = ALBEDO * mix(shadow_tint.rgb, vec3(1.0), 0.32);
	vec3 lit_col = ALBEDO * lit_mid;
	vec3 diff = mix(shadow_col, lit_col, lit_main) * LIGHT_COLOR / PI;
	DIFFUSE_LIGHT += diff * (1.0 - METALLIC * 0.55);

	// Crisp graphic specular highlight (ideal for vintage VW paint, brass, and glass)
	vec3 half_vec = normalize(VIEW + LIGHT);
	float ndh = max(dot(NORMAL, half_vec), 0.0);
	float spec_exp = mix(96.0, 12.0, ROUGHNESS);
	float spec_raw = pow(ndh, spec_exp);
	float spec_step = smoothstep(0.35, 0.55, spec_raw) * (1.0 - ROUGHNESS * 0.82);
	vec3 spec_tint = mix(vec3(1.0), ALBEDO, METALLIC);
	SPECULAR_LIGHT += spec_tint * LIGHT_COLOR * spec_step * atten * 0.65;

	// Warm sunset comic-art rim light on lit edges
	if (rim_strength > 0.001) {
		float fresnel = pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), rim_power);
		float rim_mask = smoothstep(-0.1, 0.4, ndl) * atten;
		DIFFUSE_LIGHT += rim_color.rgb * fresnel * rim_mask * rim_strength * 0.35;
	}
}
