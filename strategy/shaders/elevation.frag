#version 410

uniform sampler2DArray diffuse_texture;

uniform vec3 light_position;
uniform vec3 light_color;
uniform vec3 view_position;

uniform vec4 fow_color;
uniform float fow_unwatched_mix;

uniform float fog_start;
uniform float fog_end;
uniform vec4 fog_color;
uniform float fog_active;

uniform float ambient_strength;
uniform float diffuse_strength;
uniform float specular_strength;
uniform float shininess;


in vec3 vertex_position;
flat in vec4 vertex_color;
flat in vec3 vertex_normal;
in vec2 tex_coord;
flat in float tex_idx;
flat in float fow;

out vec4 frag_color;


void main(void) {
	vec4 sampled = texture(diffuse_texture, vec3(tex_coord, tex_idx));

	sampled = (1.0 - step(0.3, fow)) * fow_color
		+ step(0.3, fow) * (1.0 - step(0.7, fow)) * mix(sampled, fow_color, fow_unwatched_mix)
		+ step(0.7, fow) * sampled;

	// ambient
	vec3 ambient = ambient_strength * light_color * vec3(vertex_color);

	// diffuse
	vec3 light_direction = normalize(light_position - vertex_position);
	float diff = max(dot(vertex_normal, light_direction), 0.0);
	vec3 diffuse = diffuse_strength * diff * light_color;

	// specular
	vec3 view_direction = normalize(view_position- vertex_position);
	vec3 reflection_direction = reflect(-light_direction, vertex_normal);
	float spec = pow(max(dot(view_direction, reflection_direction), 0.0), shininess);
	vec3 specular = specular_strength * spec * light_color;
	
	vec3 result = (ambient + diffuse + specular) * vec3(sampled);
	//vec3 result = (ambient + diffuse + specular) * vec3(vertex_color);
	//vec3 result = (ambient + diffuse)* vec3(vertex_color);
	//vec3 result = (specular)* vec3(vertex_color);

	// brouillard
	float fog_factor = (fog_end - length(view_position - vertex_position)) / (fog_end - fog_start);
	fog_factor = clamp(fog_factor, 0.0, 1.0);
	fog_factor = 1.0 - step(0.5, fog_active) + step(0.5, fog_active) * fog_factor;
	result = mix(vec3(fog_color), result, fog_factor);
	
	frag_color = vec4(result, 1.0);
	//frag_color = vec4(1.0, 0.0, 0.0, 1.0);
}
