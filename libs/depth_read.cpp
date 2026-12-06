#include "depth_read.h"


DepthRead::DepthRead() {

}


DepthRead::DepthRead(GLDrawManager * gl_draw_manager, uint window_width, uint window_height, DEPTH_NBITS depth_nbits, DEPTH_READ_MODE mode, bool verbose, uint tex_size) :
	_gl_draw_manager(gl_draw_manager), _window_width(window_width), _window_height(window_height), _tex_width(tex_size), 
	_depth_nbits(depth_nbits), _mode(mode), _verbose(verbose),
	_read_sync(0), _depth(0.0), _pbo_idx(0)
{
	glPixelStorei( GL_PACK_ALIGNMENT, 1 );
	
	if (_depth_nbits == DEPTH_16) {
		_internal_format = GL_DEPTH_COMPONENT16;
		_format = GL_DEPTH_COMPONENT;
		_type = GL_UNSIGNED_SHORT;
		_buffer_size = 2;
		_framebuffer_attachment = GL_DEPTH_ATTACHMENT;
	}
	else if (_depth_nbits == DEPTH_24) {
		_internal_format = GL_DEPTH_COMPONENT24;
		_format = GL_DEPTH_COMPONENT;
		_type = GL_UNSIGNED_INT;
		_buffer_size = 4;
		_framebuffer_attachment = GL_DEPTH_ATTACHMENT;
	}
	else if (_depth_nbits == DEPTH_24_STENCIL) {
		_internal_format = GL_DEPTH24_STENCIL8;
		_format = GL_DEPTH_STENCIL;
		_type = GL_UNSIGNED_INT_24_8;
		_buffer_size = 4;
		_framebuffer_attachment = GL_DEPTH_STENCIL_ATTACHMENT;
	}
	else if (_depth_nbits == DEPTH_32) {
		_internal_format = GL_DEPTH_COMPONENT32F;
		_format = GL_DEPTH_COMPONENT;
		_type = GL_FLOAT;
		_buffer_size = 4;
		_framebuffer_attachment = GL_DEPTH_ATTACHMENT;
	}

	// il faut adapter la hauteur de la texture au ratio de la fenetre ; 
	// tex height pas puissance de 2 pénalisant ?
	//_tex_height = _tex_width * _window_height / _window_width;
	_tex_height = tex_size;

	_gl_draw_manager->add_texture("depth_read_texture", GL_TEXTURE_2D,
		std::map<GLenum, int>{
			{GL_TEXTURE_MIN_FILTER, GL_NEAREST}, {GL_TEXTURE_MAG_FILTER, GL_NEAREST},
			{GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE}, {GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE}
		},
		//GL_DEPTH_COMPONENT32F, glm::uvec3(_tex_width, _tex_height, 0), GL_DEPTH_COMPONENT, GL_FLOAT);
		//GL_DEPTH24_STENCIL8, glm::uvec3(_tex_width, _tex_height, 0), GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8);
		//GL_DEPTH_COMPONENT16, glm::uvec3(_tex_width, _tex_height, 0), GL_DEPTH_COMPONENT, GL_UNSIGNED_SHORT);
		_internal_format, glm::uvec3(_tex_width, _tex_height, 0), _format, _type);

	glGenFramebuffers(1, &_fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, _fbo);
	glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, _framebuffer_attachment, GL_TEXTURE_2D, _gl_draw_manager->_texture_pool->get_texture("depth_read_texture")->_id, 0);
	
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		std::cerr << "DepthRead glCheckFramebufferStatus échec\n";
	}
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	_pbos = new uint[N_PBOS];
	glGenBuffers(N_PBOS, _pbos);
	for (uint i=0; i<N_PBOS; ++i) {
		glBindBuffer(GL_PIXEL_PACK_BUFFER, _pbos[i]);
		glBufferData(GL_PIXEL_PACK_BUFFER, _buffer_size, 0, GL_STREAM_READ);
	}
	glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
}


DepthRead::~DepthRead() {
	// TODO !
}


void DepthRead::get(uint x, uint y) {
	if (_mode == DEPTH_SYNC) {
		if (_read_sync != 0) {
			GLenum sync_status = glClientWaitSync(_read_sync, 0, 0);
			if (sync_status == GL_ALREADY_SIGNALED || sync_status == GL_CONDITION_SATISFIED) {
				if (_depth_nbits == DEPTH_16) {
					unsigned short x;
					glGetBufferSubData(GL_PIXEL_PACK_BUFFER, 0, _buffer_size, &x);
					_depth = x / 65536.0f; // 2**16
				}
				else if (_depth_nbits == DEPTH_24) {
					uint x;
					glGetBufferSubData(GL_PIXEL_PACK_BUFFER, 0, _buffer_size, &x);
					_depth = x / 4294967296.0f; // 2**32
				}
				else if (_depth_nbits == DEPTH_24_STENCIL) {
					uint x;
					glGetBufferSubData(GL_PIXEL_PACK_BUFFER, 0, _buffer_size, &x);
					x = x >> 8; // suppression 8 bits STENCIL
					_depth = x / 16777215.0f; // 2**24
				}
				else if (_depth_nbits == DEPTH_32) {
					glGetBufferSubData(GL_PIXEL_PACK_BUFFER, 0, _buffer_size, &_depth);
				}

				_read_sync = 0;
			}
		}

		if (_read_sync == 0) {
			glBindBuffer(GL_PIXEL_PACK_BUFFER, _pbos[0]);
			glBufferData(GL_PIXEL_PACK_BUFFER, _buffer_size, 0, GL_STREAM_READ);

			glBindFramebuffer(GL_FRAMEBUFFER, _fbo);
			_begin = std::chrono::steady_clock::now();
			glReadPixels(x, _window_height - y, 1, 1, _format, _type, 0);
			_end = std::chrono::steady_clock::now();

			glBindFramebuffer(GL_FRAMEBUFFER, 0);
			_read_sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
		}
	}

	else if (_mode == DEPTH_MULTIPLE_PBOS) {
		uint next_pbo_idx = _pbo_idx + 1;
		if (next_pbo_idx == N_PBOS) {
			next_pbo_idx = 0;
		}

		glBindFramebuffer(GL_FRAMEBUFFER, _fbo);

		glBindBuffer(GL_PIXEL_PACK_BUFFER, _pbos[_pbo_idx]);
		glBufferData(GL_PIXEL_PACK_BUFFER, _buffer_size, 0, GL_STREAM_READ);
		_begin = std::chrono::steady_clock::now();
		glReadPixels(x, _window_height - y, 1, 1, _format, _type, 0);
		
		_end = std::chrono::steady_clock::now();

		glBindBuffer(GL_PIXEL_PACK_BUFFER, _pbos[next_pbo_idx]);
		//glGetBufferSubData(GL_PIXEL_PACK_BUFFER, 0, 4, &_depth); // + lent que glMapBuffer
		
		if (_depth_nbits == DEPTH_16) {
			unsigned short * ptr = (unsigned short *)glMapBuffer(GL_PIXEL_PACK_BUFFER, GL_READ_ONLY);
			if (ptr) {
				_depth = *ptr / 65536.0f; // 2**16
				glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
			}
		}
		else if (_depth_nbits == DEPTH_24) {
			unsigned int * ptr = (unsigned int *)glMapBuffer(GL_PIXEL_PACK_BUFFER, GL_READ_ONLY);
			if (ptr) {
				_depth = *ptr / 16777215.0f; // 2**24
				glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
			}
		}
		else if (_depth_nbits == DEPTH_24_STENCIL) {
			unsigned int * ptr = (unsigned int *)glMapBuffer(GL_PIXEL_PACK_BUFFER, GL_READ_ONLY);
			if (ptr) {
				*ptr = *ptr >> 8; // suppression 8 bits STENCIL
				_depth = *ptr / 4294967296.0f; // 2**32
				glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
			}
		}
		else if (_depth_nbits == DEPTH_32) {
			float * ptr = (float *)glMapBuffer(GL_PIXEL_PACK_BUFFER, GL_READ_ONLY);
			if (ptr) {
				_depth = *ptr;
				glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
			}
		}

		glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
		glBindFramebuffer(GL_FRAMEBUFFER, 0);

		_pbo_idx++;
		if (_pbo_idx == N_PBOS) {
			_pbo_idx = 0;
		}
	}

	if (_verbose) {
		std::cout << "glReadPixels time = " << std::chrono::duration_cast<std::chrono::milliseconds>(_end - _begin).count() << " ms\n";
		std::cout << "depth = " << _depth << "\n";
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

