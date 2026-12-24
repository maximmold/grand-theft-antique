shader_type spatial;
render_mode blend_mix, depth_draw_opaque, cull_disabled;

uniform vec4 leaf_color : source_color = vec4(0.24, 0.52, 0.22, 1.0);
uniform vec4 tip_color : source_color = vec4(0.38, 0.66, 0.26, 1.0);
uniform float wind_strength : hint_range(0.0, 0.45) = 0.12;
uniform float wind_speed : hint_range(0.2, 6.0) = 1.9;
uniform float height_influence : hint_range(0.0, 2.0) = 0.65;
uniform vec4 shadow_tint : source_color = vec4(0.18, 0.26, 0.24, 1.0);

varying float v_grad;

void vertex() {
	vec3 wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	float phase = wp.x * 0.42 + wp.z * 0.37 + TIME * wind_speed;
	float sway_mask = clamp((VERTEX.y + 0.5) * height_influence, 0.0, 1.4);
	VERTEX.x += sin(phase) * wind_strength * sway_mask;
	VERTEX.z += cos(phase * 0.83) * wind_strength * 0.7 * sway_mask;
	v_grad = clamp(VERTEX.y * 0.5 + 0.5, 0.0, 1.0);
}

void fragment() {
	ALBEDO = mix(leaf_color.rgb, tip_color.rgb, v_grad * 0.65);
	ROUGHNESS = 0.82;
	METALLIC = 0.0;
}

void light() {
	float ndl = dot(NORMAL, LIGHT);
	float lit = smoothstep(-0.15, 0.30, ndl * ATTENUATION);
	// Warm leafy subsurface glow when sunlight hits foliage
	vec3 col = mix(ALBEDO * shadow_tint.rgb * 1.4, ALBEDO * 1.12, lit);
	DIFFUSE_LIGHT += col * LIGHT_COLOR / PI;
}
