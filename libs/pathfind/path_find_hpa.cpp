#include <chrono>

#include "path_find_hpa.h"


std::string ids2str(GridMovingObjectType * type, uint from, uint to) {
	return type->_name + "_" + std::to_string(from) + "_" + std::to_string(to);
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


std::ostream & operator << (std::ostream & os, EntranceHPA & e) {
	os << "id = " << e._id << " ; orientation = " << e._orientation << " ; type = " << e._type->_name;
	return os;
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


std::ostream & operator << (std::ostream & os, PathHPA & p) {
	os << "start = " << p._start << " ; goal = " << p._goal << " ; path size = " << p._path.size() << " ; total_cost = " << p._total_cost;
	return os;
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


ClusterHPA::ClusterHPA(int col_min, int col_max, int lig_min, int lig_max, pt_2d grid_origin, pt_2d grid_resolution) :
	IntAABB_2D(col_min, col_max, lig_min, lig_max)
{
	for (uint i=0; i<4; ++i) {
		_neighbours[i] = NULL;
	}

	number eps = 0.01; // nécessaire sinon bcle infinie dans a_star !!
	//number eps = 0.0;
	_aabb = new AABB_2D(
		grid_origin + pt_2d(number(_col_min) * grid_resolution.x, number(_lig_min) * grid_resolution.y) - pt_2d(eps),
		pt_2d(number(_col_max - _col_min) * grid_resolution.x, number(_lig_max - _lig_min) * grid_resolution.y) + 2.0 * pt_2d(eps)
	);
}


ClusterHPA::~ClusterHPA() {

}


void ClusterHPA::clear() {
	for (auto & entrance : _entrances) {
		delete entrance;
	}
	_entrances.clear();
	for (auto & path : _entrances_paths) {
		delete path.second;
	}
	_entrances_paths.clear();
	for (auto & path : _extremities_paths) {
		delete path.second;
	}
	_extremities_paths.clear();
}


std::ostream & operator << (std::ostream & os, ClusterHPA & c) {
	os << "col_min = " << c._col_min << " ; col_max = " << c._col_max << " ; lig_min = " << c._lig_min << " ; lig_max = " << c._lig_max << "\n";
	for (uint i=0; i<4; ++i) {
		if (c._neighbours[i] != NULL) {
			os << "neighbour " << i << " = ";
			os << "col_min = " << c._neighbours[i]->_col_min << " ; col_max = " << c._neighbours[i]->_col_max << " ; lig_min = " << c._neighbours[i]->_lig_min << " ; lig_max = " << c._neighbours[i]->_lig_max << "\n";
		}
	}

	os << "Entrances :\n";
	for (auto & entrance : c._entrances) {
		os << "\t" << *entrance << "\n";
	}
	os << "Entrances paths :\n";
	for (auto & entrance_path : c._entrances_paths) {
		os << "\t" << entrance_path.first << " -> " << *entrance_path.second << "\n";
	}
	os << "Extremities paths :\n";
	for (auto & extremities_path : c._extremities_paths) {
		os << "\t" << extremities_path.first << " -> " << *extremities_path.second << "\n";
	}
	return os;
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


ClusterHPA * PathFinderHPA::get_cluster_containing_vertex(int col, int lig) {
	/*int col_min_cluster = _cluster_size * (col / _cluster_size);
	int lig_min_cluster = _cluster_size * (lig / _cluster_size);
	for (auto & cluster : _clusters) {
		if (cluster->_col_min == col_min_cluster && cluster->_lig_min == lig_min_cluster) {
			return cluster;
		}
	}*/
	
	for (auto & cluster : _clusters) {
		if (col >= cluster->_col_min && col <= cluster->_col_max && lig >= cluster->_lig_min && lig <= cluster->_lig_max) {
			return cluster;
		}
	}

	std::cerr << "PathFinderHPA::get_cluster_containing_vertex : col = " << col << " ; lig = " << lig << " non trouvé\n";
	return NULL;
}


ClusterHPA * PathFinderHPA::get_cluster_containing_vertex(uint id_vertex) {
	int_pair col_lig = id2col_lig(id_vertex);
	return get_cluster_containing_vertex(col_lig.first, col_lig.second);
}


void PathFinderHPA::gen_clusters() {
	std::vector<int> cols;
	int col = 0;
	while (col < _n_cols) {
		cols.push_back(col);
		col += _cluster_size;
	}
	if (_n_cols - cols[cols.size() - 1] < _cluster_size) {
		cols.pop_back();
	}

	std::vector<int> ligs;
	int lig = 0;
	while (lig < _n_ligs) {
		ligs.push_back(lig);
		lig += _cluster_size;
	}
	if (_n_ligs - ligs[ligs.size() - 1] < _cluster_size) {
		ligs.pop_back();
	}

	for (uint idx_lig=0; idx_lig<ligs.size(); ++idx_lig) {
		for (uint idx_col=0; idx_col<cols.size(); ++idx_col) {
			
			int col_min = cols[idx_col];
			int col_max;
			if (idx_col == cols.size() - 1) {
				col_max = _n_cols - 1;
			}
			else {
				col_max = cols[idx_col + 1] - 1;
			}

			int lig_min = ligs[idx_lig];
			int lig_max;
			if (idx_lig == ligs.size() - 1) {
				lig_max = _n_ligs - 1;
			}
			else {
				lig_max = ligs[idx_lig + 1] - 1;
			}

			ClusterHPA * cluster = new ClusterHPA(col_min, col_max, lig_min, lig_max, _origin, _resolution);
			_clusters.push_back(cluster);
		}
	}

	for (auto & cluster : _clusters) {
		if (cluster->_col_max < _n_cols - 1) {
			cluster->_neighbours[0] = get_cluster_containing_vertex(cluster->_col_max + 1, cluster->_lig_min);
		}
		if (cluster->_lig_max < _n_ligs - 1) {
			cluster->_neighbours[1] = get_cluster_containing_vertex(cluster->_col_min, cluster->_lig_max + 1);
		}
		if (cluster->_col_min > 0) {
			cluster->_neighbours[2] = get_cluster_containing_vertex(cluster->_col_min - 1, cluster->_lig_min);
		}
		if (cluster->_lig_min > 0) {
			cluster->_neighbours[3] = get_cluster_containing_vertex(cluster->_col_min, cluster->_lig_min - 1);
		}
	}
}


void PathFinderHPA::find_cluster_entrances(ClusterHPA * cluster) {
	for (auto & gmo_type : _gmo_types) {
		int col_min = -1;
		int col_max = -1;
		int lig_min = -1;
		int lig_max = -1;
		bool entrance_end = false;

		// South
		if (cluster->_neighbours[3] != NULL) {
			ClusterHPA * cluster2 = cluster->_neighbours[3];
			for (int i=0; i<_cluster_size; ++i) {
				if (is_vertex_obstacle(gmo_type, cluster->_col_min + i, cluster->_lig_min) || 
					is_vertex_obstacle(gmo_type, cluster->_col_min + i, cluster->_lig_min - 1)) {
					if (col_min >= 0) {
						entrance_end = true;
					}
					else {
						col_min = -1;
					}
				}
				else {
					AStarVertexData * vertex_data = get_vertex_data(cluster->_col_min + i, cluster->_lig_min);
					AStarVertexData * vertex_data2 = get_vertex_data(cluster->_col_min + i, cluster->_lig_min - 1);
					uint clearance = std::min(vertex_data->_clearance[gmo_type->_name], vertex_data2->_clearance[gmo_type->_name]);
					if (col_min < 0) {
						if (clearance >= gmo_type->_n_grid_size) {
							col_min = i;
							col_max = i;
						}
					}
					else {
						if (clearance < gmo_type->_n_grid_size) {
							entrance_end = true;
						}
						else {
							col_max = i;
						}
					}
				}

				if (col_min >= 0 && i == _cluster_size - 1 && _cluster_size - col_min >= gmo_type->_n_grid_size) {
					entrance_end = true;
				}

				if (entrance_end) {
					int col_middle = (col_min + col_max) / 2;
					uint id = col_lig2id(cluster->_col_min + col_middle, cluster->_lig_min);
					uint id2 = col_lig2id(cluster->_col_min + col_middle, cluster->_lig_min - 1);
					EntranceHPA * entrance = new EntranceHPA(id, 3, gmo_type);
					EntranceHPA * entrance2 = new EntranceHPA(id2, 1, gmo_type);
					entrance->_neighbour = entrance2;
					entrance2->_neighbour = entrance;
					cluster->_entrances.push_back(entrance);
					cluster2->_entrances.push_back(entrance2);

					col_min = -1;
					col_max = -1;
					entrance_end = false;
				}
			}
		}

		col_min = -1;
		col_max = -1;
		lig_min = -1;
		lig_max = -1;
		entrance_end = false;

		// West
		if (cluster->_neighbours[2] != NULL) {
			ClusterHPA * cluster2 = cluster->_neighbours[2];
			for (int i=0; i<_cluster_size; ++i) {
				if (is_vertex_obstacle(gmo_type, cluster->_col_min, cluster->_lig_min + i) || 
					is_vertex_obstacle(gmo_type, cluster->_col_min - 1, cluster->_lig_min + i)) {
					if (lig_min >= 0) {
						entrance_end = true;
					}
					else {
						lig_min = -1;
					}
				}
				else {
					AStarVertexData * vertex_data = get_vertex_data(cluster->_col_min, cluster->_lig_min + i);
					AStarVertexData * vertex_data2 = get_vertex_data(cluster->_col_min - 1, cluster->_lig_min + i);
					uint clearance = std::min(vertex_data->_clearance[gmo_type->_name], vertex_data2->_clearance[gmo_type->_name]);
					if (lig_min < 0) {
						if (clearance >= gmo_type->_n_grid_size) {
							lig_min = i;
							lig_max = i;
						}
					}
					else {
						if (clearance < gmo_type->_n_grid_size) {
							entrance_end = true;
						}
						else {
							lig_max = i;
						}
					}
				}

				if (lig_min >= 0 && i == _cluster_size - 1 && _cluster_size - lig_min >= gmo_type->_n_grid_size) {
					entrance_end = true;
					/*if (cluster2->_col_min == 0 && cluster2->_lig_min == 0) {
						std::cout << lig_min << " ; " << gmo_type->_name << " ; " << gmo_type->_n_grid_size << "\n";
					}*/
				}

				if (entrance_end) {
					int lig_middle = (lig_min + lig_max) / 2;
					uint id = col_lig2id(cluster->_col_min, cluster->_lig_min + lig_middle);
					uint id2 = col_lig2id(cluster->_col_min - 1, cluster->_lig_min + lig_middle);
					EntranceHPA * entrance = new EntranceHPA(id, 2, gmo_type);
					EntranceHPA * entrance2 = new EntranceHPA(id2, 0, gmo_type);
					entrance->_neighbour = entrance2;
					entrance2->_neighbour = entrance;
					cluster->_entrances.push_back(entrance);
					cluster2->_entrances.push_back(entrance2);

					lig_min = -1;
					lig_max = -1;
					entrance_end = false;
				}
			}
		}
	}
}


void PathFinderHPA::find_clusters_entrances() {
	for (auto & cluster : _clusters) {
		find_cluster_entrances(cluster);
	}
}


void PathFinderHPA::find_cluster_paths() {
	for (auto & cluster : _clusters) {
		for (auto & entrance1 : cluster->_entrances) {
			for (auto & entrance2 : cluster->_entrances) {
				/*if (entrance1->_id == 213 || entrance2->_id == 463) {
					std::cout << entrance1->_type->_name << " ; " << entrance2->_type->_name << " ; " << entrance1->_orientation << " ; " << entrance2->_orientation << "\n";
				}*/
				if (entrance1->_type != entrance2->_type) {
					continue;
				}
				if (entrance1->_orientation == entrance2->_orientation) {
					continue;
				}


				/*if (entrance1->_id == 2514 && entrance2->_id == 3523) {
					std::cout << "hoho " << entrance1->_type->_name << "\n";
				}*/


				/*std::cout << *cluster;
				std::cout << *entrance1 << "\n";
				std::cout << *entrance2 << "\n";*/
				
				PathHPA * path = new PathHPA(entrance1->_type, entrance1->_id, entrance2->_id);
				bool path_found = a_star(_a_star_mode, this, entrance1->_type, entrance1->_id, entrance2->_id, path->_path, path->_path_cost, cluster->_aabb);
				//bool path_found = a_star(_a_star_mode, this, entrance1->_type, entrance1->_id, entrance2->_id, path->_path, path->_path_cost);
				//std::cout << path_found << " ; " << path->_path.size() << "\n";
				if (path_found) {
					path->_total_cost = std::reduce(path->_path_cost.begin(), path->_path_cost.end());
					cluster->_entrances_paths[ids2str(entrance1->_type, entrance1->_id, entrance2->_id)] = path;
				}
				else {
					delete path;
					//std::cout << "path not found\n";
					//std::cout << *cluster;
					//std::cout << *entrance1 << "\n";
					//std::cout << *entrance2 << "\n";
				}

				//return;
			}
		}
	}
}


void PathFinderHPA::gen_abstract_graph() {
	for (auto & cluster : _clusters) {
		for (auto & entrance : cluster->_entrances) {
			if (!_abstract_graph->is_vertex(entrance->_id)) {
				GraphVertex & vertex = _abstract_graph->add_vertex(entrance->_id, id2pt_3d(entrance->_id));
				vertex._data = new AStarVertexData();
				AStarVertexData * vertex_data = (AStarVertexData *)(vertex._data);
				vertex_data->_type = ""; // ?
				vertex_data->_recompute_clearance = true; // utile ?
			}
		}

		for (auto & path : cluster->_entrances_paths) {
			/*if (path.second->_start == 2514 && path.second->_goal == 3523) {
				std::cout << "haha " << path.second->_type->_name << "\n";
			}*/
			//std::cout << path.second->_start << " ; " << path.second->_goal << "\n";
			AStarEdgeData * edge_data;
			if (!_abstract_graph->is_edge(path.second->_start, path.second->_goal)) {
				GraphEdge & edge = _abstract_graph->add_edge(path.second->_start, path.second->_goal);
				edge._data = new AStarEdgeData();
				edge_data = (AStarEdgeData *)(edge._data);
			}
			else {
				edge_data = (AStarEdgeData *)(_abstract_graph->get_edge_data(path.second->_start, path.second->_goal));
			}
			edge_data->_weight[path.second->_type->_name] = path.second->_total_cost;
			//std::cout << "ok\n";
		}
	}

	for (auto & cluster : _clusters) {
		for (auto & entrance : cluster->_entrances) {
			AStarEdgeData * edge_data;
			if (!_abstract_graph->is_edge(entrance->_id, entrance->_neighbour->_id)) {
				GraphEdge & edge = _abstract_graph->add_edge(entrance->_id, entrance->_neighbour->_id);
				edge._data = new AStarEdgeData();
				edge_data = (AStarEdgeData *)(edge._data);
			}
			else {
				edge_data = (AStarEdgeData *)(_abstract_graph->get_edge_data(entrance->_id, entrance->_neighbour->_id));
			}
			edge_data->_weight[entrance->_type->_name] = 1.0;
		}
	}

	/*Graph * g = _abstract_graph;
	
	g->_it_v= g->_vertices.begin();
	while (g->_it_v!= g->_vertices.end()) {
		g->_it_e= g->_it_v->second._edges.begin();
		while (g->_it_e!= g->_it_v->second._edges.end()) {
			GraphEdge & edge = g->get_edge(g->_it_v->first, g->_it_e->first);
			AStarEdgeData * edge_data = (AStarEdgeData *)(g->get_edge_data(g->_it_v->first, g->_it_e->first));
			if (g->_it_v->first == 2514 && g->_it_e->first == 3523) {
				std::cout << "ok\n";
				for (auto & x : edge_data->_weight) {
					std::cout << x.first << " ; " << x.second << "\n";
				}
			}
			g->_it_e++;
		}
		g->_it_v++;
	}*/

}


void PathFinderHPA::compute_abstract_graph() {
	clear();
	find_clusters_entrances();
	find_cluster_paths();
	gen_abstract_graph();
}


bool PathFinderHPA::path_find(PathFinderInput * input) {
	bool verbose = false;

	if (verbose) {
		std::cout << "Ajout start dans abstract graph\n";
	}
	uint id_vertex = pt2id(input->_gmo->_aabb_gmo->_pos);
	uint id_abstract_start = _n_ligs * _n_cols + 10000;
	GraphVertex & vertex_start = _abstract_graph->add_vertex(id_abstract_start, id2pt_3d(id_vertex));
	vertex_start._data = new AStarVertexData();
	AStarVertexData * vertex_start_data = (AStarVertexData *)(vertex_start._data);
	vertex_start_data->_type = ""; // ?
	vertex_start_data->_recompute_clearance = true; // utile ?

	if (verbose) {
		std::cout << "Nettoyage extremities_paths cluster start\n";
	}
	ClusterHPA * cluster_start = get_cluster_containing_vertex(id_vertex);
	for (auto & path : cluster_start->_extremities_paths) {
		delete path.second;
	}
	cluster_start->_extremities_paths.clear();

	if (verbose) {
		std::cout << "Remplissage extremities_paths cluster start\n";
	}
	for (auto & entrance : cluster_start->_entrances) {
		if (entrance->_type != input->_gmo->_gmo_type) {
			continue;
		}

		PathHPA * path = new PathHPA(entrance->_type, id_vertex, entrance->_id);
		bool path_found = a_star(_a_star_mode, this, entrance->_type, id_vertex, entrance->_id, path->_path, path->_path_cost, cluster_start->_aabb);
		if (path_found) {
			path->_total_cost = std::reduce(path->_path_cost.begin(), path->_path_cost.end());
			GraphEdge & edge = _abstract_graph->add_edge(id_abstract_start, entrance->_id);
			edge._data = new AStarEdgeData();
			AStarEdgeData * edge_data = (AStarEdgeData *)(edge._data);
			edge_data->_weight[entrance->_type->_name] = path->_total_cost;
			cluster_start->_extremities_paths[entrance->_id] = path;
			//GraphEdge & edge2 = _abstract_graph->get_edge(id_abstract_start, entrance->_id);
			//AStarEdgeData * edge_data2 = (AStarEdgeData *)(edge2._data);
		}
		else {
			delete path;
			//std::cout << "XXX\n";
		}
	}

	if (verbose) {
		std::cout << "Ajout goal dans abstract graph\n";
	}
	uint id_abstract_goal = _n_ligs * _n_cols + 20000;
	GraphVertex & vertex_goal = _abstract_graph->add_vertex(id_abstract_goal, id2pt_3d(input->_goal));
	vertex_goal._data = new AStarVertexData();
	AStarVertexData * vertex_goal_data = (AStarVertexData *)(vertex_goal._data);
	vertex_goal_data->_type = ""; // ?
	vertex_goal_data->_recompute_clearance = true; // utile ?

	if (verbose) {
		std::cout << "Nettoyage extremities_paths cluster goal\n";
	}
	ClusterHPA * cluster_goal = get_cluster_containing_vertex(input->_goal);
	for (auto & path : cluster_goal->_extremities_paths) {
		delete path.second;
	}
	cluster_goal->_extremities_paths.clear();

	if (verbose) {
		std::cout << "Remplissage extremities_paths cluster goal\n";
	}
	for (auto & entrance : cluster_goal->_entrances) {
		if (entrance->_type != input->_gmo->_gmo_type) {
			continue;
		}

		PathHPA * path = new PathHPA(entrance->_type, entrance->_id, input->_goal);
		bool path_found = a_star(_a_star_mode, this, entrance->_type, entrance->_id, input->_goal, path->_path, path->_path_cost, cluster_goal->_aabb);
		if (path_found) {
			path->_total_cost = std::reduce(path->_path_cost.begin(), path->_path_cost.end());
			GraphEdge & edge = _abstract_graph->add_edge(entrance->_id, id_abstract_goal);
			edge._data = new AStarEdgeData();
			AStarEdgeData * edge_data = (AStarEdgeData *)(edge._data);
			edge_data->_weight[entrance->_type->_name] = path->_total_cost;
			cluster_goal->_extremities_paths[entrance->_id] = path;
		}
		else {
			delete path;
			//std::cout << "XXX\n";
		}
	}

	if (verbose) {
		std::cout << "A* dans abstract graph\n";
	}
	AbstractPathHPA * abstract_path = new AbstractPathHPA(id_abstract_start, id_abstract_goal);
	bool path_found = a_star(A_STAR_ABSTRACT, _abstract_graph, input->_gmo->_gmo_type, id_abstract_start, id_abstract_goal, abstract_path->_path, abstract_path->_path_cost);
	if (!path_found) {
		return false;
	}

	if (verbose) {
		std::cout << "Nettoyage abstract graph\n";
	}
	_abstract_graph->remove_vertex(id_abstract_start);
	_abstract_graph->remove_vertex(id_abstract_goal);

	/*for (uint i=0; i<abstract_path->_path.size(); ++i) {
		std::cout << i << " ; " << abstract_path->_path[i] << " ; " << abstract_path->_path_cost[i] << "\n";
		if (abstract_path->_path[i] < _n_cols * _n_ligs) {
			std::cout << id2col_lig(abstract_path->_path[i]).first << " ; " << id2col_lig(abstract_path->_path[i]).second << "\n";
		}
		std::cout << "-----------\n";
	}
	return false;*/


	if (verbose) {
		std::cout << "Concaténation des chemins\n";
	}
	input->_gmo->_path.clear();
	input->_gmo->_path_cost.clear();

	for (uint i=0; i<abstract_path->_path.size() - 1; ++i) {
		if (is_conn4(abstract_path->_path[i], abstract_path->_path[i + 1])) {
			continue;
		}

		if (verbose) {
			std::cout << abstract_path->_path[i] << " -> " << abstract_path->_path[i + 1] << " ; i = " << i << " / " << abstract_path->_path.size() << "\n";
		}

		ClusterHPA * cluster;
		PathHPA * path;
		if (i == 0) {
			cluster = cluster_start;
			path = cluster->_extremities_paths[abstract_path->_path[1]];
		}
		else if (i == abstract_path->_path.size() - 2) {
			cluster = cluster_goal;
			path = cluster->_extremities_paths[abstract_path->_path[abstract_path->_path.size() - 2]];
		}
		else {
			cluster = get_cluster_containing_vertex(abstract_path->_path[i]);
			/*std::cout << ids2str(input->_gmo->_gmo_type, abstract_path->_path[i], abstract_path->_path[i + 1]) << "\n";
			for (auto & x : cluster->_entrances_paths) {
				std::cout << x.first << "\n";
			}*/

			/*std::string s = ids2str(input->_gmo->_gmo_type, abstract_path->_path[i], abstract_path->_path[i + 1]);
			if (!cluster->_entrances_paths.count(s)) {
				std::cout << s << "\n";
				for (auto & x : cluster->_entrances_paths) {
					std::cout << x.first << "\n";
				}
				std::cout << "-------------\n";
			}
			else {
				path = cluster->_entrances_paths[ids2str(input->_gmo->_gmo_type, abstract_path->_path[i], abstract_path->_path[i + 1])];
			}*/

			path = cluster->_entrances_paths[ids2str(input->_gmo->_gmo_type, abstract_path->_path[i], abstract_path->_path[i + 1])];
		}

		input->_gmo->_path.insert(input->_gmo->_path.end(), path->_path.begin(), path->_path.end());
		input->_gmo->_path_cost.insert(input->_gmo->_path_cost.end(), path->_path_cost.begin(), path->_path_cost.end());
	}

	if (verbose) {
		std::cout << "Fin\n";
	}

	return true;
}


void PathFinderHPA::clear() {
	_abstract_graph->clear();
	for (auto & cluster : _clusters) {
		cluster->clear();
	}
}


std::ostream & operator << (std::ostream & os, PathFinderHPA & p) {
	os << "Clusters = \n";
	for (auto & cluster : p._clusters) {
		os << "--------------------------------------\n";
		os << *cluster << "\n";
	}
	return os;
}
