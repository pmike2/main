#version 410 core

uniform sampler2DArray fow_texture_array;
uniform float fow_active;
uniform vec4 fow_color;
uniform float fow_unwatched_mix;

uniform float idx_team;
uniform vec2 size;
uniform vec2 origin;


layout (triangles) in;
layout (triangle_strip, max_vertices = 3) out;


in VS_OUT {
	vec3 vertex_position;
	vec4 vertex_diffuse_color;
	vec3 vertex_normal_init;
	vec2 direction;
} gs_in[];


out GS_OUT {
	vec3 vertex_position;
	vec4 vertex_diffuse_color;
	vec3 vertex_normal_init;
	vec2 direction;
} gs_out;


void main() {
	float fow = texture(fow_texture_array, vec3((gs_in[0].vertex_position.x - origin.x) / size.x, (gs_in[0].vertex_position.y - origin.y) / size.y, idx_team)).r;
	fow = (1.0 - step(0.5, fow_active)) * 1.0 + step(0.5, fow_active) * fow;

	gl_Position = (1.0 - step(0.3, fow)) * vec4(0.0) + step(0.3, fow) * gl_in[0].gl_Position;
	gs_out.vertex_position = gs_in[0].vertex_position;
	gs_out.vertex_normal_init = gs_in[0].vertex_normal_init;
	gs_out.direction = gs_in[0].direction;
	gs_out.vertex_diffuse_color = (1.0 - step(0.7, fow)) * mix(gs_in[0].vertex_diffuse_color, vec4(fow_color.rgb, gs_in[0].vertex_diffuse_color.a), fow_unwatched_mix) + step(0.7, fow) * gs_in[0].vertex_diffuse_color;
	EmitVertex();
	
	gl_Position = (1.0 - step(0.3, fow)) * vec4(0.0) + step(0.3, fow) * gl_in[1].gl_Position;
	gs_out.vertex_position = gs_in[1].vertex_position;
	gs_out.vertex_normal_init = gs_in[1].vertex_normal_init;
	gs_out.direction = gs_in[1].direction;
	gs_out.vertex_diffuse_color = (1.0 - step(0.7, fow)) * mix(gs_in[1].vertex_diffuse_color, vec4(fow_color.rgb, gs_in[1].vertex_diffuse_color.a), fow_unwatched_mix) + step(0.7, fow) * gs_in[1].vertex_diffuse_color;
	EmitVertex();
	
	gl_Position = (1.0 - step(0.3, fow)) * vec4(0.0) + step(0.3, fow) * gl_in[2].gl_Position;
	gs_out.vertex_position = gs_in[2].vertex_position;
	gs_out.vertex_normal_init = gs_in[2].vertex_normal_init;
	gs_out.direction = gs_in[2].direction;
	gs_out.vertex_diffuse_color = (1.0 - step(0.7, fow)) * mix(gs_in[2].vertex_diffuse_color, vec4(fow_color.rgb, gs_in[2].vertex_diffuse_color.a), fow_unwatched_mix) + step(0.7, fow) * gs_in[2].vertex_diffuse_color;
	EmitVertex();
	
	EndPrimitive();
}
