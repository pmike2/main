#ifndef PATH_FIND_HIERARCHICAL
#define PATH_FIND_HIERARCHICAL

#include <string>
#include <vector>
#include <set>
#include <algorithm>
#include <array>
#include <map>

#include <glm/glm.hpp>

#include "utility/typedefs.h"
#include "geometry/bbox_2d.h"
#include "geometry/polygon_2d.h"
#include "pathfind/graph.h"
#include "pathfind/a_star.h"
#include "pathfind/path_find.h"


struct EntranceHPA {
	EntranceHPA();
	EntranceHPA(uint id, uint orientation, GridMovingObjectType * type);
	~EntranceHPA();

	uint _id;
	uint _orientation;
	GridMovingObjectType * _type;
};


struct ClusterPathHPA {
	ClusterPathHPA();
	ClusterPathHPA(EntranceHPA * start, EntranceHPA * goal);
	~ClusterPathHPA();

	EntranceHPA * _start;
	EntranceHPA * _goal;
	std::vector<uint> _path;
	std::vector<number> _path_cost;
	number _total_cost;
};


struct ClusterHPA : IntAABB_2D {
	ClusterHPA();
	ClusterHPA(int col_min, int col_max, int lig_min, int lig_max, number resx, number resy);
	~ClusterHPA();


	std::array<ClusterHPA *, 4> _neighbours;
	std::vector<EntranceHPA *> _entrances;
	std::vector<ClusterPathHPA *> _paths;
	AABB_2D * _aabb;
};


struct PathFinderHPA : public PathFinder {
	PathFinderHPA();
	PathFinderHPA(bool annoted, pt_2d origin, pt_2d size, uint n_ligs, uint n_cols, uint cluster_size, time_point t);
	~PathFinderHPA();
	ClusterHPA * get_cluster_containing_vertex(uint id_vertex);
	void gen_clusters();
	void find_clusters_entrances();
	void find_cluster_paths();
	void gen_abstract_graph();
	void path_find(PathFinderInput * input) override;


	uint _cluster_size;
	std::vector<ClusterHPA *> _clusters;
	Graph * _abstract_graph;
};


#endif
