#ifndef A_STAR_H
#define A_STAR_H

#include <string>
#include <map>
#include <set>
#include <numeric>

#include "utility/typedefs.h"
#include "pathfind/graph.h"
#include "geometry/bbox_2d.h"
#include "geometry/geom_2d.h"


enum A_STAR_MODE {A_STAR_SIMPLE, A_STAR_ANNOTED, A_STAR_ABSTRACT};

const number PATH_FIND_OBSTACLE_THRESH = 1000.0;

const uint GMO_TYPE_MAX_N_GRID_SIZE = 5;


struct AStarVertexData {
	std::string _type;
	std::map<std::string, uint> _clearance; // utilisé dans le cas Annoted A*
	bool _changed;
};


struct AStarEdgeData {
	std::string _type;
	std::map<std::string, number> _weight; // utilisé dans le cas abstract
};


struct GridMovingObjectType {
	GridMovingObjectType();
	GridMovingObjectType(std::string name, number size, std::map<std::string, number> vertex_cost, std::map<std::string, number> edge_cost);
	~GridMovingObjectType();


	std::string _name;
	number _size;
	uint _n_grid_size;
	std::map<std::string, number> _vertex_cost;
	std::map<std::string, number> _edge_cost;
};


struct Path {
	Path();
	Path(GridMovingObjectType * type, uint start, uint goal);
	~Path();
	friend std::ostream & operator << (std::ostream & os, Path & p);


	GridMovingObjectType * _type;
	uint _start;
	uint _goal;
	std::vector<uint> _path;
	std::vector<number> _cost;
	number _total_cost;
};


number heuristic(Graph * graph, uint i, uint j);
number a_star_cost(Graph * graph, GridMovingObjectType * type, uint from, uint to);
number annoted_a_star_cost(Graph * graph, GridMovingObjectType * type, uint from, uint to);
number abstract_a_star_cost(Graph * graph, GridMovingObjectType * type, uint from, uint to);
bool a_star(A_STAR_MODE mode, Graph * graph, Path * path, AABB_2D * aabb = NULL);


#endif
