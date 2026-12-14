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
	EntranceHPA(uint id_start, uint id_end, uint orientation, GridMovingObjectType * type);
	~EntranceHPA();

	uint _id_start;
	uint _id_end;
	uint _orientation;
	GridMovingObjectType * _type;
};


struct ClusterPathHPA {
	uint _start;
	uint _goal;
	std::vector<uint> _path;
	number _weight;
};


struct ClusterHPA {
	ClusterHPA();
	ClusterHPA(int col_min, int col_max, int lig_min, int lig_max);
	~ClusterHPA();

	int _col_min, _col_max, _lig_min, _lig_max;
	std::array<ClusterHPA *, 4> _neighbours;
	std::vector<EntranceHPA *> _entrances;
};


struct PathFinderHPA : public PathFinder {
	PathFinderHPA();
	PathFinderHPA(bool annoted, pt_2d origin, pt_2d size, uint n_ligs, uint n_cols, uint cluster_size, time_point t);
	~PathFinderHPA();
	void gen_clusters();
	ClusterHPA * get_cluster_containing_vertex(uint id_vertex);
	void find_entrances();


	uint _cluster_size;
	std::vector<ClusterHPA *> _clusters;
};


#endif
