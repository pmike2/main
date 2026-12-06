#ifndef STRATEGY_H
#define STRATEGY_H

#include <string>
#include <vector>

#include <OpenGL/gl3.h>
#include <glm/glm.hpp>

#include "view_system.h"
#include "scene_manager.h"
#include "gl_utils.h"
#include "input_state.h"
#include "font.h"
#include "typedefs.h"
#include "repere.h"
#include "gl_ihm.h"
#include "gl_draw.h"
#include "animated_obj.h"
#include "depth_read.h"

#include "const.h"
#include "map.h"
#include "overview.h"


struct StrategyConfig {
	StrategyConfig();
	StrategyConfig(fs elevation_rand_dir);
	void set_rand_config(std::string config_name);
	~StrategyConfig();


	bool _edit;
	bool _show_info;
	bool _units_paused;
	bool _fow_active;
	PLAY_MODE _play_mode;
	EDIT_MODE _edit_mode;
	UNIT_ACTION_MODE _unit_action_mode;
	VISIBLE_GRID_TYPE _visible_grid_type;
	std::string _add_unit_type;
	std::string _element_type;
	std::string _add_barrier_type;
	ELEVATION_MODE _elevation_mode;
	number _elevation_radius;
	number _elevation_factor;
	number _elevation_exponent;
	number _trees_dispersion;
	number _stones_dispersion;
	number _erase_radius;
	number _orientation;
	uint _n_trees;
	uint _n_stones;
	uint _selected_team_idx;
	std::map<std::string, ElevationRandConfig *> _rand_configs;
	ElevationRandConfig * _current_rand_config;
};


class Strategy {
public:
	Strategy();
	Strategy(GLSDL * gl_sdl, ScreenGL * screengl, time_point t);
	~Strategy();

	void add_fow();
	void add_animated_model(AnimatedObjModel * model);
	void add_biomes();

	Team * get_selected_team();
	void zoom2first_unit_of_selected_team();
	
	void set_ihm();
	
	void draw_debug();
	void draw_select();
	void draw_linear(std::string context_name);
	void draw_dash(std::string context_name, number dash_size, number gap_size, number thickness);
	void draw_tree_stone(ViewSystem * view_system, bool fog_active);
	void draw_elevation(ViewSystem * view_system, bool fog_active);
	void draw_elevation_depth(ViewSystem * view_system);
	void draw_lake(ViewSystem * view_system, bool fog_active);
	void draw_river(ViewSystem * view_system, bool fog_active);
	void draw_sea(ViewSystem * view_system, bool fog_active);
	void draw_unit(UnitType * unit_type, ViewSystem * view_system, bool fog_active);
	void draw_unit_life();
	void draw_ammo(AmmoType * ammo_type, ViewSystem * view_system, bool fog_active);
	void draw_construction();
	void draw_explosion(ViewSystem * view_system, bool fog_active);
	void draw_barrier(BarrierType * barrier_type, ViewSystem * view_system, bool fog_active);
	void draw(InputState * input_state);
	
	void anim(time_point t);
	
	glm::vec4 get_grid_edge_color(uint from, uint to);
	glm::vec4 get_path_color(number weight);
	
	void update_debug();
	void update_select();
	void update_grid();
	void update_bbox();
	void update_path();
	void update_edit_map();
	void update_cursor();
	void update_elevation();
	void update_tree_stone();
	void update_river();
	void update_lake();
	void update_sea();
	//void update_unit_obj(UnitType * unit_type);
	void update_unit_matrices(UnitType * unit_type);
	void update_unit_life();
	void update_ammo_obj(AmmoType * ammo_type);
	void update_ammo_matrices(AmmoType * ammo_type);
	void update_selection();
	void update_fow_texture();
	void update_construction(time_point t);
	void update_explosion();
	void update_barrier_obj(BarrierType * barrier_type);
	void update_barrier_matrices(BarrierType * barrier_type);
	void update_all(time_point t);
	
	void update_text();
	void update_angles();
	
	bool mouse_button_down(InputState * input_state, time_point t);
	bool mouse_button_up(InputState * input_state, time_point t);
	bool mouse_motion(InputState * input_state, time_point t);
	bool key_down(InputState * input_state, SDL_Keycode key, time_point t);
	bool key_up(InputState * input_state, SDL_Keycode key, time_point t);

	
	GLSDL * _gl_sdl;
	GLDrawManager * _gl_draw_manager;
	Font * _font;
	ViewSystem * _view_system;
	SceneManager * _scene_manager;
	Repere * _repere;
	GLIHM * _ihm;
	Map * _map;
	StrategyConfig * _config;
	OverView * _overview;
	DepthRead * _depth_read;

	pt_3d _cursor_world_position;
	bool _cursor_in_world;
	bool _cursor_hover_ihm;
	Unit * _cursor_hover_unit;

	bool _fow_ok, _add_unit_ok, _move_unit_ok, _attack_unit_ok, _add_barrier_ok;

	number _angle_lake, _angle_river, _angle_sea;
};

#endif
