#include <chrono>

#include "path_find_hpa.h"


std::string ids2str(uint from, uint to) {
	return std::to_string(from) + "_" + std::to_string(to);
}


/*uint_pair str2ids(std::string s) {
	std::vector<std::string> v = split(s, "_");
	return uint_pair{std::stoi(v[0]), std::stoi(v[1])};
}*/


// EntranceHPA ----------------------------------------------------------------------------------------------
EntranceHPA::EntranceHPA() {

}


EntranceHPA::EntranceHPA(uint id, uint orientation, GridMovingObjectType * type) :
	_id(id), _orientation(orientation), _type(type) 
{

}


EntranceHPA::~EntranceHPA() {

}


// EntrancePathHPA ------------------------------------------------------------------------------------------
/*EntrancePathHPA::EntrancePathHPA() {

}


EntrancePathHPA::EntrancePathHPA(EntranceHPA * start, EntranceHPA * goal) : _start(start), _goal(goal) {

}


EntrancePathHPA::~EntrancePathHPA() {

}


// NodeEntrancePathHPA -------------------------------------------------------------------------------------
NodeEntrancePathHPA::NodeEntrancePathHPA() {

}


NodeEntrancePathHPA::NodeEntrancePathHPA(uint start, uint goal) : _start(start), _goal(goal) {

}


NodeEntrancePathHPA::~NodeEntrancePathHPA() {

}*/


PathHPA::PathHPA() {

}


PathHPA::PathHPA(GridMovingObjectType * type, uint start, uint goal) : _type(type), _start(start), _goal(goal) {

}


PathHPA::~PathHPA() {

}


// AbstractPathHPA -----------------------------------------------------------------------------------------
AbstractPathHPA::AbstractPathHPA() {

}


AbstractPathHPA::AbstractPathHPA(uint start, uint goal) : _start(start), _goal(goal) {

}


AbstractPathHPA::~AbstractPathHPA() {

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


PathFinderHPA::PathFinderHPA(A_STAR_MODE a_star_mode, pt_2d origin, pt_2d size, uint n_ligs, uint n_cols, uint cluster_size, time_point t) :
	PathFinder(a_star_mode, origin, size, n_ligs, n_cols, t), _cluster_size(cluster_size)
{
	gen_clusters();
	_abstract_graph = new Graph();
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
	std::cerr << "PathFinderHPA::get_cluster_containing_vertex : id_vertex = " << id_vertex << " non trouvé\n";
	return NULL;
}


void PathFinderHPA::gen_clusters() {
	uint id_vertex = 0;
	while (id_vertex < _n_ligs * _n_cols) {
		int_pair col_lig = id2col_lig(id_vertex);
		ClusterHPA * cluster = new ClusterHPA(col_lig.first, col_lig.first + int(_cluster_size) - 1, col_lig.second, col_lig.second + int(_cluster_size) - 1, _resolution.x, _resolution.y);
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
								EntranceHPA * entrance = new EntranceHPA((id_start + id_end) / 2, 3, gmo_type);
								EntranceHPA * entrance2 = new EntranceHPA((id_start2 + id_end2) / 2, 1, gmo_type);
								entrance->_neighbour = entrance2;
								entrance2->_neighbour = entrance;
								cluster->_entrances.push_back(entrance);
								cluster2->_entrances.push_back(entrance2);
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
								EntranceHPA * entrance = new EntranceHPA((id_start + id_end) / 2, 3, gmo_type);
								EntranceHPA * entrance2 = new EntranceHPA((id_start2 + id_end2) / 2, 1, gmo_type);
								entrance->_neighbour = entrance2;
								entrance2->_neighbour = entrance;
								cluster->_entrances.push_back(entrance);
								cluster2->_entrances.push_back(entrance2);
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
				
				PathHPA * path = new PathHPA(entrance1->_type, entrance1->_id, entrance2->_id);
				bool path_found = a_star(_a_star_mode, this, entrance1->_type, entrance1->_id, entrance2->_id, path->_path, path->_path_cost, cluster->_aabb);
				if (path_found) {
					path->_total_cost = std::reduce(path->_path_cost.begin(), path->_path_cost.end());
					cluster->_entrances_paths[ids2str(entrance1->_id, entrance2->_id)] = path;
				}
				else {
					delete path;
				}
			}
		}
	}
}


void PathFinderHPA::gen_abstract_graph() {
	_abstract_graph->clear();
	
	for (auto & cluster : _clusters) {
		for (auto & entrance : cluster->_entrances) {
			_abstract_graph->add_vertex(entrance->_id, id2pt_3d(entrance->_id));
		}

		for (auto & path : cluster->_entrances_paths) {
			_abstract_graph->add_edge(path.second->_start, path.second->_goal);
			AStarEdgeData * edge_data = (AStarEdgeData *)(_abstract_graph->get_edge_data(path.second->_start, path.second->_goal));
			edge_data->_weight[path.second->_type->_name] = path.second->_total_cost;
		}
	}

	for (auto & cluster : _clusters) {
		for (auto & entrance : cluster->_entrances) {
			_abstract_graph->add_edge(entrance->_id, entrance->_neighbour->_id);
		}
	}
}


void PathFinderHPA::compute_abstract_graph() {
	find_clusters_entrances();
	find_cluster_paths();
	gen_abstract_graph();
}


bool PathFinderHPA::path_find(PathFinderInput * input) {
	uint id_vertex = pt2id(input->_gmo->_aabb_gmo->_pos);

	uint id_abstract_start = _n_ligs * _n_cols + 10000;
	_abstract_graph->add_vertex(id_abstract_start, id2pt_3d(id_vertex));
	ClusterHPA * cluster_start = get_cluster_containing_vertex(id_vertex);
	for (auto & path : cluster_start->_extremities_paths) {
		delete path.second;
	}
	cluster_start->_extremities_paths.clear();

	for (auto & entrance : cluster_start->_entrances) {
		if (entrance->_type != input->_gmo->_gmo_type) {
			continue;
		}

		PathHPA * path = new PathHPA(entrance->_type, id_vertex, entrance->_id);
		bool path_found = a_star(_a_star_mode, this, entrance->_type, id_vertex, entrance->_id, path->_path, path->_path_cost, cluster_start->_aabb);
		if (path_found) {
			path->_total_cost = std::reduce(path->_path_cost.begin(), path->_path_cost.end());
			_abstract_graph->add_edge(id_abstract_start, entrance->_id);
			AStarEdgeData * edge_data = (AStarEdgeData *)(_abstract_graph->get_edge_data(id_abstract_start, entrance->_id));
			if (!edge_data->_weight.count(entrance->_type->_name)) {
				edge_data->_weight[entrance->_type->_name] = path->_total_cost;
			}
			//cluster_start->_extremities_paths[ids2str(id_vertex, entrance->_id)] = path;
			cluster_start->_extremities_paths[entrance->_id] = path;
		}
		else {
			delete path;
		}
	}

	uint id_abstract_goal = _n_ligs * _n_cols + 20000;
	_abstract_graph->add_vertex(id_abstract_goal, id2pt_3d(input->_goal));
	ClusterHPA * cluster_goal = get_cluster_containing_vertex(input->_goal);
	for (auto & path : cluster_goal->_extremities_paths) {
		delete path.second;
	}
	cluster_goal->_extremities_paths.clear();

	for (auto & entrance : cluster_goal->_entrances) {
		if (entrance->_type != input->_gmo->_gmo_type) {
			continue;
		}

		PathHPA * path = new PathHPA(entrance->_type, entrance->_id, input->_goal);
		bool path_found = a_star(_a_star_mode, this, entrance->_type, entrance->_id, input->_goal, path->_path, path->_path_cost, cluster_goal->_aabb);
		if (path_found) {
			path->_total_cost = std::reduce(path->_path_cost.begin(), path->_path_cost.end());
			_abstract_graph->add_edge(entrance->_id, id_abstract_goal);
			AStarEdgeData * edge_data = (AStarEdgeData *)(_abstract_graph->get_edge_data(entrance->_id, id_abstract_goal));
			if (!edge_data->_weight.count(entrance->_type->_name)) {
				edge_data->_weight[entrance->_type->_name] = path->_total_cost;
			}
			//cluster_goal->_extremities_paths[ids2str(entrance->_id, input->_goal)] = path;
			cluster_goal->_extremities_paths[entrance->_id] = path;
		}
		else {
			delete path;
		}
	}

	AbstractPathHPA * abstract_path = new AbstractPathHPA(id_abstract_start, id_abstract_goal);
	bool path_found = a_star(A_STAR_ABSTRACT, _abstract_graph, input->_gmo->_gmo_type, id_abstract_start, id_abstract_goal, abstract_path->_path, abstract_path->_path_cost);
	if (!path_found) {
		return false;
	}

	_abstract_graph->remove_vertex(id_abstract_start);
	_abstract_graph->remove_vertex(id_abstract_goal);

	input->_gmo->_path.clear();
	input->_gmo->_path_cost.clear();

	for (uint i=0; i<abstract_path->_path.size(); ++i) {
		if (i % 2 == 1) {
			continue;
		}

		ClusterHPA * cluster = get_cluster_containing_vertex(abstract_path->_path[i]);
		PathHPA * path;
		if (i == 0) {
			path = cluster->_extremities_paths[abstract_path->_path[1]];
		}
		else if (i == abstract_path->_path.size() - 2) {
			path = cluster->_extremities_paths[abstract_path->_path[abstract_path->_path.size() - 2]];
		}
		else {
			path = cluster->_entrances_paths[ids2str(abstract_path->_path[i], abstract_path->_path[i + 1])];
		}

		input->_gmo->_path.insert(input->_gmo->_path.end(), path->_path.begin(), path->_path.end());
		input->_gmo->_path_cost.insert(input->_gmo->_path_cost.end(), path->_path_cost.begin(), path->_path_cost.end());
	}

	return true;
}
