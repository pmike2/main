#ifndef CONST_H
#define CONST_H

#include <string>

#include "utility/typedefs.h"


const int MAIN_WIN_WIDTH = 1024;
const int MAIN_WIN_HEIGHT = 1024;
const float GL_WIDTH = 10.0f;
const float GL_HEIGHT = GL_WIDTH * (float)(MAIN_WIN_HEIGHT) / (float)(MAIN_WIN_WIDTH);

const pt_2d GRID_ORIGIN(-500.0, -500.0);
const pt_2d GRID_SIZE(1000.0, 1000.0);
const pt_2d GRID_RESOLUTION(4.0);

/*const pt_2d GRID_ORIGIN(-50.0, -50.0);
const pt_2d GRID_SIZE(100.0, 100.0);
const pt_2d GRID_RESOLUTION(2.0);*/

const uint CLUSTER_SIZE = 10;


const number GRID_CENTER_SIZE_RATIO = 0.1;
const number ENTRANCE_CENTER_SIZE_RATIO = 0.2;

const float Z_EDGE = 0.0;
const float Z_CENTER = 0.01;
const float Z_GMO = 0.02;
const float Z_GMO_PATH = 0.03;
const float Z_FONT = 0.04;
const float Z_ENTRANCES = 0.05;
const float Z_CLUSTER = 0.06;
const float Z_CLUSTER_PATH = 0.07;
const float Z_ABSTRACT_PATH = 0.08;

const glm::vec4 SELECT_COLOR(1.0f, 1.0f, 0.0f, 0.5f);

#endif
