#include <iostream>
#include <sstream>

#include <glm/gtc/type_ptr.hpp>

#include "strategy.h"



StrategyConfig::StrategyConfig() {

}


// j'initialise pour faire propre mais normalement la plupart de ces valeurs seront écrasées lors de l'appel à ihm->callbacks
StrategyConfig::StrategyConfig(fs elevation_rand_dir) {
	_edit = false;
	_show_info = false;
	_units_paused = false;
	_fow_active = true;
	_play_mode = SELECT_UNIT;
	_edit_mode = ADD_ELEMENT;
	_unit_action_mode = WAIT;
	_visible_grid_type = ELEVATION;
	_add_unit_type = "infantery";
	_element_type = "tree";
	_add_barrier_type = "barrier_basic";
	_elevation_mode = ELEVATION_ZERO;
	_elevation_radius = 0.0;
	_elevation_factor = 0.0;
	_elevation_exponent = 0.0;
	_trees_dispersion = 0.0;
	_stones_dispersion = 0.0;
	_erase_radius = 0.0;
	_orientation = 0.0;
	_n_trees = 0;
	_n_stones = 0;
	_selected_team_idx = 0;

	for (auto & json_path : std::filesystem::directory_iterator(elevation_rand_dir)) {
		if (json_path.path().extension() == ".json") {
			_rand_configs[json_path.path().stem()] = new ElevationRandConfig(json_path);
		}
	}

	set_rand_config("default");
}


StrategyConfig::~StrategyConfig() {
	for (auto & cfg : _rand_configs) {
		delete cfg.second;
	}
	_rand_configs.clear();
}


void StrategyConfig::set_rand_config(std::string config_name) {
	if (_rand_configs.count(config_name)) {
		_current_rand_config = _rand_configs[config_name];
	}
	else {
		std::cerr << "StrategyConfig::set_rand_config : " << config_name << " non trouvé\n";
	}
}


// -------------------------------------------------
Strategy::Strategy() {

}


Strategy::Strategy(GLSDL * gl_sdl, ScreenGL * screengl, time_point t) :
	_gl_sdl(gl_sdl),
	_angle_lake(0.0), _angle_river(0.0), _angle_sea(0.0),
	_cursor_world_position(pt_3d(0.0)), _cursor_in_world(false), _cursor_hover_unit(NULL), _cursor_hover_ihm(false),
	_fow_ok(false), _add_unit_ok(false), _move_unit_ok(false), _attack_unit_ok(false), _add_barrier_ok(false)
{
	bool verbose = false;

	// --------------------------------------------------
	if (verbose) {
		std::cout << "init gl_draw_manager / view_system\n";
	}
	_gl_draw_manager = new GLDrawManager("../data/draw_context.json");

	_view_system = new ViewSystem(screengl->_screen_width, screengl->_screen_height);
	_view_system->set(pt_3d(10.0, 10.0, 0.0), M_PI * 0.25, M_PI * 0.25, 70.0);
	//_view_system->set_2d(30.0);
	_view_system->constraint_theta(M_PI * 0.1, M_PI * 0.4);
	_view_system->constraint_rho(30.0, 300.0);
	_view_system->constraint_target(MAP_ORIGIN, MAP_ORIGIN + MAP_SIZE);

	_scene_manager = new SceneManager(_view_system, new AABB_2D(MAP_ORIGIN - pt_2d(10.0), MAP_SIZE + pt_2d(10.0)));
	_scene_manager->_eye_dist_max = 50000.0;

	_repere = new Repere(_gl_draw_manager, _view_system);

	_config = new StrategyConfig("../data/elevation/rand_config");

	// --------------------------------------------------
	if (verbose) {
		std::cout << "creating map\n";
	}
	_map = new Map(
		"../data/unit_types", "../data/ammo_types", "../data/elements", "../data/explosions", "../data/barrier_types",
		MAP_ORIGIN, MAP_SIZE, PATH_RESOLUTION, ELEVATION_RESOLUTION, FOW_TEXTURE_SIZE, t, _scene_manager
	);

	if (verbose) {
		std::cout << "loading map\n";
	}
	
	//_map->randomize(_config->_current_rand_config);
	_map->clear();
	//_map->add_first_units2teams(t);
	//_map->load("../data/maps/map1", t);
	_map->add_n_rand_units(1000, t);

	zoom2first_unit_of_selected_team();

	// --------------------------------------------------
	if (verbose) {
		std::cout << "general setup\n";
	}

	_font = new Font(_gl_draw_manager, "../../fonts/Silom.ttf", 48, screengl->_gl_width, screengl->_gl_height);
	_font->_z = 100.0f; // pour que l'affichage des infos se fassent par dessus le reste

	_ihm = new GLIHM(_gl_draw_manager, screengl, "../data/ihm.json");

	add_fow();
	add_biomes();

	_overview = new OverView(_gl_draw_manager);

	// --------------------------------------------------
	if (verbose) {
		std::cout << "ajout modèles animés\n";
	}
	for (auto & unit_type : _map->_unit_types) {
		add_animated_model(unit_type.second->_model);
	}

	_scene_manager->anim();

	// DEPTH_16 est le seul qui ne cause pas un délai de plusieurs ms ?
	_depth_read = new DepthRead(_gl_draw_manager, screengl->_screen_width, screengl->_screen_height, DEPTH_16, DEPTH_MULTIPLE_PBOS, false);

	// --------------------------------------------------
	if (verbose) {
		std::cout << "set_ihm\n";
	}
	set_ihm();

	// --------------------------------------------------
	if (verbose) {
		std::cout << "update_all\n";
	}
	update_all(t);

	/*GLDrawContext * context = _gl_draw_manager->get_context("infantery");
	std::cout << *context << "\n";
	context->show_data(0);
	std::cout << "-------------\n";
	context->show_data(1);*/

	// --------------------------------------------------
	if (verbose) {
		std::cout << "fin init\n";
	}

	//_gl_draw_manager->set_verbose(true);
}


Strategy::~Strategy() {
	delete _map;
	delete _font;
	delete _config;
	delete _ihm;
	delete _overview;
	delete _repere;
	delete _view_system;
	delete _scene_manager;
	delete _depth_read;
	delete _gl_draw_manager;
}


void Strategy::add_fow() {
	_gl_draw_manager->add_texture("fow_texture_array", GL_TEXTURE_2D_ARRAY,
		std::map<GLenum, int>{
			{GL_TEXTURE_MIN_FILTER, GL_NEAREST}, {GL_TEXTURE_MAG_FILTER, GL_NEAREST},
			{GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE}, {GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE}
		},
		GL_RED, glm::uvec3(_map->_teams[0]->_fow->_n_cols, _map->_teams[0]->_fow->_n_ligs, _map->_teams.size()), GL_RED, GL_FLOAT);
}


void Strategy::add_animated_model(AnimatedObjModel * model) {
	GLDrawContext * context = _gl_draw_manager->get_context(model->_name);

	// partie statique
	model->_obj_data->update_data(std::vector<OBJDATA_DATA_ITEM>{OBJDATA_VERTEX, OBJDATA_NORMAL, OBJDATA_TEXTURE});
	context->_n_pts = model->_obj_data->_n_pts;
	context->set_data(model->_obj_data->_data, 0);

	_gl_draw_manager->add_texture_buffer(model->_name, "anim_buffer", GL_R32F, model->_buffer_texture_data_size * sizeof(float));
	_gl_draw_manager->set_texture_buffer_data(model->_name, "anim_buffer", model->_buffer_texture_data);
	
	_gl_draw_manager->add_texture(
		context->_name, "anim_idx", GL_TEXTURE_2D,
			std::map<GLenum, int>{
			{GL_TEXTURE_MIN_FILTER, GL_NEAREST}, {GL_TEXTURE_MAG_FILTER, GL_NEAREST},
			{GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER}, {GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER}
			},
		GL_RED, glm::uvec3(IDX_TEXTURE_DATA_SIZE, IDX_TEXTURE_DATA_SIZE, 0), GL_RED, GL_FLOAT
	);
	_gl_draw_manager->set_texture_data(context->_name, "anim_idx", model->_idx_texture_data);

	// on fait de la place en mémoire maintenant que model->_buffer_texture_data_size et model->_idx_texture_data ont été utilisées
	model->clean_texture_datas();

	std::vector<fs> diffuse_textures = model->_obj_data->get_diffuse_textures();
	_gl_draw_manager->add_texture(
		context->_name, "diffuse_texture", GL_TEXTURE_2D_ARRAY,
			std::map<GLenum, int>{
			{GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR}, {GL_TEXTURE_MAG_FILTER, GL_LINEAR},
			{GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER}, {GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER}
			},
		GL_RGBA, glm::uvec3(TEXTURE_SIZE, TEXTURE_SIZE, diffuse_textures.size()), GL_BGRA, GL_UNSIGNED_BYTE
	);
	_gl_draw_manager->set_texture_data(context->_name, "diffuse_texture", diffuse_textures);

	/*std::vector<fs> normal_textures = model->_obj_data->get_normal_textures();
	_gl_draw_manager->add_texture(
		context->_name, "normal_texture", GL_TEXTURE_2D_ARRAY,
			std::map<GLenum, int>{
			{GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR}, {GL_TEXTURE_MAG_FILTER, GL_LINEAR},
			{GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER}, {GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER}
			},
	GL_RGBA, glm::uvec3(TEXTURE_SIZE, TEXTURE_SIZE, diffuse_textures.size()), GL_BGRA, GL_UNSIGNED_BYTE
	);
	_gl_draw_manager->set_texture_data(context->_name, "normal_texture", normal_textures);*/
}


void Strategy::add_biomes() {
	GLDrawContext * context = _gl_draw_manager->get_context("elevation");
	std::vector<fs> elevation_diffuse_textures;
	
	for (auto & biome : _map->_elevation->_biomes) {
		elevation_diffuse_textures.push_back(biome->_diffuse_texture_path);
	}

	_gl_draw_manager->add_texture(
		context->_name, "diffuse_texture", GL_TEXTURE_2D_ARRAY,
			std::map<GLenum, int>{
			{GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR}, {GL_TEXTURE_MAG_FILTER, GL_LINEAR},
			{GL_TEXTURE_WRAP_S, GL_MIRRORED_REPEAT}, {GL_TEXTURE_WRAP_T, GL_MIRRORED_REPEAT}
			},
		GL_RGBA, glm::uvec3(TEXTURE_SIZE, TEXTURE_SIZE, elevation_diffuse_textures.size()), GL_BGRA, GL_UNSIGNED_BYTE
	);
	_gl_draw_manager->set_texture_data(context->_name, "diffuse_texture", elevation_diffuse_textures);
}


Team * Strategy::get_selected_team() {
	return _map->_teams[_config->_selected_team_idx];
}


void Strategy::zoom2first_unit_of_selected_team() {
	if (!get_selected_team()->empty()) {
		_view_system->set_target(pt_2d(get_selected_team()->get_first_active_unit()->_position));
	}
}


void Strategy::set_ihm() {
	_ihm->get_element("edit", "edit")->set_callback([this](){_config->_edit = true;}, [this](){_config->_edit = false;});
	
	_ihm->get_element("general_info", "show_info")->set_callback([this](){_config->_show_info = true;}, [this](){_config->_show_info = false;});
	_ihm->get_element("general_info", "units_paused")->set_callback(
		[this](){_config->_units_paused = true; _map->pause_all_units(true);},
		[this](){_config->_units_paused = false; _map->pause_all_units(false);}
	);

	for (auto & team_name : std::vector<std::string>{"Team1", "Team2"}) {
		_ihm->get_element("teams", team_name)->set_callback([this, team_name]() {
			_config->_selected_team_idx = _map->get_team_idx(team_name);
		});
	}

	for (auto & team_name : std::vector<std::string>{"Team1", "Team2"}) {
		_ihm->get_element("ia", team_name)->set_callback(
			[this, team_name]() {_map->get_team(team_name)->_ia = true;},
			[this, team_name]() {_map->get_team(team_name)->_ia = false;}
		);
	}

	_ihm->get_element("play_mode", "add_unit")->set_callback([this](){_config->_play_mode = ADD_UNIT;});
	_ihm->get_element("play_mode", "select_unit")->set_callback([this](){_config->_play_mode = SELECT_UNIT;});
	_ihm->get_element("play_mode", "action_unit")->set_callback([this](){_config->_play_mode = ACTION_UNIT;});
	_ihm->get_element("play_mode", "add_barrier")->set_callback([this](){_config->_play_mode = ADD_BARRIER;});
	
	_ihm->get_element("unit_action", "wait")->set_callback([this](){
		_config->_unit_action_mode = WAIT;
		for (auto & unit : get_selected_team()->get_selected_units()) {
			//unit->set_status(GMO_IDLE, UNIT_WATCHING);
		}
	});
	_ihm->get_element("unit_action", "watch")->set_callback([this](){
		_config->_unit_action_mode = WATCH;
		for (auto & unit : get_selected_team()->get_selected_units()) {
			unit->set_status(GMO_IDLE, UNIT_WATCHING);
		}
	});
	_ihm->get_element("unit_action", "destroy")->set_callback([this](){
		_config->_unit_action_mode = DESTROY;
		for (auto & unit : get_selected_team()->get_selected_units()) {
			//unit->set_hit_status(FINAL_HIT, _ihm->_current_t);
			unit->_hit_status = FINAL_HIT;
		}
	});
	_ihm->get_element("unit_action", "move")->set_callback([this](){_config->_unit_action_mode = MOVE;});
	_ihm->get_element("unit_action", "attack")->set_callback([this](){_config->_unit_action_mode = ATTACK;});

	_ihm->get_element("edit_mode", "add_element")->set_callback([this](){_config->_edit_mode = ADD_ELEMENT;});
	_ihm->get_element("edit_mode", "edit_elevation")->set_callback([this](){_config->_edit_mode = EDIT_ELEVATION;});
	_ihm->get_element("edit_mode", "erase")->set_callback([this](){_config->_edit_mode = ERASE;});

	for (auto & unit_type : std::vector<std::string>{"infantery", "tank", "helicopter", "boat", "submarine"}) {
		_ihm->get_element("units", unit_type)->set_callback([this, unit_type](){_config->_add_unit_type = unit_type;});
	}

	for (auto & element_type : std::vector<std::string>{"tree", "stone", "river", "lake"}) {
		_ihm->get_element("elements", element_type)->set_callback([this, element_type](){_config->_element_type = element_type;});
	}
	
	for (auto & barrier_type : std::vector<std::string>{"barrier_basic", }) {
		_ihm->get_element("barriers", barrier_type)->set_callback([this, barrier_type](){_config->_add_barrier_type = barrier_type;});
	}

	_ihm->get_element("tree_params", "n_trees")->set_callback([this](){
		GLIHMElement * element = _ihm->get_element("tree_params", "n_trees");
		GLIHMSlider * slider = (GLIHMSlider *)(element);
		_config->_n_trees = slider->_value;
	});

	_ihm->get_element("tree_params", "trees_dispersion")->set_callback([this](){
		GLIHMElement * element = _ihm->get_element("tree_params", "trees_dispersion");
		GLIHMSlider * slider = (GLIHMSlider *)(element);
		_config->_trees_dispersion = slider->_value;
	});

	_ihm->get_element("stone_params", "n_stones")->set_callback([this](){
		GLIHMElement * element = _ihm->get_element("stone_params", "n_stones");
		GLIHMSlider * slider = (GLIHMSlider *)(element);
		_config->_n_stones = slider->_value;
	});

	_ihm->get_element("stone_params", "stones_dispersion")->set_callback([this](){
		GLIHMElement * element = _ihm->get_element("stone_params", "stones_dispersion");
		GLIHMSlider * slider = (GLIHMSlider *)(element);
		_config->_stones_dispersion = slider->_value;
	});

	for (auto & elevation_mode : std::vector<ELEVATION_MODE>{ELEVATION_ZERO, ELEVATION_PLUS, ELEVATION_MINUS}) {
		_ihm->get_element("elevation", elevation_mode2str(elevation_mode))->set_callback([this, elevation_mode](){_config->_elevation_mode = elevation_mode;});
	}

	_ihm->get_element("edit_elevation_params", "elevation_radius")->set_callback([this](){
		GLIHMElement * element = _ihm->get_element("edit_elevation_params", "elevation_radius");
		GLIHMSlider * slider = (GLIHMSlider *)(element);
		_config->_elevation_radius = slider->_value;
	});
	
	_ihm->get_element("edit_elevation_params", "elevation_factor")->set_callback([this](){
		GLIHMElement * element = _ihm->get_element("edit_elevation_params", "elevation_factor");
		GLIHMSlider * slider = (GLIHMSlider *)(element);
		_config->_elevation_factor = slider->_value;
	});

	_ihm->get_element("edit_elevation_params", "elevation_exponent")->set_callback([this](){
		GLIHMElement * element = _ihm->get_element("edit_elevation_params", "elevation_exponent");
		GLIHMSlider * slider = (GLIHMSlider *)(element);
		_config->_elevation_exponent = slider->_value;
	});

	_ihm->get_element("erase_params", "erase_radius")->set_callback([this](){
		GLIHMElement * element = _ihm->get_element("erase_params", "erase_radius");
		GLIHMSlider * slider = (GLIHMSlider *)(element);
		_config->_erase_radius = slider->_value;
	});

	_ihm->get_element("global_edit", "randomize")->set_callback([this](){
		_config->_current_rand_config->reload();
		_map->randomize(_config->_current_rand_config);
		_map->anim(_ihm->_current_t, _config->_fow_active); // pour que les unit en statut UNIT_DESTROYED soient processées
		for (auto & team : _map->_teams) {
			team->clear_fow();
		}
		_map->add_first_units2teams(_ihm->_current_t);
		_map->save("../data/maps/last_map");
		zoom2first_unit_of_selected_team();
		update_all(_ihm->_current_t);
	});
	
	_ihm->get_element("global_edit", "clear")->set_callback([this](){
		_map->clear();
		_map->anim(_ihm->_current_t, _config->_fow_active); // pour que les unit en statut UNIT_DESTROYED soient processées
		for (auto & team : _map->_teams) {
			team->clear_fow();
		}
		_map->add_first_units2teams(_ihm->_current_t);
		_map->save("../data/maps/last_map");
		zoom2first_unit_of_selected_team();
		update_all(_ihm->_current_t);
	});
	
	for (auto & map_name : std::vector<std::string>{"map1", "map2", "map3", "map4", "map5"}) {
		_ihm->get_element("load_map", map_name)->set_callback([this, map_name](){
			_map->load("../data/maps/" + map_name, _ihm->_current_t);
			_map->save("../data/maps/last_map");
			zoom2first_unit_of_selected_team();
			update_all(_ihm->_current_t);
		});
	
		_ihm->get_element("save_map", map_name)->set_callback([this, map_name](){
			_map->save("../data/maps/" + map_name);
		});
	}
	
	for (auto & visu_type : std::vector<std::string>{"elevation", "grid", "bbox", "sea", "unit_life", "path"}) {
		_ihm->get_element("visu", visu_type)->set_callback(
			[this, visu_type](){_gl_draw_manager->set_active(visu_type);},
			[this, visu_type](){_gl_draw_manager->set_inactive(visu_type);}
		);
	}
	
	_ihm->get_element("visu", "elements")->set_callback(
		[this](){
			_gl_draw_manager->set_active("tree_stone");
			_gl_draw_manager->set_active("river");
			_gl_draw_manager->set_active("lake");
		},
		[this](){
			_gl_draw_manager->set_inactive("tree_stone");
			_gl_draw_manager->set_inactive("river");
			_gl_draw_manager->set_inactive("lake");
		}
	);
	
	_ihm->get_element("visu", "repere")->set_callback(
		[this](){
			_gl_draw_manager->set_active("repere");
			_gl_draw_manager->set_inactive("ground");
			_gl_draw_manager->set_active("box");
		},
		[this](){
			_gl_draw_manager->set_inactive("repere");
			_gl_draw_manager->set_inactive("ground");
			_gl_draw_manager->set_inactive("box");
		}
	);
	
	_ihm->get_element("visu", "units")->set_callback(
		[this](){
			for (auto & unit_type : _map->_unit_types) {
				_gl_draw_manager->set_active(unit_type.first);
			}
			for (auto & ammo_type : _map->_ammo_types) {
				_gl_draw_manager->set_active(ammo_type.first);
			}
			for (auto & barrier_type : _map->_barrier_types) {
				_gl_draw_manager->set_active(barrier_type.first);
			}
		},
		[this](){
			for (auto & unit_type : _map->_unit_types) {
				_gl_draw_manager->set_inactive(unit_type.first);
			}
			for (auto & ammo_type : _map->_ammo_types) {
				_gl_draw_manager->set_inactive(ammo_type.first);
			}
			for (auto & barrier_type : _map->_barrier_types) {
				_gl_draw_manager->set_inactive(barrier_type.first);
			}
		}
	);

	_ihm->get_element("visu", "fow")->set_callback(
		[this](){_config->_fow_active = true;},
		[this](){_config->_fow_active = false;}
	);
	
	for (auto & grid_type : std::vector<VISIBLE_GRID_TYPE>{ELEVATION, TERRAIN, UNITS_POSITION}) {
		_ihm->get_element("grid_type", visible_grid2str(grid_type))->set_callback([this, grid_type](){
			_config->_visible_grid_type = grid_type;
			update_grid();
		});
	}
	
	_ihm->all_callbacks(); // synchro de l'état de l'ihm avec l'état de strategy

	//std::cout << *_ihm << "\n";
}


void Strategy::draw_debug() {
	GLDrawContext * context = _gl_draw_manager->get_context("debug");
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(_view_system->_world2clip)));
	context->draw();
	context->deactivate();
}


void Strategy::draw_select() {
	GLDrawContext * context = _gl_draw_manager->get_context("select");
	context->activate();
	// pour que l'affichage du rectangle de sélection se fassent par dessus le reste
	context->set_uniform("z", -1.0f);
	context->set_uniform("thickness", 7.0f);
	context->set_uniform("viewport_size", glm::value_ptr(glm::vec2(float(_view_system->_screen_width), float(_view_system->_screen_height))));
	context->draw();
	context->deactivate();
}


void Strategy::draw_linear(std::string context_name) {
	GLDrawContext * context = _gl_draw_manager->get_context(context_name);
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(_view_system->_world2clip)));
	context->draw();
	context->deactivate();
}


void Strategy::draw_dash(std::string context_name, number dash_size, number gap_size, number thickness) {
	GLDrawContext * context = _gl_draw_manager->get_context(context_name);
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(_view_system->_world2clip)));
	context->set_uniform("dash_size", float(dash_size));
	context->set_uniform("gap_size", float(gap_size));
	context->set_uniform("thickness", float(thickness));
	context->set_uniform("viewport_size", glm::value_ptr(glm::vec2(float(_view_system->_screen_width), float(_view_system->_screen_height))));
	context->draw();
	context->deactivate();

}


void Strategy::draw_tree_stone(ViewSystem * view_system, bool fog_active) {
	GLDrawContext * context = _gl_draw_manager->get_context("tree_stone");
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(view_system->_world2clip)));
	context->set_uniform("light_position", glm::value_ptr(LIGHT_POSITION));
	context->set_uniform("light_color", glm::value_ptr(LIGHT_COLOR));
	context->set_uniform("view_position", glm::value_ptr(glm::vec3(view_system->_eye)));
	context->set_uniform("size", glm::value_ptr(glm::vec2(_map->_aabb->_size)));
	context->set_uniform("origin", glm::value_ptr(glm::vec2(_map->_aabb->_pos)));
	context->set_uniform("idx_team", float(_config->_selected_team_idx));
	context->set_uniform("fow_active", float(_config->_fow_active));
	context->set_uniform("fow_color", glm::value_ptr(FOW_COLOR));
	context->set_uniform("fow_unwatched_mix", FOW_UNWATCHED_MIX);
	context->set_uniform("fog_start", float(FOG_START));
	context->set_uniform("fog_end", float(FOG_END));
	context->set_uniform("fog_color", glm::value_ptr(FOG_COLOR));
	context->set_uniform("fog_active", float(fog_active));
	context->set_uniform("ambient_strength", ELEMENT_LIGHTING_CONFIG._ambient_strength);
	context->set_uniform("diffuse_strength", ELEMENT_LIGHTING_CONFIG._diffuse_strength);
	context->set_uniform("specular_strength", ELEMENT_LIGHTING_CONFIG._specular_strength);
	context->set_uniform("shininess", ELEMENT_LIGHTING_CONFIG._shininess);
	context->draw();
	context->deactivate();
}


void Strategy::draw_elevation(ViewSystem * view_system, bool fog_active) {
	GLDrawContext * context = _gl_draw_manager->get_context("elevation");
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(view_system->_world2clip)));
	context->set_uniform("light_position", glm::value_ptr(LIGHT_POSITION));
	context->set_uniform("light_color", glm::value_ptr(LIGHT_COLOR));
	context->set_uniform("view_position", glm::value_ptr(glm::vec3(view_system->_eye)));
	context->set_uniform("size", glm::value_ptr(glm::vec2(_map->_aabb->_size)));
	context->set_uniform("origin", glm::value_ptr(glm::vec2(_map->_aabb->_pos)));
	context->set_uniform("idx_team", float(_config->_selected_team_idx));
	context->set_uniform("z_fow", float(Z_FOW));
	context->set_uniform("fow_active", float(_config->_fow_active));
	context->set_uniform("fow_color", glm::value_ptr(FOW_COLOR));
	context->set_uniform("fow_unwatched_mix", FOW_UNWATCHED_MIX);
	context->set_uniform("fog_start", float(FOG_START));
	context->set_uniform("fog_end", float(FOG_END));
	context->set_uniform("fog_color", glm::value_ptr(FOG_COLOR));
	context->set_uniform("fog_active", float(fog_active));
	context->set_uniform("ambient_strength", ELEVATION_LIGHTING_CONFIG._ambient_strength);
	context->set_uniform("diffuse_strength", ELEVATION_LIGHTING_CONFIG._diffuse_strength);
	context->set_uniform("specular_strength", ELEVATION_LIGHTING_CONFIG._specular_strength);
	context->set_uniform("shininess", ELEVATION_LIGHTING_CONFIG._shininess);
	context->draw();
	context->deactivate();
}


void Strategy::draw_elevation_depth(ViewSystem * view_system) {
	GLDrawContext * context = _gl_draw_manager->get_context("elevation_depth");
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(view_system->_world2clip)));
	context->draw();
	context->deactivate();
}


void Strategy::draw_lake(ViewSystem * view_system, bool fog_active) {
	GLDrawContext * context = _gl_draw_manager->get_context("lake");
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(view_system->_world2clip)));
	context->set_uniform("light_position", glm::value_ptr(LIGHT_POSITION));
	context->set_uniform("light_color", glm::value_ptr(LIGHT_COLOR));
	context->set_uniform("view_position", glm::value_ptr(glm::vec3(view_system->_eye)));
	context->set_uniform("size", glm::value_ptr(glm::vec2(_map->_aabb->_size)));
	context->set_uniform("origin", glm::value_ptr(glm::vec2(_map->_aabb->_pos)));
	context->set_uniform("idx_team", float(_config->_selected_team_idx));
	context->set_uniform("fow_active", float(_config->_fow_active));
	context->set_uniform("fow_color", glm::value_ptr(FOW_COLOR));
	context->set_uniform("fow_unwatched_mix", FOW_UNWATCHED_MIX);
	context->set_uniform("angle", float(_angle_lake));
	context->set_uniform("amplitude", float(LAKE_WAVE_AMPLITUDE));
	context->set_uniform("freq", float(LAKE_WAVE_FREQ));
	context->set_uniform("fog_start", float(FOG_START));
	context->set_uniform("fog_end", float(FOG_END));
	context->set_uniform("fog_color", glm::value_ptr(FOG_COLOR));
	context->set_uniform("fog_active", float(fog_active));
	context->set_uniform("ambient_strength", LAKE_LIGHTING_CONFIG._ambient_strength);
	context->set_uniform("diffuse_strength", LAKE_LIGHTING_CONFIG._diffuse_strength);
	context->set_uniform("specular_strength", LAKE_LIGHTING_CONFIG._specular_strength);
	context->set_uniform("shininess", LAKE_LIGHTING_CONFIG._shininess);
	context->draw();
	context->deactivate();
}


void Strategy::draw_river(ViewSystem * view_system, bool fog_active) {
	GLDrawContext * context = _gl_draw_manager->get_context("river");
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(view_system->_world2clip)));
	context->set_uniform("light_position", glm::value_ptr(LIGHT_POSITION));
	context->set_uniform("light_color", glm::value_ptr(LIGHT_COLOR));
	context->set_uniform("view_position", glm::value_ptr(glm::vec3(view_system->_eye)));
	context->set_uniform("size", glm::value_ptr(glm::vec2(_map->_aabb->_size)));
	context->set_uniform("origin", glm::value_ptr(glm::vec2(_map->_aabb->_pos)));
	context->set_uniform("idx_team", float(_config->_selected_team_idx));
	context->set_uniform("fow_active", float(_config->_fow_active));
	context->set_uniform("fow_color", glm::value_ptr(FOW_COLOR));
	context->set_uniform("fow_unwatched_mix", FOW_UNWATCHED_MIX);
	context->set_uniform("angle", float(_angle_river));
	context->set_uniform("fog_start", float(FOG_START));
	context->set_uniform("fog_end", float(FOG_END));
	context->set_uniform("fog_color", glm::value_ptr(FOG_COLOR));
	context->set_uniform("fog_active", float(fog_active));
	context->set_uniform("ambient_strength", RIVER_LIGHTING_CONFIG._ambient_strength);
	context->set_uniform("diffuse_strength", RIVER_LIGHTING_CONFIG._diffuse_strength);
	context->set_uniform("specular_strength", RIVER_LIGHTING_CONFIG._specular_strength);
	context->set_uniform("shininess", RIVER_LIGHTING_CONFIG._shininess);
	context->draw();
	context->deactivate();
}


void Strategy::draw_sea(ViewSystem * view_system, bool fog_active) {
	GLDrawContext * context = _gl_draw_manager->get_context("sea");
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(view_system->_world2clip)));
	context->set_uniform("light_position", glm::value_ptr(LIGHT_POSITION));
	context->set_uniform("light_color", glm::value_ptr(LIGHT_COLOR));
	context->set_uniform("view_position", glm::value_ptr(glm::vec3(view_system->_eye)));
	context->set_uniform("size", glm::value_ptr(glm::vec2(_map->_aabb->_size)));
	context->set_uniform("origin", glm::value_ptr(glm::vec2(_map->_aabb->_pos)));
	context->set_uniform("idx_team", float(_config->_selected_team_idx));
	context->set_uniform("fow_active", float(_config->_fow_active));
	context->set_uniform("fow_color", glm::value_ptr(FOW_COLOR));
	context->set_uniform("fow_unwatched_mix", FOW_UNWATCHED_MIX);
	context->set_uniform("angle", float(_angle_sea));
	context->set_uniform("amplitude", float(SEA_WAVE_AMPLITUDE));
	context->set_uniform("freq", float(SEA_WAVE_FREQ));
	context->set_uniform("shininess", float(SEA_SHININESS));
	context->set_uniform("fog_start", float(FOG_START));
	context->set_uniform("fog_end", float(FOG_END));
	context->set_uniform("fog_color", glm::value_ptr(FOG_COLOR));
	context->set_uniform("fog_active", float(fog_active));
	context->set_uniform("ambient_strength", SEA_LIGHTING_CONFIG._ambient_strength);
	context->set_uniform("diffuse_strength", SEA_LIGHTING_CONFIG._diffuse_strength);
	context->set_uniform("specular_strength", SEA_LIGHTING_CONFIG._specular_strength);
	context->set_uniform("shininess", SEA_LIGHTING_CONFIG._shininess);
	context->draw();
	context->deactivate();
}


void Strategy::draw_unit(UnitType * unit_type, ViewSystem * view_system, bool fog_active) {
	GLDrawContext * context = _gl_draw_manager->get_context(unit_type->_name);
	//std::cout << context->_n_pts << " ; " << context->_n_instances << "\n";
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(view_system->_world2clip)));
	context->set_uniform("light_position", glm::value_ptr(LIGHT_POSITION));
	context->set_uniform("light_color", glm::value_ptr(LIGHT_COLOR));
	context->set_uniform("view_position", glm::value_ptr(glm::vec3(view_system->_eye)));
	context->set_uniform("size", glm::value_ptr(glm::vec2(_map->_aabb->_size)));
	context->set_uniform("origin", glm::value_ptr(glm::vec2(_map->_aabb->_pos)));
	context->set_uniform("idx_team", float(_config->_selected_team_idx));
	context->set_uniform("fow_active", float(_config->_fow_active));
	context->set_uniform("fog_start", float(FOG_START));
	context->set_uniform("fog_end", float(FOG_END));
	context->set_uniform("fog_color", glm::value_ptr(FOG_COLOR));
	context->set_uniform("fog_active", float(fog_active));
	context->set_uniform("ambient_strength", UNIT_LIGHTING_CONFIG._ambient_strength);
	context->set_uniform("diffuse_strength", UNIT_LIGHTING_CONFIG._diffuse_strength);
	context->set_uniform("specular_strength", UNIT_LIGHTING_CONFIG._specular_strength);
	context->set_uniform("shininess", UNIT_LIGHTING_CONFIG._shininess);
	context->draw();
	context->deactivate();
}


void Strategy::draw_unit_life() {
	GLDrawContext * context = _gl_draw_manager->get_context("unit_life");
	context->activate();
	context->set_uniform("camera2clip_matrix", glm::value_ptr(glm::mat4(_view_system->_camera2clip)));
	context->set_uniform("size", glm::value_ptr(glm::vec2(_map->_aabb->_size)));
	context->set_uniform("origin", glm::value_ptr(glm::vec2(_map->_aabb->_pos)));
	context->set_uniform("idx_team", float(_config->_selected_team_idx));
	context->set_uniform("fow_active", float(_config->_fow_active));
	context->draw();
	context->deactivate();
}


void Strategy::draw_ammo(AmmoType * ammo_type, ViewSystem * view_system, bool fog_active) {
	GLDrawContext * context = _gl_draw_manager->get_context(ammo_type->_name);
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(view_system->_world2clip)));
	context->set_uniform("light_position", glm::value_ptr(LIGHT_POSITION));
	context->set_uniform("light_color", glm::value_ptr(LIGHT_COLOR));
	context->set_uniform("view_position", glm::value_ptr(glm::vec3(view_system->_eye)));
	context->set_uniform("size", glm::value_ptr(glm::vec2(_map->_aabb->_size)));
	context->set_uniform("origin", glm::value_ptr(glm::vec2(_map->_aabb->_pos)));
	context->set_uniform("idx_team", float(_config->_selected_team_idx));
	context->set_uniform("fow_active", float(_config->_fow_active));
	context->set_uniform("fog_start", float(FOG_START));
	context->set_uniform("fog_end", float(FOG_END));
	context->set_uniform("fog_color", glm::value_ptr(FOG_COLOR));
	context->set_uniform("fog_active", float(fog_active));
	context->set_uniform("ambient_strength", AMMO_LIGHTING_CONFIG._ambient_strength);
	context->set_uniform("diffuse_strength", AMMO_LIGHTING_CONFIG._diffuse_strength);
	context->set_uniform("specular_strength", AMMO_LIGHTING_CONFIG._specular_strength);
	context->set_uniform("shininess", AMMO_LIGHTING_CONFIG._shininess);
	context->draw();
	context->deactivate();
}


void Strategy::draw_construction() {
	GLDrawContext * context = _gl_draw_manager->get_context("construction");
	context->activate();
	context->set_uniform("camera2clip_matrix", glm::value_ptr(glm::mat4(_ihm->_camera2clip)));
	context->set_uniform("z", float(Z_IHM));
	context->draw();
	context->deactivate();
}


void Strategy::draw_explosion(ViewSystem * view_system, bool fog_active) {
	GLDrawContext * context = _gl_draw_manager->get_context("explosion");
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(view_system->_world2clip)));
	context->set_uniform("light_position", glm::value_ptr(LIGHT_POSITION));
	context->set_uniform("light_color", glm::value_ptr(LIGHT_COLOR));
	context->set_uniform("view_position", glm::value_ptr(glm::vec3(view_system->_eye)));
	context->set_uniform("size", glm::value_ptr(glm::vec2(_map->_aabb->_size)));
	context->set_uniform("origin", glm::value_ptr(glm::vec2(_map->_aabb->_pos)));
	context->set_uniform("z_fow", float(Z_FOW));
	context->set_uniform("idx_team", float(_config->_selected_team_idx));
	context->set_uniform("fow_active", float(_config->_fow_active));
	context->set_uniform("fow_color", glm::value_ptr(FOW_COLOR));
	context->set_uniform("fog_start", float(FOG_START));
	context->set_uniform("fog_end", float(FOG_END));
	context->set_uniform("fog_color", glm::value_ptr(FOG_COLOR));
	context->set_uniform("fog_active", float(fog_active));
	context->set_uniform("ambient_strength", EXPLOSION_LIGHTING_CONFIG._ambient_strength);
	context->set_uniform("diffuse_strength", EXPLOSION_LIGHTING_CONFIG._diffuse_strength);
	context->set_uniform("specular_strength", EXPLOSION_LIGHTING_CONFIG._specular_strength);
	context->set_uniform("shininess", EXPLOSION_LIGHTING_CONFIG._shininess);
	context->draw();
	context->deactivate();
}


void Strategy::draw_barrier(BarrierType * barrier_type, ViewSystem * view_system, bool fog_active) {
	GLDrawContext * context = _gl_draw_manager->get_context(barrier_type->_name);
	context->activate();
	context->set_uniform("world2clip_matrix", glm::value_ptr(glm::mat4(view_system->_world2clip)));
	context->set_uniform("light_position", glm::value_ptr(LIGHT_POSITION));
	context->set_uniform("light_color", glm::value_ptr(LIGHT_COLOR));
	context->set_uniform("view_position", glm::value_ptr(glm::vec3(view_system->_eye)));
	context->set_uniform("size", glm::value_ptr(glm::vec2(_map->_aabb->_size)));
	context->set_uniform("origin", glm::value_ptr(glm::vec2(_map->_aabb->_pos)));
	context->set_uniform("idx_team", float(_config->_selected_team_idx));
	context->set_uniform("fow_active", float(_config->_fow_active));
	context->set_uniform("fog_start", float(FOG_START));
	context->set_uniform("fog_end", float(FOG_END));
	context->set_uniform("fog_color", glm::value_ptr(FOG_COLOR));
	context->set_uniform("fog_active", float(fog_active));
	context->set_uniform("ambient_strength", BARRIER_LIGHTING_CONFIG._ambient_strength);
	context->set_uniform("diffuse_strength", BARRIER_LIGHTING_CONFIG._diffuse_strength);
	context->set_uniform("specular_strength", BARRIER_LIGHTING_CONFIG._specular_strength);
	context->set_uniform("shininess", BARRIER_LIGHTING_CONFIG._shininess);
	context->draw();
	context->deactivate();
}


void Strategy::draw(InputState * input_state) {
	// dessin dans texture overview ---------------------
	_overview->start_draw_in_texture();
	draw_elevation(_overview->_view_system, false);
	draw_tree_stone(_overview->_view_system, false);

	for (auto & barrier_type : _map->_barrier_types) {
		draw_barrier(barrier_type.second, _overview->_view_system, false);
	}
	for (auto & unit_type : _map->_unit_types) {
		draw_unit(unit_type.second, _overview->_view_system, false);
	}
	for (auto & ammo_type : _map->_ammo_types) {
		draw_ammo(ammo_type.second, _overview->_view_system, false);
	}
	draw_explosion(_overview->_view_system, false);
	draw_lake(_overview->_view_system, false);
	draw_river(_overview->_view_system, false);
	draw_sea(_overview->_view_system, false);
	_overview->end_draw_in_texture();

	// dessin dans texture depth_read ------------------
	_depth_read->start_draw_in_texture();
	draw_elevation_depth(_view_system);
	_depth_read->end_draw_in_texture();
	_depth_read->get(input_state->_x, input_state->_y);
	//std::cout << _depth_read->_depth << "\n";

	// dessin écran ------------------------------------
	_gl_sdl->clear();

	_repere->draw();

	//draw_debug();

	// environnement
	draw_elevation(_view_system, true);
	draw_tree_stone(_view_system, true);

	for (auto & barrier_type : _map->_barrier_types) {
		draw_barrier(barrier_type.second, _view_system, true);
	}

	// éléments mobiles
	for (auto & unit_type : _map->_unit_types) {
		draw_unit(unit_type.second, _view_system, true);
	}
	for (auto & ammo_type : _map->_ammo_types) {
		draw_ammo(ammo_type.second, _view_system, true);
	}

	// effets
	draw_explosion(_view_system, true);
	
	// linéaires
	for (auto context_name : std::vector<std::string>{"grid", "bbox"}) {
		draw_linear(context_name);
	}
	draw_dash("path", 4.0, 2.0, 2.0);
	draw_dash("edit_map", 4.0, 2.0, 2.0);
	draw_dash("selection", 8.0, 8.0, 6.0);

	// éléments transparents
	draw_lake(_view_system, true);
	draw_river(_view_system, true);
	draw_sea(_view_system, true);
	draw_select();
	
	// texte
	if (_config->_show_info) {
		_font->draw_3d(_view_system->_world2clip);
		_font->draw();
	}

	// pour afficher systématiquement l'IHM
	// pour que le z du cursor ne soit pas influencé par lui-même
	glDisable(GL_DEPTH_TEST);
	draw_dash("cursor", 4.0, 2.0, 2.0);
	_ihm->draw();
	draw_construction();
	draw_unit_life();
	_overview->draw(_view_system);
	glEnable(GL_DEPTH_TEST);

	_gl_sdl->swap_window();
}


void Strategy::anim(time_point t) {
	bool verbose = false;

	if (verbose) {
		std::cout << "anim : start\n";
	}

	if (verbose) {
		std::cout << "anim : view_system / ihm\n";
	}
	_view_system->anim(t);
	_ihm->anim(t);

	if (verbose) {
		std::cout << "anim : map\n";
	}
	_map->anim(t, _config->_fow_active);

	_scene_manager->anim();

	if (verbose) {
		std::cout << "anim : updates\n";
	}
	
	//update_debug();
	update_select();
	update_bbox();
	update_path();
	update_edit_map();
	update_cursor();
	update_text();
	update_angles();
	update_unit_life();
	update_selection();
	update_fow_texture();
	update_construction(t);
	update_explosion();

	for (auto & unit_type : _map->_unit_types) {
		update_unit_matrices(unit_type.second);
	}
	for (auto & ammo_type : _map->_ammo_types) {
		update_ammo_matrices(ammo_type.second);
	}
	for (auto & barrier_type : _map->_barrier_types) {
		update_barrier_matrices(barrier_type.second);
	}

	if (verbose) {
		std::cout << "anim : end\n";
	}
}


glm::vec4 Strategy::get_grid_edge_color(uint from, uint to) {
	PathFinderEdgeData * edge_data = _map->_path_finder->get_edge_data(from, to);
	PathFinderVertexData * from_data = _map->_path_finder->get_vertex_data(from);
	PathFinderVertexData * to_data = _map->_path_finder->get_vertex_data(to);

	glm::vec4 edge_color;

	if (_config->_visible_grid_type == ELEVATION) {
		if (edge_data->_type == "hard_down") {
			edge_color = glm::vec4(0.0f, 0.0f, 1.0f, 1.0f);
		}
		else if (edge_data->_type == "down") {
			edge_color = glm::vec4(0.0f, 0.7f, 0.7f, 1.0f);
		}
		else if (edge_data->_type == "flat") {
			edge_color = glm::vec4(0.0f, 1.0f, 0.0f, 1.0f);
		}
		else if (edge_data->_type == "up") {
			edge_color = glm::vec4(0.7f, 0.7f, 0.0f, 1.0f);
		}
		else if (edge_data->_type == "hard_up") {
			edge_color = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
		}
		else {
			std::cout << "get_grid_edge_color unknown edge type = " << edge_data->_type << "\n";
			edge_color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
		}
	}
	else if (_config->_visible_grid_type == TERRAIN) {
		if (from_data->_type == "sea" || to_data->_type == "sea" ) {
			edge_color = glm::vec4(0.0f, 0.0f, 1.0f, 1.0f);
		}
		else if (from_data->_type == "tree" || to_data->_type == "tree" ) {
			edge_color = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
		}
		else if (from_data->_type == "stone" || to_data->_type == "stone" ) {
			edge_color = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
		}
		else if (from_data->_type == "lake" || to_data->_type == "lake" ) {
			edge_color = glm::vec4(0.5f, 0.0f, 1.0f, 1.0f);
		}
		else if (from_data->_type == "river" || to_data->_type == "river" ) {
			edge_color = glm::vec4(0.0f, 0.5f, 1.0f, 1.0f);
		}
		else if (from_data->_type == "sea_coast" || to_data->_type == "sea_coast" ) {
			edge_color = glm::vec4(1.0f, 1.0f, 0.0f, 1.0f);
		}
		else if (from_data->_type == "lake_coast" || to_data->_type == "lake_coast" ) {
			edge_color = glm::vec4(1.0f, 1.0f, 0.5f, 1.0f);
		}
		else if (from_data->_type == "barrier" || to_data->_type == "barrier" ) {
			edge_color = glm::vec4(0.5f, 0.5f, 0.5f, 1.0f);
		}
		else if (from_data->_type == "land" || to_data->_type == "land" ) {
			edge_color = glm::vec4(0.5f, 1.0f, 0.5f, 1.0f);
		}
		else {
			std::cout << "get_grid_edge_color unknown vertex type = " << from_data->_type << " ; " << to_data->_type << "\n";
			edge_color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
		}
	}
	else if (_config->_visible_grid_type == UNITS_POSITION) {
		if (from_data->_gmo != NULL || to_data->_gmo != NULL) {
			edge_color = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
		}
		else {
			edge_color = glm::vec4(0.0f, 1.0f, 0.0f, 1.0f);
		}
	}

	return edge_color;
}


glm::vec4 Strategy::get_path_color(number weight) {
	if (weight >= PATH_FIND_OBSTACLE_THRESH) {
		return glm::vec4(1.0, 1.0, 1.0, 1.0);
	}
	else if (weight > PATH_FIND_OBSTACLE_THRESH * 0.75) {
		return glm::vec4(1.0, 0.0, 0.0, 1.0);
	}
	else if (weight > PATH_FIND_OBSTACLE_THRESH * 0.5) {
		return glm::vec4(1.0, 1.0, 0.0, 1.0);
	}
	else if (weight > PATH_FIND_OBSTACLE_THRESH * 0.25) {
		return glm::vec4(0.5, 1.0, 0.0, 1.0);
	}
	else {
		return glm::vec4(0.0, 1.0, 0.0, 1.0);
	}
}


void Strategy::update_debug() {
	GLDrawContext * context= _gl_draw_manager->get_context("debug");
	
	context->_n_pts = 0;

	Team * team = get_selected_team();
	GraphGrid * fow = team->_fow;

	fow->_it_v = fow->_vertices.begin();
	while (fow->_it_v != fow->_vertices.end()) {
		context->_n_pts += 1;
		fow->_it_v++;
	}

	float * data = new float[context->data_size()];
	float * ptr = data;

	fow->_it_v = fow->_vertices.begin();
	while (fow->_it_v != fow->_vertices.end()) {
		FowVertexData * data = (FowVertexData *)(fow->_it_v->second._data);
		FOW_STATUS status = data->_status;
		pt_3d pt = fow->_it_v->second._pos;
		pt_4d color;
		if (status == UNDISCOVERED) {
			color = pt_4d(1.0, 0.0, 0.0, 1.0);
		}
		else if (status == DISCOVERED) {
			color = pt_4d(0.0, 1.0, 0.0, 1.0);
		}
		if (status == WATCHED) {
			color = pt_4d(0.0, 0.0, 1.0, 1.0);
		}

		ptr[0] = float(pt.x);
		ptr[1] = float(pt.y);
		ptr[2] = _map->_elevation->get_alti(pt_2d(pt)) + 0.1f;
		ptr[3] = float(color.r);
		ptr[4] = float(color.g);
		ptr[5] = float(color.b);
		ptr[6] = float(color.a);
		ptr += 7;

		fow->_it_v++;
	}

	context->set_data(data);
	delete[] data;
}


void Strategy::update_select() {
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


void Strategy::update_grid() {
	GLDrawContext * context = _gl_draw_manager->get_context("grid");
	
	context->_n_pts = 0;

	_map->_path_finder->_it_v = _map->_path_finder->_vertices.begin();
	while (_map->_path_finder->_it_v != _map->_path_finder->_vertices.end()) {
		_map->_path_finder->_it_e = _map->_path_finder->_it_v->second._edges.begin();
		while (_map->_path_finder->_it_e != _map->_path_finder->_it_v->second._edges.end()) {
			context->_n_pts += 2;
			_map->_path_finder->_it_e++;
		}
		_map->_path_finder->_it_v++;
	}

	float * data = new float[context->data_size()];
	float * ptr = data;

	_map->_path_finder->_it_v= _map->_path_finder->_vertices.begin();
	while (_map->_path_finder->_it_v!= _map->_path_finder->_vertices.end()) {
		_map->_path_finder->_it_e= _map->_path_finder->_it_v->second._edges.begin();
		while (_map->_path_finder->_it_e!= _map->_path_finder->_it_v->second._edges.end()) {
			glm::vec4 edge_color = get_grid_edge_color(_map->_path_finder->_it_v->first, _map->_path_finder->_it_e->first);

			pt_3d & p1 = _map->_path_finder->_it_v->second._pos;
			pt_3d & p2 = _map->_path_finder->_vertices[_map->_path_finder->_it_e->first]._pos;
			pt_3d p1b = p1 + (p2 - p1) * 0.1;
			pt_3d p_middle = (p1 + p2) * 0.5 - (p2 - p1) * 0.1;
			
			ptr[0] = float(p1b.x);
			ptr[1] = float(p1b.y);
			ptr[2] = float(p1b.z + Z_OFFSET_EDGE);
			ptr[3] = edge_color.r;
			ptr[4] = edge_color.g;
			ptr[5] = edge_color.b;
			ptr[6] = edge_color.a;

			ptr[7] = float(p_middle.x);
			ptr[8] = float(p_middle.y);
			ptr[9] = float(p_middle.z + Z_OFFSET_EDGE);
			ptr[10] = edge_color.r;
			ptr[11] = edge_color.g;
			ptr[12] = edge_color.b;
			ptr[13] = edge_color.a;

			ptr += 14;
			
			_map->_path_finder->_it_e++;
		}
		_map->_path_finder->_it_v++;
	}

	context->set_data(data);

	delete[] data;
}


void Strategy::update_bbox() {
	GLDrawContext * context= _gl_draw_manager->get_context("bbox");

	context->_n_pts = 0;

	// BBox units
	for (auto & team : _map->_teams) {
		for (auto & unit : team->_units) {
			if (unit->_unit_status != UNIT_INACTIVE) {
				context->_n_pts += 48 + 8; // BBOX 3D + AABB 2D
			}
		}
	}

	// BBox elements
	for (auto & element : _map->_elements->_elements) {
		context->_n_pts += 48;
	}

	// barriers
	for (auto & barrier : _map->_barriers) {
		context->_n_pts += 48;
	}

	if (context->empty()) {
		return;
	}

	float data[context->data_size()];
	float * ptr = data;

	// units
	for (auto & team : _map->_teams) {
		for (auto & unit : team->_units) {
			if (unit->_unit_status == UNIT_INACTIVE) {
				continue;
			}
			
			// BBOX 3D
			std::vector<pt_3d> segs = unit->_bbox->segments();

			glm::vec4 unit_color;
			if (unit->_gmo_status == GMO_MOVING) {
				unit_color = glm::vec4(0.5, 1.0, 0.5, 1.0);
			}
			else if (unit->_gmo_status == GMO_IDLE) {
				unit_color = glm::vec4(1.0, 0.5, 0.5, 1.0);
			}

			for (uint i=0; i<segs.size(); ++i) {
				ptr[0] = float(segs[i].x);
				ptr[1] = float(segs[i].y);
				ptr[2] = float(segs[i].z + Z_OFFSET_UNIT);
				if (unit->_selected) {
					ptr[3] = SELECTED_UNIT_COLOR.r;
					ptr[4] = SELECTED_UNIT_COLOR.g;
					ptr[5] = SELECTED_UNIT_COLOR.b;
					ptr[6] = SELECTED_UNIT_COLOR.a;
				}
				else {
					ptr[3] = unit_color.r;
					ptr[4] = unit_color.g;
					ptr[5] = unit_color.b;
					ptr[6] = unit_color.a;
				}
				ptr += 7;
			}
			
			// AABB 2D
			std::vector<pt_2d> aabb_segs = unit->_aabb_gmo->segments();
			glm::vec4 aabb_color(0.0, 0.0, 1.0, 1.0);
			for (uint i=0; i<aabb_segs.size(); ++i) {
				ptr[0] = float(aabb_segs[i].x);
				ptr[1] = float(aabb_segs[i].y);
				ptr[2] = float(unit->_position.z + Z_OFFSET_UNIT);
				ptr[3] = aabb_color.r;
				ptr[4] = aabb_color.g;
				ptr[5] = aabb_color.b;
				ptr[6] = aabb_color.a;
				ptr += 7;
			}
		}
	}

	// elements
	for (auto & element : _map->_elements->_elements) {
		std::vector<pt_3d> segs = element->_bbox->segments();

		glm::vec4 element_color(0.5, 1.0, 0.5, 1.0);

		for (uint i=0; i < segs.size(); ++i) {
			ptr[0] = float(segs[i].x);
			ptr[1] = float(segs[i].y);
			ptr[2] = float(segs[i].z + Z_OFFSET_UNIT);
			ptr[3] = element_color.r;
			ptr[4] = element_color.g;
			ptr[5] = element_color.b;
			ptr[6] = element_color.a;
			ptr += 7;
		}
	}

	// barriers
	for (auto & barrier : _map->_barriers) {
		std::vector<pt_3d> segs = barrier->_bbox->segments();

		glm::vec4 barrier_color(0.5, 0.8, 0.7, 1.0);

		for (uint i=0; i < segs.size(); ++i) {
			ptr[0] = float(segs[i].x);
			ptr[1] = float(segs[i].y);
			ptr[2] = float(segs[i].z + Z_OFFSET_UNIT);
			ptr[3] = barrier_color.r;
			ptr[4] = barrier_color.g;
			ptr[5] = barrier_color.b;
			ptr[6] = barrier_color.a;
			ptr += 7;
		}
	}

	context->set_data(data);
}


void Strategy::update_path() {
	GLDrawContext * context= _gl_draw_manager->get_context("path");
	
	context->_n_pts = 0;
	
	for (auto & unit : get_selected_team()->_units) {
		if (!unit->_path.empty()) {
			context->_n_pts += (unit->_path.size() - 1) * 2;
			context->_n_pts += 4; // croix de départ
			context->_n_pts += 4; // croix d'arrivée
		}
	}

	if (context->empty()) {
		return;
	}

	float * data = new float[context->data_size()];
	float * ptr = data;

	for (auto & unit : get_selected_team()->_units) {
		if (unit->_path.empty()) {
			continue;
		}

		for (uint i=0; i<unit->_path.size() - 1; ++i) {
			// _path_cost[0] == 0.0 et _path_cost[i] == cout de i - 1 à i
			glm::vec4 path_color = get_path_color(unit->_path_cost[i + 1]);

			pt_3d start = _map->_path_finder->id2pt_3d(unit->_path[i]);
			pt_3d end = _map->_path_finder->id2pt_3d(unit->_path[i + 1]);
			
			ptr[0] = float(start.x);
			ptr[1] = float(start.y);
			ptr[2] = float(start.z + Z_OFFSET_PATH);
			ptr[3] = path_color.r;
			ptr[4] = path_color.g;
			ptr[5] = path_color.b;
			ptr[6] = path_color.a;

			ptr[7] = float(end.x);
			ptr[8] = float(end.y);
			ptr[9] = float(end.z + Z_OFFSET_PATH);
			ptr[10] = path_color.r;
			ptr[11] = path_color.g;
			ptr[12] = path_color.b;
			ptr[13] = path_color.a;

			ptr += 14;
		}

		// croix de départ ---------------------------------------------------------------
		pt_3d start = _map->_path_finder->id2pt_3d(unit->_path[0]);

		pt_3d start_cross_pts[4] = {
			start - pt_3d(PATH_START_CROSS_SIZE, 0.0, 0.0),
			start + pt_3d(PATH_START_CROSS_SIZE, 0.0, 0.0),
			start - pt_3d(0.0, PATH_START_CROSS_SIZE, 0.0),
			start + pt_3d(0.0, PATH_START_CROSS_SIZE, 0.0)
		};
		for (uint i=0; i<4; ++i) {
			ptr[0] = float(start_cross_pts[i].x);
			ptr[1] = float(start_cross_pts[i].y);
			ptr[2] = float(start_cross_pts[i].z + Z_OFFSET_PATH);
			ptr[3] = PATH_START_CROSS_COLOR.r;
			ptr[4] = PATH_START_CROSS_COLOR.g;
			ptr[5] = PATH_START_CROSS_COLOR.b;
			ptr[6] = PATH_START_CROSS_COLOR.a;

			ptr += 7;
		}

		// croix d'arrivée ---------------------------------------------------------------
		pt_3d goal = _map->_path_finder->id2pt_3d(unit->_path[unit->_path.size() - 1]);

		pt_3d goal_cross_pts[4] = {
			goal - pt_3d(PATH_GOAL_CROSS_SIZE, 0.0, 0.0),
			goal + pt_3d(PATH_GOAL_CROSS_SIZE, 0.0, 0.0),
			goal - pt_3d(0.0, PATH_GOAL_CROSS_SIZE, 0.0),
			goal + pt_3d(0.0, PATH_GOAL_CROSS_SIZE, 0.0)
		};
		for (uint i=0; i<4; ++i) {
			ptr[0] = float(goal_cross_pts[i].x);
			ptr[1] = float(goal_cross_pts[i].y);
			ptr[2] = float(goal_cross_pts[i].z + Z_OFFSET_PATH);
			ptr[3] = PATH_GOAL_CROSS_COLOR.r;
			ptr[4] = PATH_GOAL_CROSS_COLOR.g;
			ptr[5] = PATH_GOAL_CROSS_COLOR.b;
			ptr[6] = PATH_GOAL_CROSS_COLOR.a;

			ptr += 7;
		}
	}

	context->set_data(data);
	delete[] data;
}


void Strategy::update_edit_map() {
	GLDrawContext * context= _gl_draw_manager->get_context("edit_map");
	
	if (!_config->_edit || _cursor_hover_ihm || !_cursor_in_world) {
		context->_n_pts = 0;
		context->_active = false;
		return;
	}

	AABB_2D * aabb = new AABB_2D(pt_2d(_cursor_world_position) - pt_2d(_config->_elevation_radius), 2.0 * pt_2d(_config->_elevation_radius));
	if (!_map->_elevation->in_boundaries(aabb)) {
		context->_n_pts = 0;
		context->_active = false;
		delete aabb;
		return;
	}
	delete aabb;

	context->_n_pts = EDIT_MAP_N_VERTICES_PER_CIRCLE * 2;
	context->_active = true;

	std::vector<pt_2d> circle_pts;
	if (_config->_edit_mode == EDIT_ELEVATION) {
		circle_pts = circle_vertices(pt_2d(_cursor_world_position), _config->_elevation_radius, EDIT_MAP_N_VERTICES_PER_CIRCLE);
	}
	else if (_config->_edit_mode == ADD_ELEMENT) {
		if (_config->_element_type == "tree") {
			circle_pts = circle_vertices(pt_2d(_cursor_world_position), _config->_trees_dispersion * 2.0, EDIT_MAP_N_VERTICES_PER_CIRCLE);
		}
		else if (_config->_element_type == "stone") {
			circle_pts = circle_vertices(pt_2d(_cursor_world_position), _config->_stones_dispersion * 2.0, EDIT_MAP_N_VERTICES_PER_CIRCLE);
		}
		else {
			// TODO : faire un autre type de curseur ?
			circle_pts = circle_vertices(pt_2d(_cursor_world_position), 1.0, EDIT_MAP_N_VERTICES_PER_CIRCLE);
		}
	}
	else if (_config->_edit_mode == ERASE) {
		circle_pts = circle_vertices(pt_2d(_cursor_world_position), _config->_erase_radius, EDIT_MAP_N_VERTICES_PER_CIRCLE);
	}

	float data[context->data_size()];
	float * ptr = data;
	
	for (uint i=0; i<EDIT_MAP_N_VERTICES_PER_CIRCLE; ++i) {
		uint j = i + 1;
		if (j == EDIT_MAP_N_VERTICES_PER_CIRCLE) {
			j = 0;
		}

		ptr[0] = float(circle_pts[i].x);
		ptr[1] = float(circle_pts[i].y);
		ptr[2] = float(_map->_elevation->get_alti(circle_pts[i]) + Z_OFFSET_EDIT_MAP);
		ptr[3] = EDIT_MAP_COLOR.r;
		ptr[4] = EDIT_MAP_COLOR.g;
		ptr[5] = EDIT_MAP_COLOR.b;
		ptr[6] = EDIT_MAP_COLOR.a;

		ptr[7] = float(circle_pts[j].x);
		ptr[8] = float(circle_pts[j].y);
		ptr[9] = float(_map->_elevation->get_alti(circle_pts[j]) + Z_OFFSET_EDIT_MAP);
		ptr[10] = EDIT_MAP_COLOR.r;
		ptr[11] = EDIT_MAP_COLOR.g;
		ptr[12] = EDIT_MAP_COLOR.b;
		ptr[13] = EDIT_MAP_COLOR.a;

		ptr += 14;
	}

	context->set_data(data);
}


void Strategy::update_cursor() {
	GLDrawContext * context= _gl_draw_manager->get_context("cursor");

	if (_config->_edit || _cursor_hover_ihm || !_cursor_in_world 
		|| (_config->_play_mode == ACTION_UNIT && (_config->_unit_action_mode == WAIT || _config->_unit_action_mode == WATCH || _config->_unit_action_mode == DESTROY))
		|| (_config->_play_mode == SELECT_UNIT && _cursor_hover_unit == NULL)
	) {
		context->_n_pts = 0;
		context->_active = false;
		return;
	}

	std::vector<pt_3d> segs;

	if (_config->_play_mode == SELECT_UNIT && _cursor_hover_unit != NULL) {
		context->_n_pts = 48;
	}
	else if (_config->_play_mode == ADD_UNIT || _config->_play_mode == ADD_BARRIER) {
		BBox * bbox;
		if (_config->_play_mode == ADD_UNIT) {
			bbox = new BBox(_map->_unit_types[_config->_add_unit_type]->_model->_obj_data->_aabb);
		}
		else if (_config->_play_mode == ADD_BARRIER) {
			bbox = new BBox(_map->_barrier_types[_config->_add_barrier_type]->_obj_data->_aabb);
		}

		pt_3d origin;
		if (_fow_ok) {
			//aabb->translate(_cursor_world_position);
			origin = _cursor_world_position;
		}
		else {
			//aabb->translate(pt_3d(_cursor_world_position.x, _cursor_world_position.y, Z_FOW + Z_OFFSET_UNIT));
			origin = pt_3d(_cursor_world_position.x, _cursor_world_position.y, Z_FOW + Z_OFFSET_UNIT);
		}
		bbox->set_model2world(glm::translate(origin) * glm::rotate(_config->_orientation, pt_3d(0.0, 0.0, 1.0)));

		AABB_2D * aabb_2d = bbox->_aabb->aabb2d();

		if (!_map->_elevation->in_boundaries(aabb_2d)) {
			context->_n_pts = 0;
			context->_active = false;
			delete aabb_2d;
			delete bbox;
			return;
		}
		delete aabb_2d;

		segs = bbox->segments();
		delete bbox;

		context->_n_pts = 48;
	}
	else if (_config->_play_mode == ACTION_UNIT && _config->_unit_action_mode == ATTACK) {
		context->_n_pts = ATTACK_UNIT_N_VERTICES_PER_CIRCLE * 2 + 8;
	}
	else if (_config->_play_mode == ACTION_UNIT && _config->_unit_action_mode == MOVE) {
		context->_n_pts = 4;
	}
	else {
		std::cerr << "Strategy::update_cursor : cas non prévu\n";
		return;
	}

	context->_active = true;

	float data[context->data_size()];
	float * ptr = data;

	if (_config->_play_mode == SELECT_UNIT && _cursor_hover_unit != NULL) {
		std::vector<pt_3d> segs = _cursor_hover_unit->_bbox->segments();

		for (uint i=0; i<segs.size(); ++i) {
			ptr[0] = float(segs[i].x);
			ptr[1] = float(segs[i].y);
			ptr[2] = float(segs[i].z + Z_OFFSET_UNIT);
			ptr[3] = SELECT_COLOR.r;
			ptr[4] = SELECT_COLOR.g;
			ptr[5] = SELECT_COLOR.b;
			ptr[6] = SELECT_COLOR.a;
			ptr += 7;
		}
	}
	
	else if (_config->_play_mode == ADD_UNIT || _config->_play_mode == ADD_BARRIER) {
		glm::vec4 add_unit_color;
		if (_add_unit_ok && _fow_ok) {
			add_unit_color = glm::vec4(0.0, 0.5, 0.2, 1.0);
		}
		else {
			add_unit_color = glm::vec4(1.0, 0.0, 0.5, 1.0);
		}

		for (uint i=0; i<segs.size(); ++i) {
			ptr[0] = float(segs[i].x);
			ptr[1] = float(segs[i].y);
			ptr[2] = float(segs[i].z + Z_OFFSET_UNIT);
			ptr[3] = add_unit_color.r;
			ptr[4] = add_unit_color.g;
			ptr[5] = add_unit_color.b;
			ptr[6] = add_unit_color.a;
			ptr += 7;
		}
	}
	
	else if (_config->_play_mode == ACTION_UNIT && _config->_unit_action_mode == ATTACK) {
		pt_2d circle_center;
		number radius;
		glm::vec4 attack_unit_color;
		
		if (_attack_unit_ok) {
			circle_center = pt_2d(_cursor_hover_unit->_position);
			radius = _cursor_hover_unit->_type->_model->_obj_data->_aabb->_base_radius * 1.5;
			attack_unit_color = glm::vec4(1.0, 0.0, 0.0, 1.0);
		}
		else {
			circle_center = pt_2d(_cursor_world_position);
			radius = DEFAULT_ATTACK_UNIT_CIRCLE_RADIUS;
			attack_unit_color = glm::vec4(0.5, 0.5, 0.5, 1.0);
		}

		std::vector<pt_2d> circle_pts = circle_vertices(circle_center, radius, ATTACK_UNIT_N_VERTICES_PER_CIRCLE);

		for (uint i=0; i<ATTACK_UNIT_N_VERTICES_PER_CIRCLE; ++i) {
			uint j = i + 1;
			if (j == ATTACK_UNIT_N_VERTICES_PER_CIRCLE) {
				j = 0;
			}

			ptr[0] = float(circle_pts[i].x);
			ptr[1] = float(circle_pts[i].y);
			if (_fow_ok) {
				ptr[2] = float(_map->_elevation->get_alti(circle_pts[i]) + Z_OFFSET_ATTACK_UNIT);
			}
			else {
				ptr[2] = float(Z_FOW);
			}
			ptr[3] = attack_unit_color.r;
			ptr[4] = attack_unit_color.g;
			ptr[5] = attack_unit_color.b;
			ptr[6] = attack_unit_color.a;

			ptr[7] = float(circle_pts[j].x);
			ptr[8] = float(circle_pts[j].y);
			if (_fow_ok) {
				ptr[9] = float(_map->_elevation->get_alti(circle_pts[j]) + Z_OFFSET_ATTACK_UNIT);
			}
			else {
				ptr[9] = float(Z_FOW);
			}
			ptr[10] = attack_unit_color.r;
			ptr[11] = attack_unit_color.g;
			ptr[12] = attack_unit_color.b;
			ptr[13] = attack_unit_color.a;

			ptr += 14;
		}

		const number segment_target_size = 1.0;
		pt_2d l_pts[8] = {
			circle_center + (-radius - segment_target_size) * pt_2d(1.0, 0.0),
			circle_center + (-radius + segment_target_size) * pt_2d(1.0, 0.0),
			circle_center + (radius - segment_target_size) * pt_2d(1.0, 0.0),
			circle_center + (radius + segment_target_size) * pt_2d(1.0, 0.0),
			circle_center + (-radius - segment_target_size) * pt_2d(0.0, 1.0),
			circle_center + (-radius + segment_target_size) * pt_2d(0.0, 1.0),
			circle_center + (radius - segment_target_size) * pt_2d(0.0, 1.0),
			circle_center + (radius + segment_target_size) * pt_2d(0.0, 1.0)
		};
		for (uint i=0; i<8; ++i) {
			ptr[0] = float(l_pts[i].x);
			ptr[1] = float(l_pts[i].y);
			if (_fow_ok) {
				ptr[2] = float(_map->_elevation->get_alti(l_pts[i]) + Z_OFFSET_ATTACK_UNIT);
			}
			else {
				ptr[2] = float(Z_FOW);
			}
			ptr[3] = attack_unit_color.r;
			ptr[4] = attack_unit_color.g;
			ptr[5] = attack_unit_color.b;
			ptr[6] = attack_unit_color.a;
			ptr += 7;
		}
	}

	else if (_config->_play_mode == ACTION_UNIT && _config->_unit_action_mode == MOVE) {
		pt_2d l_pts[4] = {
			pt_2d(_cursor_world_position) - MOVE_UNIT_SEGMENT_SIZE * pt_2d(1.0, 0.0),
			pt_2d(_cursor_world_position) + MOVE_UNIT_SEGMENT_SIZE * pt_2d(1.0, 0.0),
			pt_2d(_cursor_world_position) - MOVE_UNIT_SEGMENT_SIZE * pt_2d(0.0, 1.0),
			pt_2d(_cursor_world_position) + MOVE_UNIT_SEGMENT_SIZE * pt_2d(0.0, 1.0)
		};

		glm::vec4 move_unit_color;
		if (_move_unit_ok) {
			move_unit_color = glm::vec4(0.0, 0.5, 0.2, 1.0);
		}
		else {
			move_unit_color = glm::vec4(1.0, 0.0, 0.5, 1.0);
		}
		for (uint i=0; i<4; ++i) {
			ptr[0] = float(l_pts[i].x);
			ptr[1] = float(l_pts[i].y);
			if (_move_unit_ok) {
				if (!get_selected_team()->get_selected_units().empty() && get_selected_team()->get_selected_units()[0]->_type->_floats) {
					ptr[2] = SEA_LEVEL;
				}
				else {
					ptr[2] = float(_map->_elevation->get_alti(l_pts[i]) + Z_OFFSET_MOVE_UNIT);
				}
			}
			else {
				if (_fow_ok) {
					ptr[2] = float(_map->_elevation->get_alti(l_pts[i]) + Z_OFFSET_MOVE_UNIT);
				}
				else {
					ptr[2] = float(Z_FOW);
				}
			}
			ptr[3] = move_unit_color.r;
			ptr[4] = move_unit_color.g;
			ptr[5] = move_unit_color.b;
			ptr[6] = move_unit_color.a;
			ptr += 7;
		}
	}

	context->set_data(data);
}


void Strategy::update_elevation() {
	GLDrawContext * context_elevation = _gl_draw_manager->get_context("elevation");
	context_elevation->_n_pts = _map->_elevation->_n_pts;
	context_elevation->set_data(_map->_elevation->_data);

	GLDrawContext * context_elevation_depth = _gl_draw_manager->get_context("elevation_depth");
	context_elevation_depth->_n_pts = _map->_elevation->_n_pts;
	context_elevation_depth->set_data(_map->_elevation->_data_depth);
}


void Strategy::update_tree_stone() {
	GLDrawContext * context= _gl_draw_manager->get_context("tree_stone");

	context->_n_pts = 0;
	for (auto & element : _map->_elements->_elements) {
		if (element->_type == "tree" || element->_type == "stone") {
			context->_n_pts += element->_n_pts;
		}
	}

	if (context->empty()) {
		return;
	}

	float * data = new float[context->data_size()];

	uint compt = 0;
	uint n_attrs_per_pts = context->_buffers[0]->_n_attrs_per_pts;
	for (auto & element : _map->_elements->_elements) {
		if (element->_type == "tree" || element->_type == "stone") {
			for (uint i=0; i<element->_n_pts * n_attrs_per_pts; ++i) {
				data[compt++] = element->_data[i];
			}
		}
	}

	context->set_data(data);
	delete[] data;
}


void Strategy::update_river() {
	GLDrawContext * context= _gl_draw_manager->get_context("river");

	context->_n_pts = 0;
	for (auto & element : _map->_elements->_elements) {
		if (element->_type == "river") {
			context->_n_pts += element->_n_pts;
		}
	}

	if (context->empty()) {
		return;
	}

	float * data = new float[context->data_size()];

	uint compt = 0;
	uint n_attrs_per_pts = context->_buffers[0]->_n_attrs_per_pts;
	for (auto & element : _map->_elements->_elements) {
		if (element->_type == "river") {
			for (uint i=0; i<element->_n_pts * n_attrs_per_pts; ++i) {
				data[compt++] = element->_data[i];
			}
		}
	}

	context->set_data(data);
	delete[] data;
}


void Strategy::update_lake() {
	GLDrawContext * context= _gl_draw_manager->get_context("lake");

	context->_n_pts = 0;
	for (auto & element : _map->_elements->_elements) {
		if (element->_type == "lake") {
			context->_n_pts += element->_n_pts;
		}
	}

	if (context->empty()) {
		return;
	}

	float * data = new float[context->data_size()];

	uint compt = 0;
	uint n_attrs_per_pts = context->_buffers[0]->_n_attrs_per_pts;
	for (auto & element : _map->_elements->_elements) {
		if (element->_type == "lake") {
			for (uint i=0; i<element->_n_pts * n_attrs_per_pts; ++i) {
				data[compt++] = element->_data[i];
			}
		}
	}

	context->set_data(data);
	delete[] data;
}


void Strategy::update_sea() {
	GLDrawContext * context= _gl_draw_manager->get_context("sea");

	uint ncols = MAP_SIZE.x / SEA_RESOLUTION.x;
	uint nligs = MAP_SIZE.y / SEA_RESOLUTION.y;
	context->_n_pts = 6 * nligs * ncols;

	float * data = new float[context->data_size()];

	std::vector<uint> idxs = {0, 1, 2, 0, 2, 3};
	float * ptr = data;

	for (uint idx_col=0; idx_col<ncols; ++idx_col) {
		for (uint idx_lig=0; idx_lig<nligs; ++idx_lig) {
			pt_2d origin = MAP_ORIGIN + pt_2d(number(idx_col) * SEA_RESOLUTION.x, number(idx_lig) * SEA_RESOLUTION.y);
			std::vector<pt_2d> pts = {
				origin,
				origin + pt_2d(SEA_RESOLUTION.x, 0.0),
				origin + pt_2d(SEA_RESOLUTION.x, SEA_RESOLUTION.y),
				origin + pt_2d(0.0, SEA_RESOLUTION.y)
			};

			for (uint i=0; i<6; ++i) {
				ptr[0] = float(pts[idxs[i]].x);
				ptr[1] = float(pts[idxs[i]].y);
				ptr[2] = float(SEA_LEVEL);
				ptr[3] = SEA_COLOR.r;
				ptr[4] = SEA_COLOR.g;
				ptr[5] = SEA_COLOR.b;
				ptr[6] = SEA_COLOR.a;
				ptr += 7;
			}
		}
	}

	context->set_data(data);
	delete[] data;
}


void Strategy::update_unit_matrices(UnitType * unit_type) {
	//std::cout << unit_type->_name << "\n";

	GLDrawContext * context= _gl_draw_manager->get_context(unit_type->_name);

	context->_n_instances = 0;
	for (auto & team : _map->_teams) {
		for (auto & unit : team->_units) {
			if (unit->_type == unit_type && unit->is_draw()) {
				context->_n_instances++;
			}
		}
	}

	if (context->empty(1)) {
		return;
	}

	/*if (unit_type->_name == "infantery") {
		std::cout << context->_n_instances << "\n";
	}*/

	float * data = new float[context->_n_instances * (16 + 7)];
	float * ptr = data;
	for (auto & team : _map->_teams) {
		for (auto & unit : team->_units) {
			if (unit->_type == unit_type && unit->is_draw()) {
				float unit_alpha = 1.0f;
				if (unit->_unit_status == UNIT_UNDER_CONSTRUCTION) {
					unit_alpha = 0.3f;
				}

				const float * unit_mat = glm::value_ptr(glm::mat4(unit->_model2world));
				std::memcpy(ptr, unit_mat, 16 * sizeof(float));
				ptr += 16;
				ptr[0] = team->_color.r;
				ptr[1] = team->_color.g;
				ptr[2] = team->_color.b;
				ptr[3] = float(unit->_hit);
				ptr[4] = unit_alpha;
				ptr[5] = float(unit->_idx_action);
				ptr[6] = float(unit->_idx_frame);
				ptr += 7;
			}
		}
	}

	context->set_data(data, 1);
	delete[] data;

	//std::cout << "end\n";
}


void Strategy::update_unit_life() {
	GLDrawContext * context= _gl_draw_manager->get_context("unit_life");

	context->_n_pts = 0;
	for (auto & team : _map->_teams) {
		for (auto & unit : team->_units) {
			if (unit->is_life_draw()) {
				context->_n_pts += 12;
			}
		}
	}

	if (context->empty()) {
		return;
	}

	const pt_3d offset(0.0, -1.0, 0.0);
	const number life_init_factor = 0.05;
	const number y_size = 0.5;
	const glm::vec4 bwd_color(0.5, 0.5, 0.5, 0.5);

	float * data = new float[context->data_size()];
	float * ptr = data;
	for (auto & team : _map->_teams) {
		for (auto & unit : team->_units) {
			if (unit->is_life_draw()) {
				pt_3d view_pos = pt_3d(_view_system->_world2camera * pt_4d(unit->_position, 1.0));
				number x_size = unit->_type->_life_init * life_init_factor;
				number unit_life_ratio = unit->_life / unit->_type->_life_init;
				
				pt_3d l_pts_bwd[4] = {
					view_pos + offset + pt_3d((unit_life_ratio - 0.5) * x_size, 0.0, 0.0),
					view_pos + offset + pt_3d(0.5 * x_size, 0.0, 0.0),
					view_pos + offset + pt_3d(0.5 * x_size, 0.0, 0.0) + pt_3d(0.0, y_size, 0.0),
					view_pos + offset + pt_3d((unit_life_ratio - 0.5) * x_size, 0.0, 0.0) + pt_3d(0.0, y_size, 0.0),
				};

				pt_3d l_pts_fwd[4] = {
					view_pos + offset - pt_3d(0.5 * x_size, 0.0, 0.0),
					view_pos + offset + pt_3d((unit_life_ratio - 0.5) * x_size, 0.0, 0.0),
					view_pos + offset + pt_3d((unit_life_ratio - 0.5) * x_size, 0.0, 0.0) + pt_3d(0.0, y_size, 0.0),
					view_pos + offset - pt_3d(0.5 * x_size, 0.0, 0.0) + pt_3d(0.0, y_size, 0.0)
				};

				uint idxs[6] = {0, 1, 2, 0, 2, 3};
			
				glm::vec4 fwd_color;
				if (unit_life_ratio > 0.6) {
					fwd_color = glm::vec4(0.2, 0.5, 0.5, 0.6);
				}
				else if (unit_life_ratio > 0.3) {
					fwd_color = glm::vec4(0.8, 0.7, 0.2, 0.6);
				}
				else {
					fwd_color = glm::vec4(1.0, 0.2, 0.2, 0.6);
				}
				
				for (uint i = 0; i<6; ++i) {
					ptr[0] = float(l_pts_bwd[idxs[i]].x);
					ptr[1] = float(l_pts_bwd[idxs[i]].y);
					ptr[2] = float(l_pts_bwd[idxs[i]].z);
					ptr[3] = float(unit->_position.x);
					ptr[4] = float(unit->_position.y);
					ptr[5] = bwd_color.r;
					ptr[6] = bwd_color.g;
					ptr[7] = bwd_color.b;
					ptr[8] = bwd_color.a;
					ptr += 9;
				}

				for (uint i = 0; i<6; ++i) {
					ptr[0] = float(l_pts_fwd[idxs[i]].x);
					ptr[1] = float(l_pts_fwd[idxs[i]].y);
					ptr[2] = float(l_pts_fwd[idxs[i]].z);
					ptr[3] = float(unit->_position.x);
					ptr[4] = float(unit->_position.y);
					ptr[5] = fwd_color.r;
					ptr[6] = fwd_color.g;
					ptr[7] = fwd_color.b;
					ptr[8] = fwd_color.a;
					ptr += 9;
				}
			}
		}
	}

	context->set_data(data);

	delete[] data;
}


void Strategy::update_ammo_obj(AmmoType * ammo_type) {
	GLDrawContext * context= _gl_draw_manager->get_context(ammo_type->_name);

	context->_n_pts = ammo_type->_obj_data->_n_pts;
	context->set_data(ammo_type->_obj_data->_data, 0);
}


void Strategy::update_ammo_matrices(AmmoType * ammo_type) {
	GLDrawContext * context= _gl_draw_manager->get_context(ammo_type->_name);

	context->_n_instances = 0;
	for (auto & ammo : _map->_ammos) {
		if (ammo->_type == ammo_type) {
			context->_n_instances++;
		}
	}

	if (context->empty(1)) {
		return;
	}

	float * data = new float[context->_n_instances * (16 + 3)];
	float * ptr = data;
	for (auto & ammo : _map->_ammos) {
		if (ammo->_type == ammo_type) {
			const float * unit_data = glm::value_ptr(glm::mat4(ammo->_model2world));
			std::memcpy(ptr, unit_data, 16 * sizeof(float));
			ptr += 16;
		}
	}

	context->set_data(data, 1);
	delete[] data;
}


void Strategy::update_selection() {
	GLDrawContext * context= _gl_draw_manager->get_context("selection");

	context->_n_pts = 0;
	for (auto & unit : get_selected_team()->_units) {
		if (unit->_selected) {
			context->_n_pts += SELECTION_N_VERTICES_PER_CIRCLE * 2;
		}
	}

	if (context->empty()) {
		return;
	}

	float * data = new float[context->data_size()];
	float * ptr = data;

	for (auto & unit : get_selected_team()->_units) {
		if (!unit->_selected) {
			continue;
		}
		
		std::vector<pt_2d> circle_pts = circle_vertices(pt_2d(unit->_position), unit->_type->_model->_obj_data->_aabb->_base_radius * 1.5, SELECTION_N_VERTICES_PER_CIRCLE);
		for (uint i=0; i<SELECTION_N_VERTICES_PER_CIRCLE; ++i) {
			uint j = i + 1;
			if (j == SELECTION_N_VERTICES_PER_CIRCLE) {
				j = 0;
			}

			ptr[0] = float(circle_pts[i].x);
			ptr[1] = float(circle_pts[i].y);
			ptr[2] = float(_map->_elevation->get_alti(circle_pts[i]) + Z_OFFSET_SELECTION);
			ptr[3] = SELECTED_UNIT_COLOR.r;
			ptr[4] = SELECTED_UNIT_COLOR.g;
			ptr[5] = SELECTED_UNIT_COLOR.b;
			ptr[6] = SELECTED_UNIT_COLOR.a;

			ptr[7] = float(circle_pts[j].x);
			ptr[8] = float(circle_pts[j].y);
			ptr[9] = float(_map->_elevation->get_alti(circle_pts[j]) + Z_OFFSET_SELECTION);
			ptr[10] = SELECTED_UNIT_COLOR.r;
			ptr[11] = SELECTED_UNIT_COLOR.g;
			ptr[12] = SELECTED_UNIT_COLOR.b;
			ptr[13] = SELECTED_UNIT_COLOR.a;

			ptr += 14;
		}
	}

	context->set_data(data);
	delete[] data;
}


void Strategy::update_fow_texture() {
	uint compt = 0;
	for (auto & team : _map->_teams) {
		_gl_draw_manager->set_texture_data("fow_texture_array", team->_fow_data, compt);
		compt++;
	}
}


void Strategy::update_construction(time_point t) {
	GLDrawContext * context= _gl_draw_manager->get_context("construction");

	if (_config->_edit || _config->_play_mode != ADD_UNIT) {
		context->_n_pts = 0;
		context->_active = false;
		return;
	}

	context->_active = true;
	context->_n_pts = 24 * _map->_unit_types.size();
	
	float * data = new float[context->data_size()];
	float * ptr = data;

	for (auto & unit_type : _map->_unit_types) {
		AABB_2D * aabb = _ihm->get_element("units", unit_type.first)->_aabb;
		number progress = get_selected_team()->get_construction_progress(unit_type.second, t);
	
		pt_2d pos[9] = {
			aabb->_pos + pt_2d(0.5 * aabb->_size.x, aabb->_size.y),
			aabb->_pos + pt_2d(aabb->_size.x, aabb->_size.y),
			aabb->_pos + pt_2d(aabb->_size.x, 0.5 * aabb->_size.y),
			aabb->_pos + pt_2d(aabb->_size.x, 0.0),
			aabb->_pos + pt_2d(0.5 * aabb->_size.x, 0.0),
			aabb->_pos,
			aabb->_pos + pt_2d(0.0, 0.5 * aabb->_size.y),
			aabb->_pos + pt_2d(0.0, aabb->_size.y),
			aabb->_pos + pt_2d(0.5 * aabb->_size.x, 0.5 * aabb->_size.y)
		};
		const uint idxs[24] = {
			1, 0, 8,
			2, 1, 8,
			3, 2, 8,
			4, 3, 8,
			5, 4, 8,
			6, 5, 8,
			7, 6, 8,
			0, 7, 8
		};

		for (uint i=0; i<24; ++i) {
			uint triangle_idx = i / 3;
			glm::vec4 color;
			if (number(triangle_idx + 1) * 0.125 > progress) {
				color = glm::vec4(1.0, 1.0, 1.0, 0.8);
			}
			else {
				color = glm::vec4(1.0, 1.0, 0.0, 0.1);
			}

			ptr[0] = pos[idxs[i]].x;
			ptr[1] = pos[idxs[i]].y;
			ptr[2] = color.r;
			ptr[3] = color.g;
			ptr[4] = color.b;
			ptr[5] = color.a;
			ptr += 6;
		}
	}

	context->set_data(data);
	delete[] data;

	//std::cout << *context << "\n";
	//context->show_data();
}


void Strategy::update_explosion() {
	GLDrawContext * context= _gl_draw_manager->get_context("explosion");

	context->_n_pts = 0;
	for (uint i=0; i<N_MAX_FRAGMENTS; ++i) {
		if (_map->_explosion_system->_fragments[i]->_is_alive) {
			context->_n_pts += 36;
		}
	}

	if (context->empty()) {
		return;
	}

	float * data = new float[context->data_size()];
	float * ptr = data;

	for (uint i=0; i<N_MAX_FRAGMENTS; ++i) {
		ExplosionFragment * fragment = _map->_explosion_system->_fragments[i];
		if (!fragment->_is_alive) {
			continue;
		}

		std::vector<pt_3d> norms = fragment->_bbox->normals();

		for (uint i=0; i<12; ++i) {
			for (auto & j : BBox::triangles_idxs[i]) {
				ptr[0] = float(fragment->_bbox->_pts[j].x);
				ptr[1] = float(fragment->_bbox->_pts[j].y);
				ptr[2] = float(fragment->_bbox->_pts[j].z);
				ptr[3] = fragment->_color.r;
				ptr[4] = fragment->_color.g;
				ptr[5] = fragment->_color.b;
				ptr[6] = fragment->_opacity;
				ptr[7] = float(norms[i / 2].x);
				ptr[8] = float(norms[i / 2].y);
				ptr[9] = float(norms[i / 2].z);
				ptr += 10;
			}
		}
	}

	context->set_data(data);
	delete[] data;

	//context->show_data();
}


void Strategy::update_barrier_obj(BarrierType * barrier_type) {
	GLDrawContext * context= _gl_draw_manager->get_context(barrier_type->_name);

	context->_n_pts = barrier_type->_obj_data->_n_pts;
	context->set_data(barrier_type->_obj_data->_data, 0);
}


void Strategy::update_barrier_matrices(BarrierType * barrier_type) {
	GLDrawContext * context= _gl_draw_manager->get_context(barrier_type->_name);

	context->_n_instances = 0;
	for (auto & barrier : _map->_barriers) {
		if (barrier->_type == barrier_type) {
			context->_n_instances++;
		}
	}

	if (context->empty(1)) {
		return;
	}

	float * data = new float[context->_n_instances * (16 + 3)];
	float * ptr = data;
	for (auto & barrier : _map->_barriers) {
		if (barrier->_type == barrier_type) {
			const float * unit_data = glm::value_ptr(glm::mat4(barrier->_model2world));
			std::memcpy(ptr, unit_data, 16 * sizeof(float));
			ptr += 16;
		}
	}

	context->set_data(data, 1);
	delete[] data;
	//context->show_data(1);
}


void Strategy::update_all(time_point t) {
	update_select();
	update_grid();
	update_bbox();
	update_path();
	update_edit_map();
	update_cursor();
	update_elevation();
	update_tree_stone();
	update_river();
	update_lake();
	update_sea();
	update_unit_life();
	update_selection();
	update_fow_texture();
	update_construction(t);
	update_explosion();
	for (auto & unit_type : _map->_unit_types) {
		update_unit_matrices(unit_type.second);
	}
	for (auto & ammo_type : _map->_ammo_types) {
		update_ammo_obj(ammo_type.second);
		update_ammo_matrices(ammo_type.second);
	}
	for (auto & barrier_type : _map->_barrier_types) {
		update_barrier_obj(barrier_type.second);
		update_barrier_matrices(barrier_type.second);
	}
}


void Strategy::update_text() {
	// LENT lorsqu'il y a beaucoup d'units
	/*std::vector<Text3D> texts_3d;

	for (auto & team : _map->_teams) {
		for (auto & unit : team->_units) {
			if (unit->_unit_status != UNIT_INACTIVE) {
				texts_3d.push_back(Text3D(unit->_type->_name + " " + std::to_string(unit->_id), glm::vec3(unit->_bbox->_aabb->_vmin)+ glm::vec3(0.0, 0.0, 3.0), 0.01, glm::vec4(0.7f, 0.6f, 0.5f, 1.0f)));
			}
		}
	}

	_font->set_text(texts_3d);*/

	std::vector<Text> texts_2d;
	
	std::string s_pos = glm_to_string(_cursor_world_position);
	texts_2d.push_back(Text(s_pos, glm::vec2(-4.8, 3.0), 0.003, glm::vec4(0.7f, 0.6f, 0.5f, 1.0f)));
	
	if (_cursor_in_world) {
		PathFinderVertexData * vertex_data = _map->_path_finder->get_vertex_data(_map->_path_finder->pt2closest_id(pt_2d(_cursor_world_position)));
		/*GraphEdge edge = _map->_path_finder->get_edge(_map->_path_finder->pt2closest_edge(pt_2d(_cursor_world_position)));
		GraphEdge opposite_edge = _map->_path_finder->opposite_edge(edge);
		EdgeData * data = (EdgeData *)(edge._data);
		EdgeData * opposite_data = (EdgeData *)(opposite_edge._data);*/

		std::string str_terrain = vertex_data->_type;
		if (vertex_data->_gmo != NULL) {
			str_terrain += " ; gmo id = " + std::to_string(vertex_data->_gmo->_id);
		}
		else {
			str_terrain += " ; gmo id = NULL";
		}
		//str_terrain += " ; " + std::to_string(data->_delta_elevation[_map->_unit_types[_config->_visible_grid_unit_type]]);
		//str_terrain += " ; " + std::to_string(opposite_data->_delta_elevation[_map->_unit_types[_config->_visible_grid_unit_type]]);
		str_terrain += " ; " + std::to_string(_map->_elevation->alti2diffuse_texture_idx(_cursor_world_position.z));
		
		texts_2d.push_back(Text(str_terrain, glm::vec2(-1.5, 3.0), 0.003, glm::vec4(0.7f, 0.6f, 0.5f, 1.0f)));
	}

	if (_cursor_hover_unit != NULL) {
		std::string str_unit = _cursor_hover_unit->_team->_name + " id = " + std::to_string(_cursor_hover_unit->_id);
		texts_2d.push_back(Text(str_unit, glm::vec2(0.5, 3.0), 0.003, glm::vec4(0.7f, 0.6f, 0.5f, 1.0f)));
	}

	_font->set_text(texts_2d);
}


void Strategy::update_angles() {
	_angle_river += RIVER_ANGLE_SPEED;
	while (_angle_river > 2.0 * M_PI) {
		_angle_river -= 2.0 * M_PI;
	}

	_angle_lake += LAKE_ANGLE_SPEED;
	while (_angle_lake > 2.0 * M_PI) {
		_angle_lake -= 2.0 * M_PI;
	}

	_angle_sea += SEA_ANGLE_SPEED;
	while (_angle_sea > 2.0 * M_PI) {
		_angle_sea -= 2.0 * M_PI;
	}

}


bool Strategy::mouse_button_down(InputState * input_state, time_point t) {
	if (_ihm->mouse_button_down(input_state, t)) {
		return true;
	}

	if (input_state->_left_mouse && _cursor_in_world) {
		if (_config->_edit) {
			if (_config->_edit_mode == ADD_ELEMENT) {
				if (_config->_element_type == "tree") {
					_map->add_trees("oak", pt_2d(_cursor_world_position), _config->_n_trees, _config->_trees_dispersion);
					update_tree_stone();
					update_grid();
				}
				else if (_config->_element_type == "stone") {
					_map->add_stones("dark_stone", pt_2d(_cursor_world_position), _config->_n_stones, _config->_stones_dispersion);
					update_tree_stone();
					update_grid();
				}
				else if (_config->_element_type == "river") {
					_map->add_river(pt_2d(_cursor_world_position));
					update_river();
					update_grid();
					update_elevation();
				}
				else if (_config->_element_type == "lake") {
					_map->add_lake(pt_2d(_cursor_world_position));
					update_lake();
					update_grid();
				}
				return true;
			}
			
			else if (_config->_edit_mode == EDIT_ELEVATION) {
				AABB_2D * aabb = new AABB_2D(pt_2d(_cursor_world_position) - pt_2d(_config->_elevation_radius), 2.0 * pt_2d(_config->_elevation_radius));
				_map->remove_elements_in_aabb(aabb);
				_map->remove_units_in_aabb(aabb);
				delete aabb;

				_map->_elevation->set_alti_disk(pt_2d(_cursor_world_position), _config->_elevation_radius, _config->_elevation_mode, _config->_elevation_factor, _config->_elevation_exponent);
				_map->sync2elevation();

				update_elevation();
				update_grid();
				update_tree_stone();
				return true;
			}
			
			else if (_config->_edit_mode == ERASE) {
				AABB_2D * aabb = new AABB_2D(pt_2d(_cursor_world_position) - pt_2d(_config->_erase_radius), 2.0 * pt_2d(_config->_erase_radius));
				_map->remove_elements_in_aabb(aabb);
				_map->remove_units_in_aabb(aabb);
				delete aabb;
				
				update_grid();
				update_tree_stone();
				update_river();
				update_lake();
				_cursor_hover_unit = NULL;
				return true;
			}
		}
	
		else {
			if (_config->_play_mode == ACTION_UNIT && _config->_unit_action_mode == MOVE) {
				if (_move_unit_ok) {
					get_selected_team()->selected_units_goto(_cursor_world_position);
					return true;
				}
			}

			else if (_config->_play_mode == ACTION_UNIT && _config->_unit_action_mode == ATTACK) {
				if (_attack_unit_ok) {
					get_selected_team()->selected_units_attack(_cursor_hover_unit, t, _config->_fow_active);
					return true;
				}
			}
			
			else if (_config->_play_mode == ADD_UNIT) {
				if (_add_unit_ok && _fow_ok) {
					Unit * unit = get_selected_team()->add_unit(_map->_unit_types[_config->_add_unit_type], pt_2d(_cursor_world_position), t);
					if (_config->_units_paused) {
						unit->_paused = true;
					}
					else {
						unit->_paused = false;
					}
					return true;
				}
			}

			else if (_config->_play_mode == ADD_BARRIER) {
				if (_add_barrier_ok) {
					_map->add_barrier(_config->_add_barrier_type, pt_2d(_cursor_world_position), _config->_orientation);
					update_grid();
					return true;
				}
			}
		}
	}

	if (_view_system->mouse_button_down(input_state, t)) {
		return true;
	}

	return false;
}


bool Strategy::mouse_button_up(InputState * input_state, time_point t) {
	if (_view_system->mouse_button_up(input_state, t)) {
		//return true; // on veut récupérer le _rect de view_system dans strategy->mouse_button_up
	}

	if (_config->_edit) {

	}
	else {
		if (_config->_play_mode == SELECT_UNIT) {
			if (_view_system->_new_single_selection) {
				_view_system->_new_single_selection = false;
				for (auto & unit : get_selected_team()->_units) {
					unit->_selected = false;
					if (unit->_unit_status == UNIT_UNDER_CONSTRUCTION || unit->_unit_status == UNIT_INACTIVE) {
						continue;
					}
					if (_view_system->single_selection_intersects_aabb(unit->_bbox->_aabb)) {
						unit->_selected = true;
					}
				}
			}
			else if (_view_system->_new_rect_selection) {
				_view_system->_new_rect_selection = false;
				for (auto & unit : get_selected_team()->_units) {
					unit->_selected = false;
					if (unit->_unit_status == UNIT_UNDER_CONSTRUCTION || unit->_unit_status == UNIT_INACTIVE) {
						continue;
					}
				
					if (_view_system->rect_selection_intersects_bbox(unit->_bbox)) {
						unit->_selected = true;
					}
				}
			}
			
			return true;
		}
	}

	return false;
}


bool Strategy::mouse_motion(InputState * input_state, time_point t) {	
	if (_view_system->mouse_motion(input_state, t)) {
		return true;
	}

	if (_ihm->mouse_motion(input_state, t)) {
		_cursor_hover_ihm = true;
	}
	else {
		_cursor_hover_ihm = false;
	}

	_cursor_world_position = _view_system->screen2world_depth(input_state->_x, input_state->_y, _depth_read->_depth);
	//std::cout << glm_to_string(_cursor_world_position) << "\n";
	if (_map->_elevation->in_boundaries(pt_2d(_cursor_world_position))) {
		_cursor_in_world = true;
	}
	else {
		_cursor_in_world = false;
	}

	std::vector<Unit *> selected_units = get_selected_team()->get_selected_units();

	if (_cursor_in_world) {
		if (_config->_fow_active) {
			_fow_ok = get_selected_team()->fow_check(pt_2d(_cursor_world_position));
		}
		else {
			_fow_ok = true;
		}
		
		_add_unit_ok = get_selected_team()->add_unit_check(_map->_unit_types[_config->_add_unit_type], pt_2d(_cursor_world_position), _config->_fow_active, true);

		_add_barrier_ok = get_selected_team()->add_barrier_check(_map->_barrier_types[_config->_add_barrier_type], pt_2d(_cursor_world_position), _config->_orientation, _config->_fow_active);

		_move_unit_ok = true;
		if (selected_units.empty()) {
			_move_unit_ok = false;
		}
		else {
			for (auto & unit : selected_units) {
				if (!get_selected_team()->move_unit_check(unit, pt_2d(_cursor_world_position), _config->_fow_active)) {
					_move_unit_ok = false;
					break;
				}
			}
		}

		_cursor_hover_unit = NULL;
		for (auto & team : _map->_teams) {
			for (auto & unit : team->_units) {
				if (!unit->is_life_draw()) {
					continue;
				}
				if (_view_system->pt_2d_intersects_aabb(_view_system->screen2gl(input_state->_x, input_state->_y), unit->_bbox->_aabb, _depth_read->_depth)) {
					_cursor_hover_unit = unit;
					break;
				}
			}
			if (_cursor_hover_unit != NULL) {
				break;
			}
		}
		
		_attack_unit_ok = true;
		if (_cursor_hover_unit == NULL) {
			_attack_unit_ok = false;
		}
		else if (_cursor_hover_unit->_team == get_selected_team()) {
			_attack_unit_ok = false;
		}
		else {
			if (selected_units.empty()) {
				_attack_unit_ok = false;
			}
			for (auto & unit : selected_units) {
				if (!get_selected_team()->attack_unit_check(unit, _cursor_hover_unit, _config->_fow_active)) {
					_attack_unit_ok = false;
					break;
				}
			}
		}
	}
	
	else {
		_fow_ok = _add_unit_ok = _move_unit_ok = _attack_unit_ok = _add_barrier_ok = false;
		_cursor_hover_unit = NULL;
	}

	return false;
}


bool Strategy::key_down(InputState * input_state, SDL_Keycode key, time_point t) {
	if (_view_system->key_down(input_state, key, t)) {
		return true;
	}

	if (_ihm->key_down(input_state, key, t)) {
		return true;
	}

	if (key == SDLK_a) {
		_config->_orientation -= 0.1;
		while (_config->_orientation < 0.0) {
			_config->_orientation += 2.0 * M_PI;
		}
		return true;
	}
	else if (key == SDLK_z) {
		_config->_orientation += 0.1;
		while (_config->_orientation >= 2.0 * M_PI) {
			_config->_orientation -= 2.0 * M_PI;
		}
		return true;
	}

	if (key == SDLK_SPACE) {
		//std::cout << _map->_path_finder->_inputs.size() << "\n";
		//_map->_explosion_system->_configs["explosion1"]->DEBUG("../data/explosions/explosion1.json");
		std::cout << _fow_ok << " ; " << _move_unit_ok << "\n";
		return true;
	}
	return false;
}


bool Strategy::key_up(InputState * input_state, SDL_Keycode key, time_point t) {
	if (_view_system->key_up(input_state, key, t)) {
		return true;
	}

	return true;
}

