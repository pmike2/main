#ifndef PATH_FINDER_TEST_H
#define PATH_FINDER_TEST_H

#include <string>
#include <vector>
#include <set>
#include <algorithm>
#include <map>

#include <OpenGL/gl3.h>
#include <glm/glm.hpp>

#include "gl_utils.h"
#include "input_state.h"
#include "font.h"
#include "gl_draw.h"
#include "graph.h"
#include "typedefs.h"
#include "thread.h"
#include "bbox_2d.h"
#include "repere.h"

#include "path_find_hpa.h"

#include "const.h"


struct GMOHPATest : public GridMovingObjectHPA {
	GMOHPATest();
	GMOHPATest(GridMovingObjectTypeHPA * type, pt_2d pos, pt_2d size, number speed);
	~GMOHPATest();


	bool _selected;
};


struct PathFinderHPATest {
	PathFinderHPATest();
	PathFinderHPATest(ScreenGL * screengl, time_point t);
	~PathFinderHPATest();

	void add_gmo(std::string type_name, pt_2d pos, pt_2d size, number speed);
	void delete_selected_gmos();
	void goto_selected_gmos(pt_2d target);
	
	void anim(time_point t);
	
	void draw_font();
	void draw_grid_centers();
	void draw_grid_edges();
	void draw_gmos();
	void draw_gmos_path();
	void draw_select();
	void draw();
	
	void update_font();
	void update_select();
	void update_grid_centers();
	void update_grid_edges();
	void update_gmos();
	void update_gmos_path();
	void update();
	
	bool mouse_button_down(InputState * input_state, time_point t);
	bool mouse_button_up(InputState * input_state, time_point t);
	bool mouse_motion(InputState * input_state, time_point t);
	bool key_down(InputState * input_state, SDL_Keycode key, time_point t);
	bool key_up(InputState * input_state, SDL_Keycode key, time_point t);


	std::vector<GMOHPATest *> _gmos;
	PathFinderHPA * _pf;
	GLDrawManager * _gl_draw_manager;
	Font * _font;
	ViewSystem * _view_system;
	Repere * _repere;
};


#endif
