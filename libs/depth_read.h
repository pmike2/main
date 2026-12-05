#ifndef DEPTH_READ_H
#define DEPTH_READ_H

#include <iostream>

#include <OpenGL/gl3.h>

#include "typedefs.h"
#include "gl_draw.h"


const uint DEFAULT_TEX_SIZE = 1024;


struct DepthRead {
	DepthRead();
	DepthRead(GLDrawManager * gl_draw_manager, uint window_width, uint window_height, uint tex_size = DEFAULT_TEX_SIZE);
	~DepthRead();
	void start_draw_in_texture();
	void end_draw_in_texture();
	void get(uint x, uint y);


	GLDrawManager * _gl_draw_manager;
	uint * _pbos;
	uint _fbo;
	uint _window_width, _window_height;
	uint _tex_width, _tex_height;
	GLsync _read_sync;
	float _depth;
	uint _pbo_idx;
	std::chrono::steady_clock::time_point _begin;
	std::chrono::steady_clock::time_point _end;
};


#endif
