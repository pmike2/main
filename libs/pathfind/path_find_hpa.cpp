#include <chrono>

#include "path_find_hpa.h"

// EntranceHPA ----------------------------------------------------------------------------------------------
EntranceHPA::EntranceHPA() {

}


EntranceHPA::EntranceHPA(uint id, uint orientation, GridMovingObjectType * type) :
	_id(id), _orientation(orientation), _type(type) 
{

}


EntranceHPA::~EntranceHPA() {

}


// ClusterPathHPA ------------------------------------------------------------------------------------------
ClusterPathHPA::ClusterPathHPA() {

}


ClusterPathHPA::ClusterPathHPA(EntranceHPA * start, EntranceHPA * goal) : _start(start), _goal(goal) {

}


ClusterPathHPA::~ClusterPathHPA() {

}


// ClusterHPA ----------------------------------------------------------------------------------------------
ClusterHPA::ClusterHPA() {

}


ClusterHPA::ClusterHPA(int col_min, int col_max, int lig_min, int lig_max, number resx, number resy) :
	IntAABB_2D(col_min, col_max, lig_min, lig_max)
{
	for (uint i=0; i<4; ++i) {
		_neighbours[i] = NULL;
	}

	number eps = 0.1; // utile ?
	_aabb = new AABB_2D(pt_2d(number(_col_min) * resx, number(_lig_min) * resy) - pt_2d(eps), pt_2d(number(_col_max - _col_min) * resx, number(_lig_max - _lig_min) * resy) + 2.0 * pt_2d(eps));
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


void PathFinderHPA::find_clusters_entrances() {
	for (auto & gmo_type : _gmo_types) {
		for (auto & cluster : _clusters) {
			int id_start = -1;
			int id_start2 = -1;
			int id_end = -1;
			int id_end2 = -1;
			uint max_clearance = 0;

			// South
			if (cluster->_neighbours[3] != NULL) {
				ClusterHPA * cluster2 = cluster->_neighbours[3];
				for (int i=0; i<_cluster_size; ++i) {
					if (is_vertex_obstacle(gmo_type, col_lig2id(cluster->_col_min + i, cluster->_lig_min)) || 
						is_vertex_obstacle(gmo_type, col_lig2id(cluster->_col_min + i, cluster->_lig_min - 1))) {
						id_start = -1;
					}
					else {
						uint id = col_lig2id(cluster->_col_min + i, cluster->_lig_min);
						uint id2 = col_lig2id(cluster->_col_min + i, cluster->_lig_min - 1);
						AStarVertexData * vertex_data = get_vertex_data(id);
						AStarVertexData * vertex_data2 = get_vertex_data(id2);
						uint clearance = std::min(vertex_data->_clearance[gmo_type->_name], vertex_data2->_clearance[gmo_type->_name]);
						if (id_start < 0) {
							id_start = id;
							id_start2 = id2;
							max_clearance = clearance;
						}
						else {
							if (clearance < max_clearance) {
								cluster->_entrances.push_back(new EntranceHPA((id_start + id_end) / 2, 3, gmo_type));
								cluster2->_entrances.push_back(new EntranceHPA((id_start2 + id_end2) / 2, 1, gmo_type));
							}
							else {
								id_end = id;
								id_end2 = id2;
							}
						}
					}
				}
			}

			id_start = -1;
			id_start2 = -1;
			id_end = -1;
			id_end2 = -1;
			max_clearance = 0;

			// East
			if (cluster->_neighbours[2] != NULL) {
				ClusterHPA * cluster2 = cluster->_neighbours[2];
				for (int i=0; i<_cluster_size; ++i) {
					if (is_vertex_obstacle(gmo_type, col_lig2id(cluster->_col_min, cluster->_lig_min + i)) || 
						is_vertex_obstacle(gmo_type, col_lig2id(cluster->_col_min - 1, cluster->_lig_min + i))) {
						id_start = -1;
					}
					else {
						uint id = col_lig2id(cluster->_col_min, cluster->_lig_min + i);
						uint id2 = col_lig2id(cluster->_col_min - 1, cluster->_lig_min + i);
						AStarVertexData * vertex_data = get_vertex_data(id);
						AStarVertexData * vertex_data2 = get_vertex_data(id2);
						uint clearance = std::min(vertex_data->_clearance[gmo_type->_name], vertex_data2->_clearance[gmo_type->_name]);
						if (id_start < 0) {
							id_start = id;
							id_start2 = id2;
							max_clearance = clearance;
						}
						else {
							if (clearance < max_clearance) {
								cluster->_entrances.push_back(new EntranceHPA((id_start + id_end) / 2, 3, gmo_type));
								cluster2->_entrances.push_back(new EntranceHPA((id_start2 + id_end2) / 2, 1, gmo_type));
							}
							else {
								id_end = id;
								id_end2 = id2;
							}
						}
					}
				}
			}
		}
	}
}


void PathFinderHPA::find_cluster_paths() {
	for (auto & cluster : _clusters) {
		for (auto & entrance1 : cluster->_entrances) {
			for (auto & entrance2 : cluster->_entrances) {
				if (entrance1->_type != entrance2->_type) {
					continue;
				}
				if (entrance1->_orientation == entrance2->_orientation) {
					continue;
				}
				
				ClusterPathHPA * path = new ClusterPathHPA(entrance1, entrance2);
				bool path_found = a_star(_annoted, this, entrance1->_type, entrance1->_id, entrance2->_id, path->_path, path->_path_cost, cluster->_aabb);
				if (path_found) {
					path->_total_cost = std::reduce(path->_path_cost.begin(), path->_path_cost.end());
					cluster->_paths.push_back(path);
				}
				else {
					delete path;
				}
			}
		}
	}
}


void PathFinderHPA::gen_abstract_graph() {
	_abstract_graph = new Graph();
	for (auto & cluster : _clusters) {
		for (auto & entrance : cluster->_entrances) {
			_abstract_graph->add_vertex(entrance->_id, id2pt_3d(entrance->_id));
		}

		for (auto & path : cluster->_paths) {
			_abstract_graph->add_edge(path->_start->_id, path->_goal->_id);
		}
	}
}


void PathFinderHPA::path_find(PathFinderInput * input) {
	uint id_vertex = pt2id(input->_gmo->_aabb_gmo->_pos);
	ClusterHPA * cluster = get_cluster_containing_vertex(id_vertex);
	for (auto & entrance : cluster->_entrances) {
		bool path_found = a_star(_annoted, this, entrance->_type, pt2id(input->_gmo->_aabb_gmo->_pos), entrance->_id, path->_path, path->_path_cost, cluster->_aabb);
		if (path_found) {
			
		}
	}
}
