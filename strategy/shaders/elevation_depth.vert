#version 410 core


uniform mat4 world2clip_matrix;


layout(location=0) in vec3 position_in;


void main(void) {
	gl_Position = world2clip_matrix * vec4(position_in, 1.0);
}
