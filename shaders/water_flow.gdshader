shader_type spatial;
render_mode blend_mix, depth_draw_always, cull_back;

uniform vec4 shallow_color : source_color = vec4(0.18, 0.72, 0.82, 0.90);
uniform vec4 deep_color : source_color = vec4(0.07, 0.34, 0.50, 0.96);
uniform vec4 foam_color : source_color = vec4(0.88, 0.97, 1.0, 1.0);
uniform vec2 flow_speed = vec2(0.0, 0.45);
uniform float wave_amp : hint_range(0.0, 0.25) = 0.035;
uniform float wave_freq : hint_range(0.5, 10.0) = 2.6;
uniform float emission_strength : hint_range(0.0, 2.0) = 0.42;
uniform sampler2D water_noise : filter_linear_mipmap, repeat_enable;

varying vec3 v_world_pos;

void vertex() {
	v_world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	float w1 = sin(v_world_pos.x * wave_freq + TIME * 2.2);
	float w2 = cos(v_world_pos.z * wave_freq * 0.85 - TIME * 2.8);
	VERTEX.y += (w1 + w2) * 0.5 * wave_amp;
}

void fragment() {
	vec2 uv1 = UV * 3.5 + flow_speed * TIME;
	vec2 uv2 = UV * 5.2 - flow_speed.yx * TIME * 0.65;
	float n1 = texture(water_noise, uv1).r;
	float n2 = texture(water_noise, uv2).r;
	float ripple = (n1 + n2) * 0.5;

	float fresnel = pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 3.0);
	vec3 col = mix(deep_color.rgb, shallow_color.rgb, clamp(ripple * 1.15 + fresnel * 0.45, 0.0, 1.0));
	float foam = smoothstep(0.68, 0.82, ripple);
	col = mix(col, foam_color.rgb, foam * 0.65);

	ALBEDO = col;
	ROUGHNESS = 0.14;
	METALLIC = 0.08;
	ALPHA = mix(deep_color.a, 1.0, foam * 0.5 + fresnel * 0.3);
	EMISSION = col * emission_strength * (0.65 + ripple * 0.55);
}
