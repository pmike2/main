#ifndef PATH_FINDER_TEST_H
#define PATH_FINDER_TEST_H

#include <string>
#include <vector>
#include <set>
#include <algorithm>
#include <map>

#include <OpenGL/gl3.h>
#include <glm/glm.hpp>

#include "utility/typedefs.h"
#include "utility/input_state.h"
#include "utility/font.h"
#include "opengl/gl_draw.h"
#include "opengl/gl_utils.h"
#include "geometry/bbox_2d.h"
#include "view/repere.h"
#include "pathfind/graph.h"
#include "pathfind/path_find_hpa.h"

#include "const.h"


struct GMOTest : public GridMovingObject {
	GMOTest();
	GMOTest(GridMovingObjectType * type, pt_2d pos, number speed);
	~GMOTest();


	bool _selected;
};


struct PathFinderHPATest {
	PathFinderHPATest();
	PathFinderHPATest(ScreenGL * screengl, time_point t);
	~PathFinderHPATest();

	GMOTest * add_gmo(std::string type_name, pt_2d pos, number speed);
	void delete_selected_gmos();
	void goto_selected_gmos(pt_2d target);
	void set_current_type(std::string name);
	
	void anim(time_point t);
	
	void draw_font();
	void draw_grid_centers();
	void draw_grid_edges();
	void draw_gmos();
	void draw_gmos_path();
	void draw_select();
	void draw_entrances();
	void draw_clusters();
	void draw_clusters_paths();
	void draw_abstract_graph();
	void draw();
	
	void update_font();
	void update_select();
	void update_grid_centers();
	void update_grid_edges();
	void update_gmos();
	void update_gmos_path();
	void update_entrances();
	void update_clusters();
	void update_clusters_paths();
	void update_abstract_graph();
	void update();
	
	bool mouse_button_down(InputState * input_state, time_point t);
	bool mouse_button_up(InputState * input_state, time_point t);
	bool mouse_motion(InputState * input_state, time_point t);
	bool key_down(InputState * input_state, SDL_Keycode key, time_point t);
	bool key_up(InputState * input_state, SDL_Keycode key, time_point t);


	std::vector<GMOTest *> _gmos;
	PathFinderHPA * _pf;
	GLDrawManager * _gl_draw_manager;
	Font * _font;
	ViewSystem * _view_system;
	Repere * _repere;
	
	uint mouse_over_id;
	std::vector<EntranceHPA *> entrances_over_id;
	std::string _current_type;
};


#endif
