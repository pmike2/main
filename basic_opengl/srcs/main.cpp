
#include <iostream>
#include <chrono>

#include <OpenGL/gl3.h>

#include <SDL2/SDL.h>

#include "repere.h"
#include "utile.h"
#include "gl_utils.h"
#include "gl_draw.h"
#include "input_state.h"
#include "typedefs.h"
#include "fps_count.h"
#include "depth_read.h"


// dimensions écran
const uint MAIN_WIN_WIDTH = 1024;
const uint MAIN_WIN_HEIGHT = 1024;
//const number GL_WIDTH = 15.0;
//const number GL_HEIGHT = GL_WIDTH * (number)(MAIN_WIN_HEIGHT) / (number)(MAIN_WIN_WIDTH);


//ScreenGL * screengl;
GLSDL * gl_sdl;
InputState * input_state;
FPSCount * fps_count;
ViewSystem * view_system;
GLDrawManager * gl_draw_manager;
Repere * repere;
DepthRead * depth_read;


void mouse_motion(int x, int y, int xrel, int yrel, time_point t) {
	uint mouse_state= SDL_GetMouseState(NULL, NULL);
	input_state->update_mouse(x, y, xrel, yrel, mouse_state & SDL_BUTTON_LMASK, mouse_state & SDL_BUTTON_MMASK, mouse_state & SDL_BUTTON_RMASK);

	//depth_read->get(input_state->_x, input_state->_y);
	//std::cout << "depth = " << depth_read->_depth << "\n";

	if (view_system->mouse_motion(input_state, t)) {
		return;
	}
}


void mouse_button_up(int x, int y, unsigned short button, time_point t) {
	uint mouse_state= SDL_GetMouseState(NULL, NULL);
	input_state->update_mouse(x, y, mouse_state & SDL_BUTTON_LMASK, mouse_state & SDL_BUTTON_MMASK, mouse_state & SDL_BUTTON_RMASK);

	if (view_system->mouse_button_up(input_state, t)) {
		return;
	}
}


void mouse_button_down(int x, int y, unsigned short button, time_point t) {
	uint mouse_state= SDL_GetMouseState(NULL, NULL);
	input_state->update_mouse(x, y, mouse_state & SDL_BUTTON_LMASK, mouse_state & SDL_BUTTON_MMASK, mouse_state & SDL_BUTTON_RMASK);

	if (view_system->mouse_button_down(input_state, t)) {
		return;
	}
}


void key_down(SDL_Keycode key, time_point t) {
	input_state->key_down(key);

	if (view_system->key_down(input_state, key, t)) {
		return;
	}
}


void key_up(SDL_Keycode key, time_point t) {
	input_state->key_up(key);

	if (view_system->key_up(input_state, key, t)) {
		return;
	}
}


void init() {
	srand(time(NULL));

	gl_sdl = new GLSDL("basic_opengl", MAIN_WIN_WIDTH, MAIN_WIN_HEIGHT, true, 32);
	//screengl = new ScreenGL(MAIN_WIN_WIDTH, MAIN_WIN_HEIGHT, GL_WIDTH, GL_HEIGHT);
	fps_count = new FPSCount(gl_sdl->_window);
	input_state = new InputState();

	view_system = new ViewSystem(MAIN_WIN_WIDTH, MAIN_WIN_HEIGHT);
	//view_system->set(pt_3d(10.0, 10.0, 0.0), M_PI * 0.25, M_PI * 0.25, 30.0);
	view_system->set_2d(20.0);

	gl_draw_manager = new GLDrawManager("../data/draw_context.json");

	repere = new Repere(gl_draw_manager, view_system);

	float data[] = {
		0.0, 0.0, 2.0               , 1.0, 0.0, 0.0, 1.0,
		5.0, 0.0, 2.0               , 1.0, 0.0, 0.0, 1.0,
		0.0, 5.0, 2.0               , 1.0, 0.0, 0.0, 1.0,
		5.0, 0.0, 2.0               , 1.0, 0.0, 0.0, 1.0,
		5.0, 5.0, 2.0               , 1.0, 0.0, 0.0, 1.0,
		0.0, 5.0, 2.0               , 1.0, 0.0, 0.0, 1.0
	};
	
	gl_draw_manager->set_data("test", 6, data);

	depth_read = new DepthRead(gl_draw_manager, MAIN_WIN_WIDTH, MAIN_WIN_HEIGHT, DEPTH_32, DEPTH_MULTIPLE_PBOS);
}


void d() {
	repere->draw();
	GLDrawContext * context = gl_draw_manager->get_context("test");
	context->activate();
	context->set_uniform("world2clip", glm::value_ptr(glm::mat4(view_system->_world2clip)));
	context->draw();
	context->deactivate();
}

void draw() {
	gl_sdl->clear();
	d();
	gl_sdl->swap_window();

	depth_read->start_draw_in_texture();
	d();
	depth_read->end_draw_in_texture();
	
	fps_count->add_frame();
}


void anim(time_point t) {
	depth_read->get(input_state->_x, input_state->_y);
	//std::cout << "depth = " << depth_read->_depth << "\n";
}


void idle(time_point t) {
	anim(t);
	draw();
	fps_count->update();
}


void main_loop() {
	SDL_Event event;
	bool done = false;

	while (!done) {
		time_point now = std::chrono::system_clock::now();
		
		while (SDL_PollEvent(&event)) {
			switch (event.type) {
				case SDL_MOUSEMOTION:
					mouse_motion(event.motion.x, event.motion.y, event.motion.xrel, event.motion.yrel, now);
					break;
					
				case SDL_MOUSEBUTTONUP:
					mouse_button_up(event.button.x, event.button.y, event.button.button, now);
					break;
					
				case SDL_MOUSEBUTTONDOWN:
					mouse_button_down(event.button.x, event.button.y, event.button.button, now);
					break;

				case SDL_KEYDOWN:
					if (event.key.keysym.sym == SDLK_ESCAPE) {
						done = true;
						break;
					}
					key_down(event.key.keysym.sym, now);
					break;
					
				case SDL_KEYUP:
					key_up(event.key.keysym.sym, now);
					break;
					
				case SDL_QUIT:
					done = true;
					break;
					
				default:
					break;
			}
		}
		
		idle(now);
	}
}


void clean() {
	delete repere;
	delete depth_read;
	delete gl_draw_manager;
	delete input_state;
	delete fps_count;
	//delete screengl;
	delete gl_sdl;
}


int main() {
	init();
	main_loop();
	clean();

	return 0;
}
