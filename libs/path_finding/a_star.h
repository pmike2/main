#ifndef A_STAR_H
#define A_STAR_H

#include <string>
#include <map>

#include "typedefs.h"


const number PATH_FIND_OBSTACLE_THRESH = 1000.0;


struct AStarVertexData {
	std::string _type;
};


struct AStarEdgeData {
	std::string _type;
};


struct AnnotedAStarVertexData {
	std::string _type;
	std::map<std::string, uint> _clearance;
};


struct AnnotedAStarEdgeData {
	std::string _type;
};


struct GridMovingObjectType {
	GridMovingObjectType();
	GridMovingObjectType(std::string name, uint n_grid_size, std::map<std::string, number> vertex_cost, std::map<std::string, number> edge_cost);
	~GridMovingObjectType();


	std::string _name;
	uint _n_grid_size;
	std::map<std::string, number> _vertex_cost;
	std::map<std::string, number> _edge_cost;
};


number heuristic(Graph * graph, uint i, uint j);
number a_star_cost(Graph * graph, GridMovingObjectType * type, uint from, uint to);
number annoted_a_star_cost(Graph * graph, GridMovingObjectType * type, uint from, uint to);
void a_star(bool annoted, Graph * graph, GridMovingObjectType * type, uint start, uint goal, std::vector<uint> & result_path, std::vector<number> & result_cost);


#endif
