#include <chrono>

#include "path_find_hpa.h"

// EntranceHPA ----------------------------------------------------------------------------------------------
EntranceHPA::EntranceHPA() {

}


EntranceHPA::EntranceHPA(uint id_start, uint id_end, uint orientation, GridMovingObjectType type) :
	_id_start(id_start), _id_end(id_end), _orientation(orientation), _type(type) 
{

}


EntranceHPA::~EntranceHPA() {

}


// ClusterHPA ----------------------------------------------------------------------------------------------
ClusterHPA::ClusterHPA() {

}


ClusterHPA::ClusterHPA(int col_min, int col_max, int lig_min, int lig_max) :
	_col_min(col_min), _col_max(col_max), _lig_min(lig_min), _lig_max(lig_max) 
{
	for (uint i=0; i<4; ++i) {
		_neighbours[i] = NULL;
	}
}


ClusterHPA::~ClusterHPA() {

}


// PathFinderHPA -------------------------------------------------------------------------------------------
PathFinderHPA::PathFinderHPA() {

}


PathFinderHPA::PathFinderHPA(bool annoted, pt_2d origin, pt_2d size, uint n_ligs, uint n_cols, uint cluster_size, time_point t) :
	PathFinder(annoted, origin, size, n_ligs, n_cols, t), _cluster_size(cluster_size)
{

}


PathFinderHPA::~PathFinderHPA() {

}


void PathFinderHPA::gen_clusters() {
	uint id_vertex = 0;
	while (id_vertex < _n_ligs * _n_cols) {
		int_pair col_lig = id2col_lig(id_vertex);
		ClusterHPA * cluster = new ClusterHPA(col_lig.first, col_lig.first + int(_cluster_size) - 1, col_lig.second, col_lig.second + int(_cluster_size) - 1);
		_clusters.push_back(cluster);
		if (id_vertex == _n_cols - _cluster_size) {
			id_vertex += _cluster_size * _n_cols;
		}
		else {
			id_vertex += _cluster_size;
		}
	}

	for (auto & cluster : _clusters) {
		if (cluster->_col_max < _n_cols - 1) {
			cluster->_neighbours[0] = get_cluster_containing_vertex(col_lig2id(cluster->_col_max + 1, cluster->_lig_min));
		}
		if (cluster->_lig_max < _n_ligs - 1) {
			cluster->_neighbours[1] = get_cluster_containing_vertex(col_lig2id(cluster->_col_min, cluster->_lig_max + 1));
		}
		if (cluster->_col_min > _cluster_size) {
			cluster->_neighbours[2] = get_cluster_containing_vertex(col_lig2id(cluster->_col_min - 1, cluster->_lig_min));
		}
		if (cluster->_lig_min > _cluster_size) {
			cluster->_neighbours[3] = get_cluster_containing_vertex(col_lig2id(cluster->_col_min, cluster->_lig_min - 1));
		}
	}
}


ClusterHPA * PathFinderHPA::get_cluster_containing_vertex(uint id_vertex) {
	int_pair col_lig = id2col_lig(id_vertex);
	int col_min_cluster = col_lig.first / int(_cluster_size);
	int lig_min_cluster = col_lig.second / int(_cluster_size);
	for (auto & cluster : _clusters) {
		if (cluster->_col_min == col_min_cluster && cluster->_lig_min == lig_min_cluster) {
			return cluster;
		}
	}
	std::cerr << "PathFinderHPA::get_cluster_containing_vertex\n";
	return NULL;
}


void PathFinderHPA::find_entrances() {
	for (auto & gmo_type : _gmo_types) {
		for (auto & cluster : _clusters) {
			bool obstacle = false;
			int id_start, id_start2 = -1;

			// South
			if (cluster->_neighbours[3] != NULL) {
				ClusterHPA * cluster2 = cluster->_neighbours[0];
				for (int i=0; i<_cluster_size; ++i) {
					if (is_vertex_obstacle(gmo_type, col_lig2id(cluster->_col_min + i, cluster->_lig_min)) || 
						is_vertex_obstacle(gmo_type, col_lig2id(cluster->_col_min + i, cluster->_lig_min - 1))) {
						if (id_start >= 0) {
							cluster->_entrances.push_back(new EntranceHPA(id_start, col_lig2id(cluster->_col_min + i - 1, cluster->_lig_min), 0, gmo_type));
							cluster2->_entrances.push_back(new EntranceHPA(id_start2, col_lig2id(cluster->_col_min + i - 1, cluster->_lig_min - 1), 0, gmo_type));
							id_start = -1;
						}
						obstacle = true;
					}
					else {
						if (obstacle) {
							id_start = col_lig2id(cluster->_col_min + i, cluster->_lig_min);
							id_start2 = col_lig2id(cluster->_col_min + i, cluster->_lig_min - 1);
						}
						obstacle = false;
					}
				}
			}
		}
	}
}
