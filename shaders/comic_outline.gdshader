shader_type spatial;
render_mode cull_front, unshaded, depth_draw_opaque;

uniform vec4 outline_color : source_color = vec4(0.09, 0.07, 0.11, 1.0);
uniform float outline_width : hint_range(0.001, 0.06) = 0.014;
uniform float max_distance : hint_range(10.0, 140.0) = 65.0;

void vertex() {
	vec3 world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	float cam_dist = length(CAMERA_POSITION_WORLD - world_pos);
	float dist_scale = clamp(cam_dist * 0.08, 0.65, 2.2);
	float fade = 1.0 - smoothstep(max_distance * 0.65, max_distance, cam_dist);
	VERTEX += NORMAL * outline_width * dist_scale * fade;
}

void fragment() {
	ALBEDO = outline_color.rgb;
}
