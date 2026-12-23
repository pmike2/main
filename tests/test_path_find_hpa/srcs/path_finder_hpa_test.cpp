#include "path_finder_hpa_test.h"


// GMOTest -----------------------------------------------------------------------------------------------
GMOTest::GMOTest() {

}


GMOTest::GMOTest(GridMovingObjectType * type, pt_2d pos, number speed) :
	GridMovingObject(type, pos), _selected(false)
{
	set_speed(speed);
}


GMOTest::~GMOTest() {
	
}


// PathFinderHPATest ----------------------------------------------------------------------------------------
PathFinderHPATest::PathFinderHPATest() {

}


PathFinderHPATest::PathFinderHPATest(ScreenGL * screengl, time_point t) {
	_gl_draw_manager = new GLDrawManager("../data/draw_context.json");
	
	_view_system = new ViewSystem(screengl->_screen_width, screengl->_screen_height);
	_view_system->set_2d(70.0);
	_view_system->constraint_theta(0.0);
	_view_system->constraint_phi(-1.0 * M_PI_2);
	_view_system->constraint_rho(10.0, 10000.0);

	_repere = new Repere(_gl_draw_manager, _view_system);

	uint n_ligs = uint(GRID_SIZE.y / GRID_RESOLUTION.y) + 1;
	uint n_cols = uint(GRID_SIZE.x / GRID_RESOLUTION.x) + 1;
	_pf = new PathFinderHPA(A_STAR_ANNOTED, GRID_ORIGIN, GRID_SIZE, n_ligs, n_cols, CLUSTER_SIZE, t);

	_pf->add_gmo_type("infantery", GRID_RESOLUTION.x * 1.5,
		std::map<std::string, number>{{"land", 0.0}, {"water", PATH_FIND_OBSTACLE_THRESH}, {"obstacle", PATH_FIND_OBSTACLE_THRESH}},
		std::map<std::string, number>{{"flat", 10.0}, {"down", 5.0}, {"up", 20.0}}
	);

	_pf->add_gmo_type("tank", GRID_RESOLUTION.x * 3.5,
		std::map<std::string, number>{{"land", 0.0}, {"water", PATH_FIND_OBSTACLE_THRESH}, {"obstacle", PATH_FIND_OBSTACLE_THRESH}},
		std::map<std::string, number>{{"flat", 10.0}, {"down", 5.0}, {"up", 20.0}}
	);

	_pf->add_gmo_type("boat", GRID_RESOLUTION.x * 3.5,
		std::map<std::string, number>{{"land", PATH_FIND_OBSTACLE_THRESH}, {"water", 0.0}, {"obstacle", PATH_FIND_OBSTACLE_THRESH}},
		std::map<std::string, number>{{"flat", 5.0}, {"down", PATH_FIND_OBSTACLE_THRESH}, {"up", PATH_FIND_OBSTACLE_THRESH}}
	);

	_pf->set_vertex("land");
	_pf->set_vertex(pt_2d(0.0), 0.5 * GRID_SIZE, "water");
	_pf->set_edge("flat");

	_pf->compute_abstract_graph();

	//std::cout << *_pf;

	_font = new Font(_gl_draw_manager, "../../../fonts/Silom.ttf", 48, screengl->_gl_width, screengl->_gl_height);
	_font->_z = 100.0f; // pour que l'affichage des infos se fassent par dessus le reste

	_current_type = "infantery";

	mouse_over_id = 0;

	update();

	// tests ----------------------------------------------------------------------------------------
	
	/*pt_2d pt = GRID_ORIGIN + 0.5 * GRID_RESOLUTION;
	//pt_2d dest = GRID_ORIGIN + GRID_SIZE - pt_2d(5.0);
	pt_2d dest = GRID_ORIGIN + number(CLUSTER_SIZE) * GRID_RESOLUTION + 0.5 * GRID_RESOLUTION;
	number speed = 0.04;
	add_gmo("infantery", pt, speed);
	_gmos[0]->_selected = true;*/

	for (uint i = 0; i<1000; ++i) {
		number speed = 0.04;
		pt_2d pt = rand_pt_2d(pt_2d(GRID_ORIGIN + 0.5 * GRID_RESOLUTION), pt_2d(GRID_ORIGIN + 0.2 * GRID_SIZE));
		GMOTest * gmo = add_gmo("infantery", pt, speed);
		gmo->_selected = true;
	}
	pt_2d dest = GRID_ORIGIN + GRID_SIZE - pt_2d(5.0);
	goto_selected_gmos(dest);
}


PathFinderHPATest::~PathFinderHPATest() {
	delete _pf;
}


GMOTest * PathFinderHPATest::add_gmo(std::string type_name, pt_2d pos, number speed) {
	GridMovingObjectType * type = _pf->get_gmo_type(type_name);
	uint id = _pf->pt2closest_id(pos);
	pt_2d center = _pf->id2pt_2d(id);
	GMOTest * gmo = new GMOTest(type, center, speed);
	_pf->init_gmo(gmo);
	_gmos.push_back(gmo);
	return gmo;
}


void PathFinderHPATest::delete_selected_gmos() {
	_gmos.erase(std::remove_if(_gmos.begin(), _gmos.end(), [](GMOTest * gmo) { return gmo->_selected; }), _gmos.end());
}


void PathFinderHPATest::goto_selected_gmos(pt_2d target) {
	std::vector<GridMovingObject *> selected_gmos;
	for (auto & gmo : _gmos) {
		if (gmo->_selected) {
			//_pf->goto_gmo(gmo, target, true);
			selected_gmos.push_back(gmo);
		}
	}
	_pf->goto_gmo(selected_gmos, target, true);
}


void PathFinderHPATest::set_current_type(std::string name) {
	_current_type = name;
	update_abstract_graph();
	update_clusters_paths();
	update_entrances();
}


void PathFinderHPATest::anim(time_point t) {
	_view_system->anim(t);

	std::vector<GridMovingObject *> base_gmos;
	for (auto & gmo : _gmos) {
		base_gmos.push_back((GridMovingObject *)(gmo));
	}
	_pf->anim_gmos(base_gmos, t);

	update_select();
	update_gmos();
	update_gmos_path();
	update_font();
}


void PathFinderHPATest::draw_font() {
	_font->draw_3d(_view_system->_world2clip);
	_font->draw();
}


void PathFinderHPATest::draw_grid_centers() {
	GLDrawContext * context = _gl_draw_manager->get_context("grid_centers");
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(_view_system->_world2clip)));
	context->set_uniform("z", Z_CENTER);
	context->draw();
	context->deactivate();
}


void PathFinderHPATest::draw_grid_edges() {
	GLDrawContext * context = _gl_draw_manager->get_context("grid_edges");
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(_view_system->_world2clip)));
	context->set_uniform("z", Z_EDGE);
	context->draw();
	context->deactivate();
}


void PathFinderHPATest::draw_gmos() {
	GLDrawContext * context = _gl_draw_manager->get_context("gmos");
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(_view_system->_world2clip)));
	context->set_uniform("z", Z_GMO);
	context->draw();
	context->deactivate();
}


void PathFinderHPATest::draw_gmos_path() {
	GLDrawContext * context = _gl_draw_manager->get_context("gmos_path");
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(_view_system->_world2clip)));
	context->set_uniform("z", Z_GMO_PATH);
	context->set_uniform("thickness", 6.0f);
	context->set_uniform("viewport_size", glm::value_ptr(glm::vec2(float(_view_system->_screen_width), float(_view_system->_screen_height))));
	context->draw();
	context->deactivate();
}


void PathFinderHPATest::draw_select() {
	GLDrawContext * context= _gl_draw_manager->get_context("select");
	context->activate();
	// pour que l'affichage du rectangle de sélection se fassent par dessus le reste
	context->set_uniform("z", -1.0f);
	context->set_uniform("thickness", 7.0f);
	context->set_uniform("viewport_size", glm::value_ptr(glm::vec2(float(_view_system->_screen_width), float(_view_system->_screen_height))));
	context->draw();
	context->deactivate();
}


void PathFinderHPATest::draw_entrances() {
	GLDrawContext * context = _gl_draw_manager->get_context("entrances");
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(_view_system->_world2clip)));
	context->set_uniform("z", Z_ENTRANCES);
	context->draw();
	context->deactivate();
}


void PathFinderHPATest::draw_clusters() {
	GLDrawContext * context = _gl_draw_manager->get_context("clusters");
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(_view_system->_world2clip)));
	context->set_uniform("z", Z_CLUSTER);
	context->set_uniform("thickness", 6.0f);
	context->set_uniform("viewport_size", glm::value_ptr(glm::vec2(float(_view_system->_screen_width), float(_view_system->_screen_height))));
	context->draw();
	context->deactivate();
}


void PathFinderHPATest::draw_clusters_paths() {
	GLDrawContext * context = _gl_draw_manager->get_context("clusters_paths");
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(_view_system->_world2clip)));
	context->set_uniform("z", Z_CLUSTER_PATH);
	context->set_uniform("thickness", 2.0f);
	context->set_uniform("viewport_size", glm::value_ptr(glm::vec2(float(_view_system->_screen_width), float(_view_system->_screen_height))));
	context->draw();
	context->deactivate();
}


void PathFinderHPATest::draw_abstract_graph() {
	GLDrawContext * context = _gl_draw_manager->get_context("abstract_graph");
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(_view_system->_world2clip)));
	context->set_uniform("z", Z_ABSTRACT_PATH);
	context->set_uniform("thickness", 2.0f);
	context->set_uniform("viewport_size", glm::value_ptr(glm::vec2(float(_view_system->_screen_width), float(_view_system->_screen_height))));
	context->draw();
	context->deactivate();
}


void PathFinderHPATest::draw() {
	_repere->draw();
	draw_grid_centers();
	draw_grid_edges();
	draw_gmos();
	draw_gmos_path();
	draw_select();
	draw_font();
	draw_entrances();
	draw_clusters();
	draw_clusters_paths();
	draw_abstract_graph();
}


void PathFinderHPATest::update_font() {
	std::vector<Text3D> texts_3d;
	for (auto & gmo : _gmos) {
		texts_3d.push_back(Text3D(std::to_string(gmo->_id), glm::vec3(gmo->_aabb_gmo->_pos.x + 0.1 * gmo->_aabb_gmo->_size.x, gmo->_aabb_gmo->_pos.y + 0.1 * gmo->_aabb_gmo->_size.y, Z_FONT), 0.02, glm::vec4(0.7f, 0.6f, 0.5f, 1.0f)));
	}
	_font->set_text(texts_3d);

	std::vector<Text> texts_2d;

	texts_2d.push_back(Text("current_type = " + _current_type + " ; n_grid_size = " + std::to_string(_pf->get_gmo_type(_current_type)->_n_grid_size), glm::vec2(-4.5, -4.7), 0.003, glm::vec4(0.9f, 0.9f, 0.9f, 1.0f)));

	AStarVertexData * vertex_data = _pf->get_vertex_data(mouse_over_id);

	int_pair p = _pf->id2col_lig(mouse_over_id);
	std::string s;
	s = "id=" + std::to_string(mouse_over_id);
	s+= " ; col_lig=(" + std::to_string(p.first) + " ; " + std::to_string(p.second) + ")";
	s += " ; type=" + vertex_data->_type;
	s += " ; changed=" + std::to_string(vertex_data->_changed);
	s += " ; clearance=";
	for (auto & c : vertex_data->_clearance) {
		s += c.first + "=" + std::to_string(c.second) + " ; ";
	}
	
	texts_2d.push_back(Text(s, glm::vec2(-4.5, 4.5), 0.003, glm::vec4(0.9f, 0.9f, 0.9f, 1.0f)));

	float y = 3.5;
	for (auto & entrance : entrances_over_id) {
		texts_2d.push_back(Text(entrance->_type->_name, glm::vec2(-4.5, y), 0.005, glm::vec4(0.9f, 0.9f, 0.9f, 1.0f)));
		y -= 0.5;
	}
	_font->set_text(texts_2d);
}


void PathFinderHPATest::update_select() {
	GLDrawContext * context= _gl_draw_manager->get_context("select");

	if (!_view_system->_rect_select->_is_active) {
		context->_active = false;
		return;
	}

	context->_active = true;
	context->_n_pts = 8;

	float * data = new float[context->data_size()];
	pt_2d pt_min = _view_system->_rect_select->_gl_origin;
	pt_2d pt_max = _view_system->_rect_select->_gl_moving;
	pt_2d pts[8] = {
		pt_2d(pt_min.x, pt_min.y), pt_2d(pt_max.x, pt_min.y),
		pt_2d(pt_max.x, pt_min.y), pt_2d(pt_max.x, pt_max.y),
		pt_2d(pt_max.x, pt_max.y), pt_2d(pt_min.x, pt_max.y),
		pt_2d(pt_min.x, pt_max.y), pt_2d(pt_min.x, pt_min.y)
	};
	float * ptr = data;
	for (uint i=0; i<8; ++i) {
		ptr[0] = float(pts[i].x);
		ptr[1] = float(pts[i].y);
		ptr[2] = float(SELECT_COLOR.r);
		ptr[3] = float(SELECT_COLOR.g);
		ptr[4] = float(SELECT_COLOR.b);
		ptr[5] = float(SELECT_COLOR.a);
		ptr += 6;
	}

	context->set_data(data);
	delete[] data;
}


void PathFinderHPATest::update_grid_centers() {
	GLDrawContext * context= _gl_draw_manager->get_context("grid_centers");

	context->_n_pts = _pf->_n_ligs * _pf->_n_cols * 6;

	float * data = new float[context->data_size()];
	float * ptr = data;

	for (uint lig=0; lig<_pf->_n_ligs; lig++) {
		for (uint col=0; col<_pf->_n_cols; col++) {
			pt_2d center = _pf->col_lig2pt_2d(col, lig);

			pt_2d pt1 = center + pt_2d(-1.0 * _pf->_resolution.x * GRID_CENTER_SIZE_RATIO, -1.0 * _pf->_resolution.y * GRID_CENTER_SIZE_RATIO);
			pt_2d pt2 = center + pt_2d(1.0 * _pf->_resolution.x * GRID_CENTER_SIZE_RATIO, -1.0 * _pf->_resolution.y * GRID_CENTER_SIZE_RATIO);
			pt_2d pt3 = center + pt_2d(1.0 * _pf->_resolution.x * GRID_CENTER_SIZE_RATIO, 1.0 * _pf->_resolution.y * GRID_CENTER_SIZE_RATIO);
			pt_2d pt4 = center + pt_2d(-1.0 * _pf->_resolution.x * GRID_CENTER_SIZE_RATIO, 1.0 * _pf->_resolution.y * GRID_CENTER_SIZE_RATIO);

			pt_2d pts[6] = {pt1, pt2, pt3, pt1, pt3, pt4};
			
			AStarVertexData * vertex_data = _pf->get_vertex_data(_pf->col_lig2id(col, lig));
			glm::vec4 vertex_color;
			
			/*if (vertex_data->_type == "land") {
				vertex_color = glm::vec4(0.3, 0.9, 0.3, 1.0);
			}
			else if (vertex_data->_type == "water") {
				vertex_color = glm::vec4(0.3, 0.3, 0.9, 1.0);
			}
			else if (vertex_data->_type == "obstacle") {
				vertex_color = glm::vec4(0.7, 0.7, 0.7, 1.0);
			}*/

			if (vertex_data->_clearance[_current_type] == 0) {
				vertex_color = glm::vec4(1.0, 0.0, 0.0, 1.0);
			}
			else {
				vertex_color = glm::vec4(0.0, float(vertex_data->_clearance[_current_type]) / float(GMO_TYPE_MAX_N_GRID_SIZE), 0.0, 1.0);
			}

			for (uint i=0; i<6; ++i) {
				ptr[0] = float(pts[i].x);
				ptr[1] = float(pts[i].y);
				ptr[2] = vertex_color.r;
				ptr[3] = vertex_color.g;
				ptr[4] = vertex_color.b;
				ptr[5] = vertex_color.a;
				ptr += 6;
			}
		}
	}

	context->set_data(data);
	delete[] data;
}


void PathFinderHPATest::update_grid_edges() {
	GLDrawContext * context= _gl_draw_manager->get_context("grid_edges");

	context->_n_pts = 0;
	_pf->_it_v= _pf->_vertices.begin();
	while (_pf->_it_v!= _pf->_vertices.end()) {
		_pf->_it_e= _pf->_it_v->second._edges.begin();
		while (_pf->_it_e!= _pf->_it_v->second._edges.end()) {
			context->_n_pts += 2;
			_pf->_it_e++;
		}
		_pf->_it_v++;
	}

	float * data = new float[context->data_size()];
	float * ptr = data;

	_pf->_it_v= _pf->_vertices.begin();
	while (_pf->_it_v!= _pf->_vertices.end()) {
		_pf->_it_e= _pf->_it_v->second._edges.begin();
		while (_pf->_it_e!= _pf->_it_v->second._edges.end()) {
			glm::vec4 edge_color;
			AStarEdgeData * edge_data = _pf->get_edge_data(_pf->_it_v->first, _pf->_it_e->first);
			if (edge_data->_type == "flat") {
				edge_color = glm::vec4(0.0, 1.0, 0.0, 1.0);
			}
			else {
				edge_color = glm::vec4(1.0, 0.0, 0.0, 1.0);
			}

			pt_3d & p1 = _pf->_it_v->second._pos;
			pt_3d & p2 = _pf->_vertices[_pf->_it_e->first]._pos;
			pt_3d p1b = p1 + (p2 - p1) * 0.1;
			pt_3d p_middle = (p1 + p2) * 0.5 - (p2 - p1) * 0.1;
			
			ptr[0] = float(p1b.x);
			ptr[1] = float(p1b.y);
			ptr[2] = edge_color.r;
			ptr[3] = edge_color.g;
			ptr[4] = edge_color.b;
			ptr[5] = edge_color.a;

			ptr[6] = float(p_middle.x);
			ptr[7] = float(p_middle.y);
			ptr[8] = edge_color.r;
			ptr[9] = edge_color.g;
			ptr[10] = edge_color.b;
			ptr[11] = edge_color.a;

			ptr += 12;
			
			_pf->_it_e++;
		}
		_pf->_it_v++;
	}

	context->set_data(data);
	delete[] data;
}


void PathFinderHPATest::update_gmos() {
	GLDrawContext * context= _gl_draw_manager->get_context("gmos");

	if (_gmos.size() == 0) {
		context->_active = false;
		return;
	}

	context->_active = true;
	context->_n_pts = _gmos.size() * 6;

	float * data = new float[context->data_size()];
	float * ptr = data;

	for (auto & gmo : _gmos) {
		pt_2d pts[6] = {
			gmo->_aabb_gmo->_pos, gmo->_aabb_gmo->_pos + pt_2d(gmo->_aabb_gmo->_size.x, 0.0), gmo->_aabb_gmo->_pos + gmo->_aabb_gmo->_size,
			gmo->_aabb_gmo->_pos, gmo->_aabb_gmo->_pos + gmo->_aabb_gmo->_size, gmo->_aabb_gmo->_pos + pt_2d(0.0, gmo->_aabb_gmo->_size.y)
		};
		
		glm::vec4 color;
		float alpha = 0.5;
		if (gmo->_selected) {
			color = glm::vec4(1.0, 1.0, 0.0, alpha);
		}
		else if (gmo->_gmo_status == GMO_IDLE) {
			color = glm::vec4(0.0, 0.2, 1.0, alpha);
		}
		else if (gmo->_gmo_status == GMO_MOVING) {
			color = glm::vec4(0.0, 0.8, 1.0, alpha);
		}
		else if (gmo->_gmo_status == GMO_WAITING) {
			color = glm::vec4(0.8, 0.2, 0.3, alpha);
		}
		
		for (uint i=0; i<6; ++i) {
			ptr[0] = float(pts[i].x);
			ptr[1] = float(pts[i].y);
			ptr[2] = color.r;
			ptr[3] = color.g;
			ptr[4] = color.b;
			ptr[5] = color.a;
			ptr += 6;
		}
	}

	context->set_data(data);
	delete[] data;
}


void PathFinderHPATest::update_gmos_path() {
	GLDrawContext * context= _gl_draw_manager->get_context("gmos_path");

	if (_gmos.size() == 0) {
		context->_active = false;
		return;
	}

	context->_n_pts = 0;
	for (auto & gmo : _gmos) {
		if (gmo->_path.empty()) {
			continue;
		}
		
		context->_n_pts += 2 * (gmo->_path.size() - 1);
	}
	
	if (context->_n_pts == 0) {
		context->_active = false;
		return;
	}

	context->_active = true;

	float * data = new float[context->data_size()];
	float * ptr = data;

	for (auto & gmo : _gmos) {
		if (gmo->_path.empty()) {
			continue;
		}

		for (uint i=0; i<gmo->_path.size() - 1; ++i) {
			pt_2d pt1 = _pf->id2pt_2d(gmo->_path[i]);
			pt_2d pt2 = _pf->id2pt_2d(gmo->_path[i + 1]);
			glm::vec4 color(0.7, 0.8, 0.9, 0.5);

			ptr[0] = float(pt1.x);
			ptr[1] = float(pt1.y);
			ptr[2] = color.r;
			ptr[3] = color.g;
			ptr[4] = color.b;
			ptr[5] = color.a;

			ptr[6] = float(pt2.x);
			ptr[7] = float(pt2.y);
			ptr[8] = color.r;
			ptr[9] = color.g;
			ptr[10] = color.b;
			ptr[11] = color.a;

			ptr += 12;
		}
	}

	context->set_data(data);
	delete[] data;
}


void PathFinderHPATest::update_entrances() {
	GLDrawContext * context= _gl_draw_manager->get_context("entrances");

	context->_active = true;
	context->_n_pts = 0;
	for (auto & cluster : _pf->_clusters) {
		for (auto & entrance : cluster->_entrances) {
			if (entrance->_type->_name != _current_type) {
				continue;
			}
			context->_n_pts += 6;
		}
	}

	float * data = new float[context->data_size()];
	float * ptr = data;

	for (auto & cluster : _pf->_clusters) {
		for (auto & entrance : cluster->_entrances) {
			if (entrance->_type->_name != _current_type) {
				continue;
			}

			pt_2d center = _pf->id2pt_2d(entrance->_id);

			pt_2d pt1 = center + pt_2d(-1.0 * _pf->_resolution.x * ENTRANCE_CENTER_SIZE_RATIO, -1.0 * _pf->_resolution.y * ENTRANCE_CENTER_SIZE_RATIO);
			pt_2d pt2 = center + pt_2d(1.0 * _pf->_resolution.x * ENTRANCE_CENTER_SIZE_RATIO, -1.0 * _pf->_resolution.y * ENTRANCE_CENTER_SIZE_RATIO);
			pt_2d pt3 = center + pt_2d(1.0 * _pf->_resolution.x * ENTRANCE_CENTER_SIZE_RATIO, 1.0 * _pf->_resolution.y * ENTRANCE_CENTER_SIZE_RATIO);
			pt_2d pt4 = center + pt_2d(-1.0 * _pf->_resolution.x * ENTRANCE_CENTER_SIZE_RATIO, 1.0 * _pf->_resolution.y * ENTRANCE_CENTER_SIZE_RATIO);

			pt_2d pts[6] = {pt1, pt2, pt3, pt1, pt3, pt4};

			glm::vec4 vertex_color;
			vertex_color = glm::vec4(1.0, 0.0, 0.0, 0.8);
			/*if (entrance->_type->_name == "infantery") {
				vertex_color = glm::vec4(1.0, 0.0, 0.0, 0.8);
			}
			else if (entrance->_type->_name == "tank") {
				vertex_color = glm::vec4(0.0, 1.0, 0.0, 0.8);
			}
			else if (entrance->_type->_name == "boat") {
				vertex_color = glm::vec4(0.0, 0.0, 1.0, 0.8);
			}*/

			for (uint i=0; i<6; ++i) {
				ptr[0] = float(pts[i].x);
				ptr[1] = float(pts[i].y);
				ptr[2] = vertex_color.r;
				ptr[3] = vertex_color.g;
				ptr[4] = vertex_color.b;
				ptr[5] = vertex_color.a;
				ptr += 6;
			}
		}
	}

	context->set_data(data);
	delete[] data;
}


void PathFinderHPATest::update_clusters() {
	GLDrawContext * context= _gl_draw_manager->get_context("clusters");

	context->_n_pts = 0;
	for (auto & cluster : _pf->_clusters) {
		context->_n_pts += 8;
	}
	
	float * data = new float[context->data_size()];
	float * ptr = data;

	for (auto & cluster : _pf->_clusters) {
		std::array<pt_2d, 4> pts = {
			cluster->_aabb->_pos - 0.1 * _pf->_resolution,
			cluster->_aabb->_pos + pt_2d(cluster->_aabb->_size.x, 0.0) + 0.1 * pt_2d(_pf->_resolution.x, -1.0 * _pf->_resolution.y),
			cluster->_aabb->_pos + cluster->_aabb->_size + 0.1 * _pf->_resolution,
			cluster->_aabb->_pos + pt_2d(0.0, cluster->_aabb->_size.y) + 0.1 * pt_2d(-1.0 * _pf->_resolution.x, _pf->_resolution.y)
		};

		for (uint i=0; i<4; ++i) {
			pt_2d pt1 = pts[i];
			pt_2d pt2 = pts[(i + 1) % 4];
			glm::vec4 color(0.2, 0.8, 0.9, 0.5);

			ptr[0] = float(pt1.x);
			ptr[1] = float(pt1.y);
			ptr[2] = color.r;
			ptr[3] = color.g;
			ptr[4] = color.b;
			ptr[5] = color.a;

			ptr[6] = float(pt2.x);
			ptr[7] = float(pt2.y);
			ptr[8] = color.r;
			ptr[9] = color.g;
			ptr[10] = color.b;
			ptr[11] = color.a;

			ptr += 12;
		}
	}

	context->set_data(data);
	delete[] data;
}


void PathFinderHPATest::update_clusters_paths() {
	GLDrawContext * context= _gl_draw_manager->get_context("clusters_paths");

	context->_n_pts = 0;
	for (auto & cluster : _pf->_clusters) {
		for (auto & path : cluster->_entrances_paths) {
			if (path.second->_path.empty() || path.second->_type->_name != _current_type) {
				continue;
			}
			context->_n_pts += 2 * (path.second->_path.size() - 1);
		}
	}
	
	if (context->_n_pts == 0) {
		context->_active = false;
		return;
	}

	float * data = new float[context->data_size()];
	float * ptr = data;

	for (auto & cluster : _pf->_clusters) {
		for (auto & path : cluster->_entrances_paths) {
			if (path.second->_path.empty() || path.second->_type->_name != _current_type) {
				continue;
			}

			for (uint i=0; i<path.second->_path.size() - 1; ++i) {
				pt_2d pt1 = _pf->id2pt_2d(path.second->_path[i]);
				pt_2d pt2 = _pf->id2pt_2d(path.second->_path[i + 1]);
				glm::vec4 color(0.2, 0.3, 0.9, 0.9);

				ptr[0] = float(pt1.x);
				ptr[1] = float(pt1.y);
				ptr[2] = color.r;
				ptr[3] = color.g;
				ptr[4] = color.b;
				ptr[5] = color.a;

				ptr[6] = float(pt2.x);
				ptr[7] = float(pt2.y);
				ptr[8] = color.r;
				ptr[9] = color.g;
				ptr[10] = color.b;
				ptr[11] = color.a;

				ptr += 12;
			}
		}
	}

	context->set_data(data);
	delete[] data;
}


void PathFinderHPATest::update_abstract_graph() {
	GLDrawContext * context= _gl_draw_manager->get_context("abstract_graph");

	context->_n_pts = 0;

	Graph * g = _pf->_abstract_graph;
	
	g->_it_v= g->_vertices.begin();
	while (g->_it_v!= g->_vertices.end()) {
		g->_it_e= g->_it_v->second._edges.begin();
		while (g->_it_e!= g->_it_v->second._edges.end()) {
			AStarEdgeData * edge_data = (AStarEdgeData *)(g->get_edge_data(g->_it_v->first, g->_it_e->first));
			if (edge_data->_weight.count(_current_type)) {
				context->_n_pts += 2;
			}
			g->_it_e++;
		}
		g->_it_v++;
	}
	
	if (context->_n_pts == 0) {
		context->_active = false;
		return;
	}

	float * data = new float[context->data_size()];
	float * ptr = data;

	glm::vec4 color(1.0, 1.0, 1.0, 0.7);

	g->_it_v= g->_vertices.begin();
	while (g->_it_v!= g->_vertices.end()) {
		GraphVertex & vertex = g->get_vertex(g->_it_v->first);
		g->_it_e= g->_it_v->second._edges.begin();
		while (g->_it_e!= g->_it_v->second._edges.end()) {
			GraphEdge & edge = g->get_edge(g->_it_v->first, g->_it_e->first);

			AStarEdgeData * edge_data = (AStarEdgeData *)(g->get_edge_data(g->_it_v->first, g->_it_e->first));
			if (edge_data->_weight.count(_current_type)) {
				pt_2d pt1 = pt_2d(edge._start->_pos);
				pt_2d pt2 = pt_2d(edge._end->_pos);

				ptr[0] = float(pt1.x);
				ptr[1] = float(pt1.y);
				ptr[2] = color.r;
				ptr[3] = color.g;
				ptr[4] = color.b;
				ptr[5] = color.a;

				ptr[6] = float(pt2.x);
				ptr[7] = float(pt2.y);
				ptr[8] = color.r;
				ptr[9] = color.g;
				ptr[10] = color.b;
				ptr[11] = color.a;

				ptr += 12;
			}

			g->_it_e++;
		}
		g->_it_v++;
	}

	context->set_data(data);
	delete[] data;
}


void PathFinderHPATest::update() {
	update_grid_centers();
	update_grid_edges();
	update_gmos();
	update_gmos_path();
	update_select();
	update_font();
	update_entrances();
	update_clusters();
	update_clusters_paths();
	update_abstract_graph();
}


bool PathFinderHPATest::mouse_button_down(InputState * input_state, time_point t) {
	if (input_state->_keys[SDLK_a]) {
		pt_2d pt = _view_system->screen2world(input_state->_x, input_state->_y, 0.0);
		number speed = 0.04;
		add_gmo("infantery", pt, speed);
		update_gmos();
		return true;
	}
	else if (input_state->_keys[SDLK_z]) {
		pt_2d pt = _view_system->screen2world(input_state->_x, input_state->_y, 0.0);
		number speed = 0.02;
		add_gmo("tank", pt, speed);
		update_gmos();
		return true;
	}
	else if (input_state->_keys[SDLK_e]) {
		pt_2d pt = _view_system->screen2world(input_state->_x, input_state->_y, 0.0);
		number speed = 0.02;
		add_gmo("boat", pt, speed);
		update_gmos();
		return true;
	}
	else if (input_state->_keys[SDLK_g]) {
		pt_2d pt = _view_system->screen2world(input_state->_x, input_state->_y, 0.0);
		goto_selected_gmos(pt);
	}

	if (_view_system->mouse_button_down(input_state, t)) {
		return true;
	}

	return false;
}


bool PathFinderHPATest::mouse_button_up(InputState * input_state, time_point t) {
	if (_view_system->mouse_button_up(input_state, t)) {
		//return true;
	}

	if (_view_system->_new_single_selection) {
		_view_system->_new_single_selection= false;
		for (auto & gmo : _gmos) {
			gmo->_selected = false;
			if (_view_system->single_selection_intersects_aabb_2d(gmo->_aabb_gmo)) {
				gmo->_selected = true;
			}
		}
	}
	else if (_view_system->_new_rect_selection) {
		_view_system->_new_rect_selection= false;
		for (auto & gmo : _gmos) {
			gmo->_selected = false;
			if (_view_system->intersects_aabb_2d(gmo->_aabb_gmo, true)) {
				gmo->_selected = true;
			}
		}
	}

	return false;
}
	

bool PathFinderHPATest::mouse_motion(InputState * input_state, time_point t) {
	pt_2d pt = _view_system->screen2world(input_state->_x, input_state->_y, 0.0);

	mouse_over_id = _pf->pt2closest_id(pt);
	entrances_over_id.clear();
	for (auto & cluster : _pf->_clusters) {
		for (auto & entrance : cluster->_entrances) {
			if (entrance->_id == mouse_over_id) {
				entrances_over_id.push_back(entrance);
			}
		}
	}

	if (input_state->_keys[SDLK_w]) {
		_pf->set_edge(pt, GRID_RESOLUTION, "flat");
		return true;
	}
	if (input_state->_keys[SDLK_x]) {
		_pf->set_edge(pt, GRID_RESOLUTION, "up");
		return true;
	}
	if (input_state->_keys[SDLK_b]) {
		_pf->set_vertex(pt, GRID_RESOLUTION, "land");
		return true;
	}
	if (input_state->_keys[SDLK_n]) {
		_pf->set_vertex(pt, GRID_RESOLUTION, "water");
		return true;
	}

	if (_view_system->mouse_motion(input_state, t)) {
		return true;
	}

	return false;
}


bool PathFinderHPATest::key_down(InputState * input_state, SDL_Keycode key, time_point t) {
	if (key == SDLK_KP_0) {
		_gl_draw_manager->switch_active("grid_centers");
		return true;
	}
	if (key == SDLK_KP_1) {
		_gl_draw_manager->switch_active("grid_edges");
		return true;
	}
	if (key == SDLK_KP_2) {
		_gl_draw_manager->switch_active("entrances");
		return true;
	}
	if (key == SDLK_KP_3) {
		_gl_draw_manager->switch_active("clusters");
		return true;
	}
	if (key == SDLK_KP_4) {
		_gl_draw_manager->switch_active("clusters_paths");
		return true;
	}
	if (key == SDLK_KP_5) {
		_gl_draw_manager->switch_active("abstract_graph");
		return true;
	}

	if (key == SDLK_t) {
		uint next_i = 0;
		for (uint i=0; i<_pf->_gmo_types.size(); ++i) {
			if (_pf->_gmo_types[i]->_name == _current_type) {
				if (i == _pf->_gmo_types.size() - 1) {
					next_i = 0;
				}
				else {
					next_i = i + 1;
				}
				break;
			}
		}
		set_current_type(_pf->_gmo_types[next_i]->_name);
		return true;
	}

	if (key == SDLK_d) {
		delete_selected_gmos();
		return true;
	}
	if (key == SDLK_c) {
		_pf->set_edge("flat");
		_pf->set_vertex("land");
		return true;
	}
	if (key == SDLK_r) {
		//_pf->randomize_edges(std::vector<std::string>{"land", "water", "obstacle"});
		return true;
	}
	if (key == SDLK_SPACE) {
		_pf->compute_abstract_graph();
		
		update_grid_edges();
		update_grid_centers();
		update_entrances();
		update_clusters_paths();
		update_abstract_graph();
		return true;
	}

	if (_view_system->key_down(input_state, key, t)) {
		return true;
	}

	return false;
}


bool PathFinderHPATest::key_up(InputState * input_state, SDL_Keycode key, time_point t) {
	if (_view_system->key_up(input_state, key, t)) {
		return true;
	}

	return false;
}
