#version 410


uniform vec3 light_position;
uniform vec3 light_color;
uniform vec3 view_position;
uniform float angle;
uniform float amplitude;
uniform float freq;

uniform float fog_start;
uniform float fog_end;
uniform vec4 fog_color;
uniform float fog_active;

uniform float ambient_strength;
uniform float diffuse_strength;
uniform float specular_strength;
uniform float shininess;


in GS_OUT {
	vec3 vertex_position;
	vec4 vertex_diffuse_color;
} fs_in;

out vec4 frag_color;


void main(void) {
	vec2 direction = normalize(vec2(fs_in.vertex_position));
	float dist = length(vec2(fs_in.vertex_position));
	float x = amplitude * cos(freq * dist + angle);
	vec3 vertex_normal = normalize(vec3(0.0, 0.0, 1.0) + vec3(x * direction, 0.0));

	// ambient
	vec3 ambient = ambient_strength * light_color;

	// diffuse 
	vec3 light_direction = normalize(light_position - fs_in.vertex_position);
	float diff = max(dot(vertex_normal, light_direction), 0.0);
	vec3 diffuse = diffuse_strength * diff * light_color;

	// specular
	vec3 view_direction = normalize(view_position - fs_in.vertex_position);
	vec3 reflection_direction = reflect(-light_direction, vertex_normal);
	float spec = pow(max(dot(view_direction, reflection_direction), 0.0), shininess);
	vec3 specular = specular_strength * spec * light_color;
	
	vec3 result = (ambient + diffuse + specular) * vec3(fs_in.vertex_diffuse_color);

	// brouillard
	float fog_factor = (fog_end - length(view_position - fs_in.vertex_position)) / (fog_end - fog_start);
	fog_factor = clamp(fog_factor, 0.0, 1.0);
	fog_factor = 1.0 - step(0.5, fog_active) + step(0.5, fog_active) * fog_factor;
	result = mix(vec3(fog_color), result, fog_factor);

	frag_color = vec4(result, fs_in.vertex_diffuse_color.a);
}
