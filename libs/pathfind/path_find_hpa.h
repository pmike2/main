#ifndef PATH_FIND_HIERARCHICAL
#define PATH_FIND_HIERARCHICAL

#include <string>
#include <vector>
#include <set>
#include <algorithm>
#include <array>
#include <unordered_map>

#include <glm/glm.hpp>

#include "utility/typedefs.h"
#include "geometry/bbox_2d.h"
#include "geometry/polygon_2d.h"
#include "pathfind/graph.h"
#include "pathfind/a_star.h"
#include "pathfind/path_find.h"


std::string ids2str(GridMovingObjectType * type, uint from, uint to);
//uint_pair str2ids(std::string s);


struct EntranceHPA {
	EntranceHPA();
	EntranceHPA(uint id, uint orientation, GridMovingObjectType * type);
	~EntranceHPA();
	friend std::ostream & operator << (std::ostream & os, EntranceHPA & e);


	uint _id;
	uint _orientation;
	GridMovingObjectType * _type;
	EntranceHPA * _neighbour;
};


/*struct EntrancePathHPA {
	EntrancePathHPA();
	EntrancePathHPA(EntranceHPA * start, EntranceHPA * goal);
	~EntrancePathHPA();

	EntranceHPA * _start;
	EntranceHPA * _goal;
	std::vector<uint> _path;
	std::vector<number> _path_cost;
	number _total_cost;
};


struct NodeEntrancePathHPA {
	NodeEntrancePathHPA();
	NodeEntrancePathHPA(uint start, uint goal);
	~NodeEntrancePathHPA();


	uint _start;
	uint _goal;
	std::vector<uint> _path;
	std::vector<number> _path_cost;
	number _total_cost;
};*/


struct PathHPA {
	PathHPA();
	PathHPA(GridMovingObjectType * type, uint start, uint goal);
	~PathHPA();
	friend std::ostream & operator << (std::ostream & os, PathHPA & p);


	GridMovingObjectType * _type;
	uint _start;
	uint _goal;
	std::vector<uint> _path;
	std::vector<number> _path_cost;
	number _total_cost;
};


struct AbstractPathHPA {
	AbstractPathHPA();
	AbstractPathHPA(uint start, uint goal);
	~AbstractPathHPA();

	uint _start;
	uint _goal;
	std::vector<uint> _path;
	std::vector<number> _path_cost;
	number _total_cost;
};


struct ClusterHPA : IntAABB_2D {
	ClusterHPA();
	ClusterHPA(int col_min, int col_max, int lig_min, int lig_max, pt_2d grid_origin, pt_2d grid_resolution);
	~ClusterHPA();
	void clear();
	friend std::ostream & operator << (std::ostream & os, ClusterHPA & c);


	std::array<ClusterHPA *, 4> _neighbours;
	std::vector<EntranceHPA *> _entrances;
	//std::vector<EntrancePathHPA *> _entrances_paths;
	//std::vector<NodeEntrancePathHPA *> _extremities_paths;
	std::unordered_map<std::string, PathHPA *> _entrances_paths;
	std::unordered_map<uint, PathHPA *> _extremities_paths;
	AABB_2D * _aabb;
};


struct PathFinderHPA : public PathFinder {
	PathFinderHPA();
	PathFinderHPA(A_STAR_MODE a_star_mode, pt_2d origin, pt_2d size, uint n_ligs, uint n_cols, uint cluster_size, time_point t);
	~PathFinderHPA();
	ClusterHPA * get_cluster_containing_vertex(int col, int lig);
	ClusterHPA * get_cluster_containing_vertex(uint id_vertex);
	void gen_clusters();
	void find_cluster_entrances(ClusterHPA * cluster);
	void find_clusters_entrances();
	void find_cluster_paths();
	void gen_abstract_graph();
	void compute_abstract_graph();
	bool path_find(PathFinderInput * input) override;
	void clear();
	friend std::ostream & operator << (std::ostream & os, PathFinderHPA & p);


	uint _cluster_size;
	std::vector<ClusterHPA *> _clusters;
	Graph * _abstract_graph;
};


#endif
