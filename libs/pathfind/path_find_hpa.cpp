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


std::ostream & operator << (std::ostream & os, EntranceHPA & e) {
	os << "id = " << e._id << " ; orientation = " << e._orientation << " ; type = " << e._type->_name;
	return os;
}


// ClusterHPA ----------------------------------------------------------------------------------------------
ClusterHPA::ClusterHPA() {

}


ClusterHPA::ClusterHPA(int col_min, int col_max, int lig_min, int lig_max, pt_2d grid_origin, pt_2d grid_resolution) :
	IntAABB_2D(col_min, col_max, lig_min, lig_max), _changed(true)
{
	for (uint i=0; i<4; ++i) {
		_neighbours[i] = NULL;
	}

	pt_2d eps = 0.01 * grid_resolution; // nécessaire pour gérer effets de bord sinon bcle infinie dans a_star !
	_aabb = new AABB_2D(
		grid_origin + pt_2d(number(_col_min) * grid_resolution.x, number(_lig_min) * grid_resolution.y) - eps,
		pt_2d(number(_col_max - _col_min) * grid_resolution.x, number(_lig_max - _lig_min) * grid_resolution.y) + 2.0 * eps
	);
}


ClusterHPA::~ClusterHPA() {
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
	delete _aabb;
}


void ClusterHPA::set_entrances_path(GridMovingObjectType * type, uint from, uint to, Path * path) {
	std::string key = type->_name + "_" + std::to_string(from) + "_" + std::to_string(to);
	_entrances_paths[key] = path;
}


Path * ClusterHPA::get_entrances_path(GridMovingObjectType * type, uint from, uint to) {
	std::string key = type->_name + "_" + std::to_string(from) + "_" + std::to_string(to);
	return _entrances_paths[key];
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


std::string ClusterHPA::simple_str() {
	std::stringstream ss;
	ss << "col_min = " << _col_min << " ; col_max = " << _col_max << " ; lig_min = " << _lig_min << " ; lig_max = " << _lig_max;
	return ss.str();
}


std::ostream & operator << (std::ostream & os, ClusterHPA & c) {
	os << c.simple_str() << "\n";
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
	for (auto & cluster : _clusters) {
		delete cluster;
	}
	delete _abstract_graph;
}


ClusterHPA * PathFinderHPA::get_cluster_containing_vertex(int col, int lig) {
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


void PathFinderHPA::detect_changed_clusters() {
	std::unordered_set<ClusterHPA *> changed_clusters;
	
	_it_v = _vertices.begin();
	while (_it_v != _vertices.end()) {
		AStarVertexData * vertex_data = get_vertex_data(_it_v->second);
		if (vertex_data->_changed) {
			ClusterHPA * cluster = get_cluster_containing_vertex(_it_v->first);
			changed_clusters.insert(cluster);
		}
		_it_v++;
	}

	for (auto & cluster : changed_clusters) {
		cluster->_changed = true;
	}
}


void PathFinderHPA::set_changed2false() {
	PathFinder::set_changed2false();
	for (auto & cluster : _clusters) {
		cluster->_changed = false;
	}
}


void PathFinderHPA::gen_clusters() {
	std::vector<int> cols;
	int col = 0;
	while (col < _n_cols) {
		cols.push_back(col);
		col += _cluster_size;
	}
	// possiblement le cluster le + à droite sera un peu plus grand que les autres
	if (_n_cols - cols[cols.size() - 1] < _cluster_size) {
		cols.pop_back();
	}

	std::vector<int> ligs;
	int lig = 0;
	while (lig < _n_ligs) {
		ligs.push_back(lig);
		lig += _cluster_size;
	}
	// possiblement le cluster le + en haut sera un peu plus grand que les autres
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

	// résolution des voisins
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
	bool verbose = false;

	int col_min, col_max, lig_min, lig_max;
	bool entrance_end;

	for (auto & gmo_type : _gmo_types) {
		// South ----------------------------------------------------------------------------------
		if (verbose) {
			std::cout << gmo_type->_name << " : find_cluster_entrances South\n";
		}

		col_min = -1;
		col_max = -1;
		lig_min = -1;
		lig_max = -1;
		entrance_end = false;

		if (cluster->_neighbours[3] != NULL) {
			ClusterHPA * cluster2 = cluster->_neighbours[3];
			// on parcourt le bord du bas du cluster et on regarde le sommet du cluster et le sommet en dessous (du cluster voisin au sud)
			for (int i=0; i<_cluster_size; ++i) {
				if (is_vertex_obstacle(gmo_type, cluster->_col_min + i, cluster->_lig_min) || 
					is_vertex_obstacle(gmo_type, cluster->_col_min + i, cluster->_lig_min - 1)) {
					// si auparavant on était sur du non obstacle alors c'est la fin de l'espace de passage possible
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
					// on prend le clearance le plus petit parmi les 2 sommets voisins
					uint clearance = std::min(vertex_data->_clearance[gmo_type->_name], vertex_data2->_clearance[gmo_type->_name]);
					if (col_min < 0) {
						// si clearance suffisamment grand pour le type, c'est le début d'un passage
						if (clearance >= gmo_type->_n_grid_size) {
							col_min = i;
							col_max = i;
						}
					}
					else {
						// si clearance est devenu trop petit c'est la fin du passage
						if (clearance < gmo_type->_n_grid_size) {
							entrance_end = true;
						}
						else {
							col_max = i;
						}
					}
				}

				// on arrive au bout du cluster
				if (col_min >= 0 && i == _cluster_size - 1 && _cluster_size - col_min >= gmo_type->_n_grid_size) {
					entrance_end = true;
				}

				// fin d'un passage
				if (entrance_end) {
					// on place l'entrée au milieu du passage
					int col_middle = (col_min + col_max) / 2;
					uint id = col_lig2id(cluster->_col_min + col_middle, cluster->_lig_min);
					EntranceHPA * entrance = new EntranceHPA(id, 3, gmo_type);
					cluster->_entrances.push_back(entrance);

					col_min = -1;
					col_max = -1;
					entrance_end = false;

					if (verbose) {
						std::cout << cluster->simple_str() << " : ajout entrance " << id << "\n";
					}
				}
			}
		}

		// North ----------------------------------------------------------------------------------
		if (verbose) {
			std::cout << gmo_type->_name << " : find_cluster_entrances North\n";
		}

		col_min = -1;
		col_max = -1;
		lig_min = -1;
		lig_max = -1;
		entrance_end = false;

		if (cluster->_neighbours[1] != NULL) {
			ClusterHPA * cluster2 = cluster->_neighbours[1];
			for (int i=0; i<_cluster_size; ++i) {
				if (is_vertex_obstacle(gmo_type, cluster->_col_min + i, cluster->_lig_max) || 
					is_vertex_obstacle(gmo_type, cluster->_col_min + i, cluster->_lig_max + 1)) {
					if (col_min >= 0) {
						entrance_end = true;
					}
					else {
						col_min = -1;
					}
				}
				else {
					AStarVertexData * vertex_data = get_vertex_data(cluster->_col_min + i, cluster->_lig_max);
					AStarVertexData * vertex_data2 = get_vertex_data(cluster->_col_min + i, cluster->_lig_max + 1);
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
					uint id = col_lig2id(cluster->_col_min + col_middle, cluster->_lig_max);
					EntranceHPA * entrance = new EntranceHPA(id, 1, gmo_type);
					cluster->_entrances.push_back(entrance);

					col_min = -1;
					col_max = -1;
					entrance_end = false;

					if (verbose) {
						std::cout << cluster->simple_str() << " : ajout entrance " << id << "\n";
					}
				}
			}
		}

		// West ----------------------------------------------------------------------------------
		if (verbose) {
			std::cout << gmo_type->_name << " : find_cluster_entrances West\n";
		}

		col_min = -1;
		col_max = -1;
		lig_min = -1;
		lig_max = -1;
		entrance_end = false;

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
				}

				if (entrance_end) {
					int lig_middle = (lig_min + lig_max) / 2;
					uint id = col_lig2id(cluster->_col_min, cluster->_lig_min + lig_middle);
					EntranceHPA * entrance = new EntranceHPA(id, 2, gmo_type);
					cluster->_entrances.push_back(entrance);

					lig_min = -1;
					lig_max = -1;
					entrance_end = false;

					if (verbose) {
						std::cout << cluster->simple_str() << " : ajout entrance " << id << "\n";
					}
				}
			}
		}

		// East ----------------------------------------------------------------------------------
		if (verbose) {
			std::cout << gmo_type->_name << " : find_cluster_entrances East\n";
		}

		col_min = -1;
		col_max = -1;
		lig_min = -1;
		lig_max = -1;
		entrance_end = false;

		if (cluster->_neighbours[0] != NULL) {
			ClusterHPA * cluster2 = cluster->_neighbours[0];
			for (int i=0; i<_cluster_size; ++i) {
				if (is_vertex_obstacle(gmo_type, cluster->_col_max, cluster->_lig_min + i) || 
					is_vertex_obstacle(gmo_type, cluster->_col_max + 1, cluster->_lig_min + i)) {
					if (lig_min >= 0) {
						entrance_end = true;
					}
					else {
						lig_min = -1;
					}
				}
				else {
					AStarVertexData * vertex_data = get_vertex_data(cluster->_col_max, cluster->_lig_min + i);
					AStarVertexData * vertex_data2 = get_vertex_data(cluster->_col_max + 1, cluster->_lig_min + i);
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
				}

				if (entrance_end) {
					int lig_middle = (lig_min + lig_max) / 2;
					uint id = col_lig2id(cluster->_col_max, cluster->_lig_min + lig_middle);
					EntranceHPA * entrance = new EntranceHPA(id, 0, gmo_type);
					cluster->_entrances.push_back(entrance);

					lig_min = -1;
					lig_max = -1;
					entrance_end = false;

					if (verbose) {
						std::cout << cluster->simple_str() << " : ajout entrance " << id << "\n";
					}
				}
			}
		}
	}
}


void PathFinderHPA::find_entrances_neighbours(ClusterHPA * cluster) {
	// on connecte les entrées voisines entre elles
	for (auto & entrance : cluster->_entrances) {
		ClusterHPA * cluster2 = cluster->_neighbours[entrance->_orientation];
		for (auto & entrance2 : cluster2->_entrances) {
			if (is_conn4(entrance->_id, entrance2->_id)) {
				entrance->_neighbour = entrance2;
				entrance2->_neighbour = entrance;
				break;
			}
		}
	}
}


void PathFinderHPA::find_cluster_paths(ClusterHPA * cluster) {
	for (auto & entrance1 : cluster->_entrances) {
		for (auto & entrance2 : cluster->_entrances) {
			// on ne connecte que les entrées de même type
			if (entrance1->_type != entrance2->_type) {
				continue;
			}
			// on ne connecte pas 2 entrées se situant sur le même bord
			if (entrance1->_orientation == entrance2->_orientation) {
				continue;
			}

			Path * path = new Path(entrance1->_type, entrance1->_id, entrance2->_id);
			bool path_found = a_star(_a_star_mode, this, path, cluster->_aabb);
			if (path_found) {
				cluster->set_entrances_path(entrance1->_type, entrance1->_id, entrance2->_id, path);
			}
			else {
				delete path;
			}
		}
	}
}


void PathFinderHPA::abstract_graph_add_vertices(ClusterHPA * cluster) {
	for (auto & entrance : cluster->_entrances) {
		if (!_abstract_graph->is_vertex(entrance->_id)) {
			GraphVertex & vertex = _abstract_graph->add_vertex(entrance->_id, id2pt_3d(entrance->_id));
			vertex._data = new AStarVertexData();
			AStarVertexData * vertex_data = (AStarVertexData *)(vertex._data);
			//vertex_data->_type = "";
			//vertex_data->_changed = true;
		}
	}
}


void PathFinderHPA::abstract_graph_add_intra_edges(ClusterHPA * cluster) {
	for (auto & path : cluster->_entrances_paths) {
		AStarEdgeData * edge_data;
		if (!_abstract_graph->is_edge(path.second->_start, path.second->_goal)) {
			GraphEdge & edge = _abstract_graph->add_edge(path.second->_start, path.second->_goal);
			edge._data = new AStarEdgeData();
			edge_data = (AStarEdgeData *)(edge._data);
		}
		else {
			edge_data = (AStarEdgeData *)(_abstract_graph->get_edge_data(path.second->_start, path.second->_goal));
		}
		// le cout de ce edge dans le graphe abstrait est le cout total du path
		edge_data->_weight[path.second->_type->_name] = path.second->_total_cost;
	}
}


void PathFinderHPA::abstract_graph_add_inter_edges(ClusterHPA * cluster) {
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
		// dans la doc ils disent de mettre 1.0 ici. pourquoi ? je mets 0.0 pour être sûr que ce chemin est considéré comme optimal
		edge_data->_weight[entrance->_type->_name] = 0.0;
	}
}


void PathFinderHPA::compute_abstract_graph() {
	bool verbose = false;

	detect_changed_clusters();
	
	compute_clearance();

	// Attention, chaque opération doit être faite sur l'ensemble des clusters avant de passer à la suivante

	for (auto & cluster : _clusters) {
		if (!cluster->_changed) {
			continue;
		}

		if (verbose) {
			std::cout << cluster->simple_str() << " : suppression des sommets / edges dans le abstract graph et nettoyage du cluster\n";
		}
		_abstract_graph->clear(cluster->_aabb);
		cluster->clear();
	}
	
	for (auto & cluster : _clusters) {
		if (!cluster->_changed) {
			continue;
		}

		if (verbose) {
			std::cout << cluster->simple_str() << " : recherche des entrées\n";
		}
		find_cluster_entrances(cluster);
	}

	for (auto & cluster : _clusters) {
		if (!cluster->_changed) {
			continue;
		}

		if (verbose) {
			std::cout << cluster->simple_str() << " : recherche des entrées voisines\n";
		}
		find_entrances_neighbours(cluster);
	}

	for (auto & cluster : _clusters) {
		if (!cluster->_changed) {
			continue;
		}

		if (verbose) {
			std::cout << cluster->simple_str() << " : recherche des chemins intra\n";
		}
		find_cluster_paths(cluster);
	}

	for (auto & cluster : _clusters) {
		if (!cluster->_changed) {
			continue;
		}

		if (verbose) {
			std::cout << cluster->simple_str() << " : ajout des sommets au abstract graph\n";
		}
		abstract_graph_add_vertices(cluster);
	}

	for (auto & cluster : _clusters) {
		if (!cluster->_changed) {
			continue;
		}

		if (verbose) {
			std::cout << cluster->simple_str() << " : ajout des chemins intra au abstract graph\n";
		}
		abstract_graph_add_intra_edges(cluster);
	}

	for (auto & cluster : _clusters) {
		if (!cluster->_changed) {
			continue;
		}

		if (verbose) {
			std::cout << cluster->simple_str() << " : ajout des chemins inter au abstract graph\n";
		}
		abstract_graph_add_inter_edges(cluster);
	}

	set_changed2false();
}


bool PathFinderHPA::path_find(PathFinderInput * input) {
	bool verbose = false;

	// TODO : gérer le cas où start et goal sont dans le même cluster

	if (verbose) {
		std::cout << "Ajout start dans abstract graph\n";
	}
	uint id_vertex = pt2id(input->_gmo->_aabb_gmo->_pos);
	uint id_abstract_start = _n_ligs * _n_cols + 10000;
	GraphVertex & vertex_start = _abstract_graph->add_vertex(id_abstract_start, id2pt_3d(id_vertex));
	vertex_start._data = new AStarVertexData();
	AStarVertexData * vertex_start_data = (AStarVertexData *)(vertex_start._data);
	//vertex_start_data->_type = "";
	//vertex_start_data->_changed = true;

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

		Path * path = new Path(entrance->_type, id_vertex, entrance->_id);
		bool path_found = a_star(_a_star_mode, this, path, cluster_start->_aabb);
		if (path_found) {
			GraphEdge & edge = _abstract_graph->add_edge(id_abstract_start, entrance->_id);
			edge._data = new AStarEdgeData();
			AStarEdgeData * edge_data = (AStarEdgeData *)(edge._data);
			edge_data->_weight[entrance->_type->_name] = path->_total_cost;
			cluster_start->_extremities_paths[entrance->_id] = path;
		}
		else {
			delete path;
		}
	}

	if (verbose) {
		std::cout << "Ajout goal dans abstract graph\n";
	}
	uint id_abstract_goal = _n_ligs * _n_cols + 20000;
	GraphVertex & vertex_goal = _abstract_graph->add_vertex(id_abstract_goal, id2pt_3d(input->_goal));
	vertex_goal._data = new AStarVertexData();
	AStarVertexData * vertex_goal_data = (AStarVertexData *)(vertex_goal._data);
	//vertex_goal_data->_type = "";
	//vertex_goal_data->_changed = true;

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

		Path * path = new Path(entrance->_type, entrance->_id, input->_goal);
		bool path_found = a_star(_a_star_mode, this, path, cluster_goal->_aabb);
		if (path_found) {
			GraphEdge & edge = _abstract_graph->add_edge(entrance->_id, id_abstract_goal);
			edge._data = new AStarEdgeData();
			AStarEdgeData * edge_data = (AStarEdgeData *)(edge._data);
			edge_data->_weight[entrance->_type->_name] = path->_total_cost;
			cluster_goal->_extremities_paths[entrance->_id] = path;
		}
		else {
			delete path;
		}
	}

	if (verbose) {
		std::cout << "A* dans abstract graph\n";
	}
	Path * abstract_path = new Path(input->_gmo->_gmo_type, id_abstract_start, id_abstract_goal);
	bool path_found = a_star(A_STAR_ABSTRACT, _abstract_graph, abstract_path);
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
	}*/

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
		Path * path;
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
			path = cluster->get_entrances_path(input->_gmo->_gmo_type, abstract_path->_path[i], abstract_path->_path[i + 1]);
		}

		input->_gmo->_path.insert(input->_gmo->_path.end(), path->_path.begin(), path->_path.end());
		input->_gmo->_path_cost.insert(input->_gmo->_path_cost.end(), path->_cost.begin(), path->_cost.end());
	}

	if (verbose) {
		std::cout << "Fin\n";
	}

	return true;
}


std::ostream & operator << (std::ostream & os, PathFinderHPA & p) {
	os << "Clusters = \n";
	for (auto & cluster : p._clusters) {
		os << "--------------------------------------\n";
		os << *cluster << "\n";
	}
	return os;
}
