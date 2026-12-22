#ifndef PATH_FIND_H
#define PATH_FIND_H

#include <string>
#include <vector>
#include <set>
#include <algorithm>
#include <map>

#include <glm/glm.hpp>

#include "utility/typedefs.h"
#include "geometry/bbox_2d.h"
#include "geometry/polygon_2d.h"
#include "pathfind/graph.h"
#include "pathfind/a_star.h"


const uint WAIT_N_MS = 3000;
const uint PATH_FIND_N_MS = 50;


enum GMO_STATUS {GMO_IDLE, GMO_MOVING, GMO_WAITING};

std::string gmo_status2str(GMO_STATUS status);


struct GridMovingObject {
	GridMovingObject();
	GridMovingObject(GridMovingObjectType * type, pt_2d pos);
	~GridMovingObject();
	void set_speed(number speed);


	uint _id;
	GridMovingObjectType * _gmo_type;
	AABB_2D * _aabb_gmo;
	std::vector<uint> _path;
	std::vector<number> _path_cost;
	uint _idx_path;
	GMO_STATUS _gmo_status;
	time_point _t_wait;
	number _speed;
	pt_2d _direction;
};


struct PathFinderInput {
	PathFinderInput();
	PathFinderInput(GridMovingObject * gmo, uint goal);
	~PathFinderInput();

	GridMovingObject * _gmo;
	uint _goal;
	bool _valid;
};


struct PathFinder : public GraphGrid {
	PathFinder();
	PathFinder(A_STAR_MODE a_star_mode, pt_2d origin, pt_2d size, uint n_ligs, uint n_cols, time_point t);
	~PathFinder();

	void add_gmo_type(std::string name, number size, std::map<std::string, number> vertex_cost, std::map<std::string, number> edge_cost);
	void add_gmo_type(GridMovingObjectType * gmo_type);
	GridMovingObjectType * get_gmo_type(std::string name);

	AStarVertexData * get_vertex_data(const GraphVertex & vertex);
	AStarVertexData * get_vertex_data(uint id_vertex);
	AStarVertexData * get_vertex_data(int col, int lig);
	AStarEdgeData * get_edge_data(const GraphEdge & edge);
	AStarEdgeData * get_edge_data(uint from , uint to);
	
	void compute_clearance();
	void set_changed2false();

	void init_gmo(GridMovingObject * gmo);
	void goto_gmo(GridMovingObject * gmo, uint id_vertex, bool cancel_if_expecting_path);
	void goto_gmo(GridMovingObject * gmo, pt_2d target, bool cancel_if_expecting_path);
	void goto_gmo(std::vector<GridMovingObject *> gmos, pt_2d target, bool cancel_if_expecting_path);
	void stop_gmo(GridMovingObject * gmo);
	void remove_gmo(GridMovingObject * gmo);
	void clear();

	void set_vertex(std::string type);
	void set_vertex(uint v, std::string type);
	void set_vertex(std::vector<uint> v_list, std::string type);
	void set_vertex(AABB_2D * aabb, std::string type);
	void set_vertex(Polygon2D * polygon, std::string type);
	void set_vertex(pt_2d center, pt_2d size, std::string type);

	void set_edge(uint from, uint to, std::string type);
	void set_edge(std::string type);
	void set_edge(AABB_2D * aabb, std::string type);
	void set_edge(pt_2d center, pt_2d size, std::string type);

	bool is_vertex_obstacle(GridMovingObjectType * gmo_type, const GraphVertex & vertex);
	bool is_vertex_obstacle(GridMovingObjectType * gmo_type, uint id_vertex);
	bool is_vertex_obstacle(GridMovingObjectType * gmo_type, int col, int lig);
	bool is_vertex_obstacle(std::string gmo_type_name, uint id_vertex);
	bool is_vertex_obstacle(std::string gmo_type_name, int col, int lig);

	bool is_gmo_expecting_path(GridMovingObject * gmo);

	void parse_input_queue(time_point t);
	virtual bool path_find(PathFinderInput * input);
	void anim_gmos(std::vector<GridMovingObject *> & gmos, time_point t);


	A_STAR_MODE _a_star_mode;
	std::vector<GridMovingObjectType *> _gmo_types;
	std::deque<PathFinderInput *> _inputs;
	time_point _t_last_path_find;

	static uint _next_gmo_id;
};


struct PathFinderSimple : public PathFinder {
	PathFinderSimple();
	PathFinderSimple(A_STAR_MODE a_star_mode, pt_2d origin, pt_2d size, uint n_ligs, uint n_cols, time_point t);
	~PathFinderSimple();
	bool path_find(PathFinderInput * input) override;
};

#endif
