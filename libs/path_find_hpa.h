#ifndef PATH_FIND_HIERARCHICAL
#define PATH_FIND_HIERARCHICAL

#include <string>
#include <vector>
#include <set>
#include <algorithm>
#include <map>

#include <glm/glm.hpp>

#include "graph.h"
#include "typedefs.h"
#include "bbox_2d.h"
#include "polygon_2d.h"


const number PATH_FIND_OBSTACLE_THRESH = 1000.0;

const uint N_VERTICES_CHECK = 4;

const uint WAIT_N_MS = 3000;
const uint PATH_FIND_N_MS = 50;


enum GMO_STATUS {GMO_IDLE, GMO_MOVING, GMO_WAITING};

std::string gmo_status2str(GMO_STATUS status);


struct GridMovingObjectTypeHPA {
	GridMovingObjectTypeHPA();
	GridMovingObjectTypeHPA(std::string name, std::map<std::string, number> vertex_cost, std::map<std::string, number> edge_cost);
	~GridMovingObjectTypeHPA();


	std::string _name;
	std::map<std::string, number> _vertex_cost;
	std::map<std::string, number> _edge_cost;
};


struct GridMovingObjectHPA {
	GridMovingObjectHPA();
	GridMovingObjectHPA(GridMovingObjectTypeHPA * type, pt_2d pos, pt_2d size);
	~GridMovingObjectHPA();
	void set_speed(number speed);


	uint _id;
	GridMovingObjectTypeHPA * _gmo_type;
	AABB_2D * _aabb_gmo;
	std::vector<uint> _path;
	std::vector<number> _path_cost;
	uint _idx_path;
	std::vector<uint> _vertices;
	GMO_STATUS _gmo_status;
	time_point _t_wait;
	uint _n_grid_size;
	number _speed;
	pt_2d _direction;
};


struct PathFinderVertexDataHPA {
	//GridMovingObjectHPA * _gmo;
	std::string _type;
	std::map<std::string, uint> _clearance;
};


struct PathFinderEdgeDataHPA {
	std::string _type;
};


struct PathFinderInputHPA {
	PathFinderInputHPA();
	PathFinderInputHPA(GridMovingObjectHPA * gmo, uint goal);
	~PathFinderInputHPA();

	GridMovingObjectHPA * _gmo;
	uint _goal;
	bool _valid;
};


struct PathFinderHPA : public GraphGrid {
	PathFinderHPA();
	PathFinderHPA(pt_2d origin, pt_2d size, uint n_ligs, uint n_cols, time_point t);
	~PathFinderHPA();
	void add_gmo_type(std::string name, std::map<std::string, number> vertex_cost, std::map<std::string, number> edge_cost);
	void add_gmo_type(GridMovingObjectTypeHPA * gmo_type);
	void compute_clearance();
	GridMovingObjectTypeHPA * get_gmo_type(std::string name);
	PathFinderVertexDataHPA * get_vertex_data(const GraphVertex & vertex);
	PathFinderVertexDataHPA * get_vertex_data(uint id_vertex);
	uint get_clearance(uint id_vertex, std::string gmo_type_name);
	PathFinderEdgeDataHPA * get_edge_data(uint from , uint to);
	number cost(GridMovingObjectHPA * gmo, uint from, uint to);
	number heuristic(uint i, uint j);
	void path_find(PathFinderInputHPA * input);
	void init_gmo(GridMovingObjectHPA * gmo);
	/*void add_gmo_grid(GridMovingObjectHPA * gmo);
	void remove_gmo_grid(GridMovingObjectHPA * gmo);
	void update_gmo_grid(GridMovingObjectHPA * gmo);*/
	void goto_gmo(GridMovingObjectHPA * gmo, uint id_vertex, bool cancel_if_expecting_path);
	void goto_gmo(GridMovingObjectHPA * gmo, pt_2d target, bool cancel_if_expecting_path);
	void stop_gmo(GridMovingObjectHPA * gmo);
	void remove_gmo(GridMovingObjectHPA * gmo);
	void clear();

	void set_vertex(std::string type);
	void set_vertex(uint v, std::string type);
	void set_vertex(std::vector<uint> v_list, std::string type);
	void set_vertex(AABB_2D * aabb, std::string type);
	void set_vertex(Polygon2D * polygon, std::string type);
	void set_vertex(pt_2d center, number size, std::string type);

	void set_edge(uint from, uint to, std::string type);
	void set_edge(std::string type);
	void set_edge(AABB_2D * aabb, std::string type);
	void set_edge(pt_2d center, number size, std::string type);

	bool is_vertex_obstacle(GridMovingObjectTypeHPA * gmo_type, const GraphVertex & vertex);
	bool is_vertex_obstacle(GridMovingObjectTypeHPA * gmo_type, uint id_vertex);
	bool is_vertex_obstacle(std::string gmo_type_name, uint id_vertex);
	bool is_gmo_expecting_path(GridMovingObjectHPA * gmo);

	void randomize_edges(std::vector<std::string> types);
	void parse_input_queue(time_point t);
	void anim_gmos(std::vector<GridMovingObjectHPA *> & gmos, time_point t);


	std::vector<GridMovingObjectTypeHPA *> _gmo_types;
	std::deque<PathFinderInputHPA *> _inputs;
	time_point _t_last_path_find;

	static uint _next_gmo_id;

	uint _debug;
};


#endif
