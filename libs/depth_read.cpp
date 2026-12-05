#include "depth_read.h"


DepthRead::DepthRead() {

}


DepthRead::DepthRead(GLDrawManager * gl_draw_manager, uint window_width, uint window_height, uint tex_size) :
	_gl_draw_manager(gl_draw_manager), _window_width(window_width), _window_height(window_height), _tex_width(tex_size),
	_read_sync(0), _depth(0.0), _pbo_idx(0)
{
	// il faut adapter la hauteur de la texture au ratio de la fenetre ; 
	// tex height pas puissance de 2 pénalisant ?
	//_tex_height = _tex_width * _window_height / _window_width;
	_tex_height = tex_size;

	_gl_draw_manager->add_texture("depth_read_texture", GL_TEXTURE_2D,
		std::map<GLenum, int>{
			{GL_TEXTURE_MIN_FILTER, GL_NEAREST}, {GL_TEXTURE_MAG_FILTER, GL_NEAREST},
			{GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE}, {GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE}
		},
		GL_DEPTH_COMPONENT32F, glm::uvec3(_tex_width, _tex_height, 0), GL_DEPTH_COMPONENT, GL_FLOAT);

	glGenFramebuffers(1, &_fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, _fbo);
	glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, _gl_draw_manager->_texture_pool->get_texture("depth_read_texture")->_id, 0);
	
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		std::cerr << "DepthRead glCheckFramebufferStatus échec\n";
	}
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	_pbos = new uint[2];
	glGenBuffers(2, _pbos);
	glBindBuffer(GL_PIXEL_PACK_BUFFER, _pbos[0]);
	glBufferData(GL_PIXEL_PACK_BUFFER, 4, 0, GL_STREAM_READ);
	glBindBuffer(GL_PIXEL_PACK_BUFFER, _pbos[1]);
	glBufferData(GL_PIXEL_PACK_BUFFER, 4, 0, GL_STREAM_READ);
	glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
}


DepthRead::~DepthRead() {
	// TODO !
}


void DepthRead::get(uint x, uint y) {
	bool verbose = true;

	/*if (_read_sync != 0) {
		GLenum sync_status = glClientWaitSync(_read_sync, 0, 0);
		if (sync_status == GL_ALREADY_SIGNALED || sync_status == GL_CONDITION_SATISFIED) {
			glGetBufferSubData(GL_PIXEL_PACK_BUFFER, 0, 4, &_depth);
			_read_sync = 0;
		}
	}

	if (_read_sync == 0) {
		glBindBuffer(GL_PIXEL_PACK_BUFFER, _pbo);
		glBufferData(GL_PIXEL_PACK_BUFFER, 4, 0, GL_STREAM_READ);

		glBindFramebuffer(GL_FRAMEBUFFER, _fbo);
		_begin = std::chrono::steady_clock::now();
		glReadPixels(x, _window_height - y, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, 0);
		_end = std::chrono::steady_clock::now();

		if (verbose) {
			std::cout << "glReadPixels time = " << std::chrono::duration_cast<std::chrono::milliseconds>(_end - _begin).count() << " ms\n";
		}

		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		_read_sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
	}*/

	uint next_pbo_idx = _pbo_idx + 1;
	if (next_pbo_idx == 2) {
		next_pbo_idx = 0;
	}

	glBindFramebuffer(GL_FRAMEBUFFER, _fbo);

	glBindBuffer(GL_PIXEL_PACK_BUFFER, _pbos[_pbo_idx]);
	glBufferData(GL_PIXEL_PACK_BUFFER, 4, 0, GL_STREAM_READ);
	_begin = std::chrono::steady_clock::now();
	glReadPixels(x, _window_height - y, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, 0);
	_end = std::chrono::steady_clock::now();

	glBindBuffer(GL_PIXEL_PACK_BUFFER, _pbos[next_pbo_idx]);
	//glGetBufferSubData(GL_PIXEL_PACK_BUFFER, 0, 4, &_depth); // + lent que glMapBuffer
	
	float * ptr = (float *)glMapBuffer(GL_PIXEL_PACK_BUFFER, GL_READ_ONLY);
	if (ptr) {
		_depth = *ptr;
		glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
	}

	glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	_pbo_idx = 1 - _pbo_idx;

	if (verbose) {
		std::cout << "glReadPixels time = " << std::chrono::duration_cast<std::chrono::milliseconds>(_end - _begin).count() << " ms\n";
	}
}


void DepthRead::start_draw_in_texture() {
	glBindFramebuffer(GL_FRAMEBUFFER, _fbo);
	glViewport(0, 0, _tex_width, _tex_height);
	glClear(GL_DEPTH_BUFFER_BIT);
}


void DepthRead::end_draw_in_texture() {
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

