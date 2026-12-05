#ifndef CONST_H
#define CONST_H

#include <string>
#include <iostream>

#include "typedefs.h"
#include "utile.h"


struct LIGHTING_CONFIG {
	float _ambient_strength;
	float _diffuse_strength;
	float _specular_strength;
	float _shininess;
};

const LIGHTING_CONFIG AMMO_LIGHTING_CONFIG = {0.1f, 1.5f, 0.5f, 32.0f};
const LIGHTING_CONFIG ELEVATION_LIGHTING_CONFIG = {0.1f, 1.5f, 0.5f, 32.0f};
const LIGHTING_CONFIG EXPLOSION_LIGHTING_CONFIG = {0.1f, 1.5f, 0.5f, 32.0f};
const LIGHTING_CONFIG LAKE_LIGHTING_CONFIG = {0.1f, 1.5f, 0.5f, 32.0f};
const LIGHTING_CONFIG RIVER_LIGHTING_CONFIG = {0.1f, 1.5f, 0.5f, 32.0f};
const LIGHTING_CONFIG SEA_LIGHTING_CONFIG = {0.1f, 1.5f, 0.5f, 32.0f};
const LIGHTING_CONFIG ELEMENT_LIGHTING_CONFIG = {0.1f, 1.5f, 0.5f, 32.0f};
const LIGHTING_CONFIG UNIT_LIGHTING_CONFIG = {0.1f, 1.5f, 2.5f, 32.0f};
const LIGHTING_CONFIG BARRIER_LIGHTING_CONFIG = {0.1f, 1.5f, 0.5f, 32.0f};


// dimensions écran
//const int MAIN_WIN_WIDTH = 1280;
const int MAIN_WIN_WIDTH = 1024;
const int MAIN_WIN_HEIGHT = 1024;
const float GL_WIDTH = 10.0f;
const float GL_HEIGHT = GL_WIDTH * (float)(MAIN_WIN_HEIGHT) / (float)(MAIN_WIN_WIDTH);

const uint TEXTURE_SIZE = 512;

const glm::vec4 SELECTED_UNIT_COLOR(1.0f, 1.0f, 0.0f, 0.7f);
const glm::vec4 EDIT_MAP_COLOR(0.0f, 1.0f, 1.0f, 1.0f);
const glm::vec4 SELECT_COLOR(1.0f, 1.0f, 0.0f, 0.5f);

const number Z_OFFSET_EDGE = 0.05;
const number Z_OFFSET_UNIT = 0.05;
const number Z_OFFSET_PATH = 0.5;
const number Z_OFFSET_EDIT_MAP = 0.5;
const number Z_OFFSET_UNIT_PATH_BBOX = 0.5;
const number Z_OFFSET_SELECTION = 0.2;
const number Z_OFFSET_ATTACK_UNIT = 0.2;
const number Z_OFFSET_MOVE_UNIT = 0.2;
const number Z_FOW = 1.0;

const glm::vec3 LIGHT_POSITION(0.0f, 0.0f, 1000.0f);
const glm::vec3 LIGHT_COLOR(1.0f);
const glm::vec4 FOG_COLOR(0.5f, 0.5f, 0.5f, 1.0f);
const number FOG_START = 100.0;
const number FOG_END = 500.0;

const float FOW_UNWATCHED_MIX = 0.7f;
const glm::vec4 FOW_COLOR(0.5f, 0.5f, 0.5f, 1.0f);

const number PATH_START_CROSS_SIZE = 1.0;
const glm::vec4 PATH_START_CROSS_COLOR(1.0f, 0.0f, 1.0f, 1.0f);
const number PATH_GOAL_CROSS_SIZE = 1.0;
const glm::vec4 PATH_GOAL_CROSS_COLOR(1.0f, 0.0f, 1.0f, 1.0f);

const uint EDIT_MAP_N_VERTICES_PER_CIRCLE = 32;
const uint SELECTION_N_VERTICES_PER_CIRCLE = 8;
const uint ATTACK_UNIT_N_VERTICES_PER_CIRCLE = 8;

const number DEFAULT_ATTACK_UNIT_CIRCLE_RADIUS = 1.0;
const number MOVE_UNIT_SEGMENT_SIZE = 1.5;

const pt_2d MAP_ORIGIN(-500.0, -500.0);
const pt_2d MAP_SIZE(1000.0, 1000.0);
const pt_2d PATH_RESOLUTION(4.0);
const pt_2d ELEVATION_RESOLUTION(2.0);
const pt_2d SEA_RESOLUTION(100.0);
const uint FOW_TEXTURE_SIZE = 128;

const number RIVER_ANGLE_SPEED = 0.1;

const number LAKE_WAVE_AMPLITUDE = 0.2;
const number LAKE_WAVE_FREQ = 2.0;
const number LAKE_ANGLE_SPEED = 0.1;

const number SEA_WAVE_AMPLITUDE = 0.4;
const number SEA_WAVE_FREQ = 0.05;
const number SEA_LEVEL = 0.0;
const glm::vec4 SEA_COLOR(0.4f, 0.8f, 0.9f, 0.4f);
const number SEA_SHININESS = 10.0;
const number SEA_ANGLE_SPEED = 0.02;

const uint STONE_N_POINTS_HULL = 30;

const uint BRANCH_N_POINTS_PER_CIRCLE = 6;
const uint N_PTS_PER_BRANCH_SIDE = BRANCH_N_POINTS_PER_CIRCLE * 6;
const uint N_PTS_PER_BRANCH_BOTTOM = BRANCH_N_POINTS_PER_CIRCLE * 3;
const uint N_PTS_PER_BRANCH_TOP = BRANCH_N_POINTS_PER_CIRCLE * 3;

// pas 0.0 pour qu'il n'y ait pas de z-fight avec SEA_LEVEL = 0.0
const number DEFAULT_ELEVATION = -0.01;

const pt_2d DEFAULT_OVERVIEW_POSITION(4.0, 2.8);
const pt_2d DEFAULT_OVERVIEW_SIZE(2.0, 2.0);
const number Z_OVERVIEW = -10.0;
const number DEFAULT_OVERVIEW_ALPHA = 0.7;
const number OVERVIEW_TEXTURE_SIZE = 1024;

const number FLY_ALTI = 12.0;
const number TAKEOFF_SPEED = 0.1;
const number LANDING_SPEED = 0.05;

const uint IA_MAX_MOVING_TRY = 10;
const uint IA_MAX_CONSTRUCTION_TRY = 10;

const uint N_MAX_UNITS_PER_TEAM = 100;


enum PLAY_MODE {SELECT_UNIT, ADD_UNIT, ACTION_UNIT, ADD_BARRIER};
enum EDIT_MODE {ADD_ELEMENT, EDIT_ELEVATION, ERASE};
enum UNIT_ACTION_MODE {WAIT, WATCH, MOVE, ATTACK, DESTROY};

enum UNIT_STATUS {UNIT_WATCHING, UNIT_PREPARING_ATTACK, UNIT_ATTACKING, UNIT_SHOOTING, UNIT_DESTROYED, UNIT_UNDER_CONSTRUCTION, UNIT_INACTIVE};
std::string unit_status2str(UNIT_STATUS mode);
UNIT_STATUS str2unit_status(std::string s);

enum UNIT_HIT_STATUS {NO_HIT, HIT_ASCEND, HIT_DESCEND, FINAL_HIT};

enum ELEVATION_MODE {ELEVATION_ZERO, ELEVATION_PLUS, ELEVATION_MINUS, ELEVATION_UNKNOWN};
ELEVATION_MODE str2elevation_mode(std::string s);
std::string elevation_mode2str(ELEVATION_MODE e);

enum VISIBLE_GRID_TYPE {ELEVATION, TERRAIN, UNITS_POSITION};
std::string visible_grid2str(VISIBLE_GRID_TYPE v);

enum FOW_STATUS {UNDISCOVERED, DISCOVERED, WATCHED};

#endif
