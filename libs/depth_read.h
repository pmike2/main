/*

Lecture depth dans buffer OpenGL

https://www.songho.ca/opengl/gl_pbo.html
https://gamedev.stackexchange.com/questions/169731/glreadpixels-with-gl-depth-component-into-pbo-is-slow
https://wikis.khronos.org/opengl/Image_Format#Depth_formats
https://stackoverflow.com/questions/18006299/quickly-read-values-from-the-depth-buffer

*/

#ifndef DEPTH_READ_H
#define DEPTH_READ_H

#include <iostream>

#include <OpenGL/gl3.h>

#include "typedefs.h"
#include "gl_draw.h"


const uint DEFAULT_TEX_SIZE = 1024;
const uint N_PBOS = 2;

enum DEPTH_NBITS {DEPTH_16, DEPTH_24, DEPTH_24_STENCIL, DEPTH_32};
enum DEPTH_READ_MODE {DEPTH_SYNC, DEPTH_MULTIPLE_PBOS};


struct DepthRead {
	DepthRead();
	DepthRead(GLDrawManager * gl_draw_manager, uint window_width, uint window_height, DEPTH_NBITS depth_nbits, DEPTH_READ_MODE mode, bool verbose = false, uint tex_size = DEFAULT_TEX_SIZE);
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
	number _depth;
	uint _pbo_idx;
	std::chrono::steady_clock::time_point _begin;
	std::chrono::steady_clock::time_point _end;
	
	DEPTH_NBITS _depth_nbits;
	GLenum _internal_format;
	GLenum _format;
	GLenum _type;
	uint _buffer_size;
	GLenum _framebuffer_attachment;

	DEPTH_READ_MODE _mode;

	bool _verbose;
};


#endif
