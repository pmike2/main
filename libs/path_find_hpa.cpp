#include <chrono>

#include "path_find_hpa.h"


uint PathFinderHPA::_next_gmo_id = 1;


std::string gmo_status2str(GMO_STATUS status) {
	if (status == GMO_IDLE) {
		return "GMO_IDLE";
	}
	else if (status == GMO_MOVING) {
		return "GMO_MOVING";
	}
	else if (status == GMO_WAITING) {
		return "GMO_WAITING";
	}
	std::cerr << status << " : GMO status reconnu\n";
	return "UNKNOWN";
}


// GridMovingObjectTypeHPA -----------------------------------------------------------------------------
GridMovingObjectTypeHPA::GridMovingObjectTypeHPA() : _name("") {

}


GridMovingObjectTypeHPA::GridMovingObjectTypeHPA(std::string name, std::map<std::string, number> vertex_cost, std::map<std::string, number> edge_cost) :
	_name(name), _vertex_cost(vertex_cost), _edge_cost(edge_cost)
{

}


GridMovingObjectTypeHPA::~GridMovingObjectTypeHPA() {

}


// GridMovingObjectHPA ------------------------------------------------------------------------------------
GridMovingObjectHPA::GridMovingObjectHPA() {

}


GridMovingObjectHPA::GridMovingObjectHPA(GridMovingObjectTypeHPA * type, pt_2d pos, pt_2d size) :
	_gmo_type(type), _idx_path(0), _gmo_status(GMO_IDLE)
{
	_aabb_gmo = new AABB_2D(pos - 0.5 * size, size);
}


GridMovingObjectHPA::~GridMovingObjectHPA() {
	delete _aabb_gmo;
}


void GridMovingObjectHPA::set_speed(number speed) {
	_speed = speed;
}


// PathFinderInputHPA -------------------------------------------------------------------------------------
PathFinderInputHPA::PathFinderInputHPA() {

}


PathFinderInputHPA::PathFinderInputHPA(GridMovingObjectHPA * gmo, uint goal) : _gmo(gmo), _goal(goal), _valid(true) {

}


PathFinderInputHPA::~PathFinderInputHPA() {

}


// PathFinderHPA -------------------------------------------------------------------------------------------
PathFinderHPA::PathFinderHPA() {

}


PathFinderHPA::PathFinderHPA(pt_2d origin, pt_2d size, uint n_ligs, uint n_cols, time_point t) : GraphGrid(origin, size, n_ligs, n_cols), _t_last_path_find(t) {
	_it_v= _vertices.begin();
	while (_it_v!= _vertices.end()) {
		GraphVertex & vertex = get_vertex(_it_v->first);
		vertex._data = new PathFinderVertexDataHPA();
		PathFinderVertexDataHPA * vertex_data = (PathFinderVertexDataHPA *)(vertex._data);
		//vertex_data->_gmo = NULL;
		vertex_data->_type = "";

		_it_e= _it_v->second._edges.begin();
		while (_it_e!= _it_v->second._edges.end()) {
			GraphEdge & edge = get_edge(_it_v->first, _it_e->first);
			edge._data = new PathFinderEdgeDataHPA();
			PathFinderEdgeDataHPA * edge_data = (PathFinderEdgeDataHPA *)(edge._data);
			edge_data->_type = "";
			_it_e++;
		}
		_it_v++;
	}
}


PathFinderHPA::~PathFinderHPA() {
	_inputs = std::deque<PathFinderInputHPA *>();
	/*for (auto & gmo : _gmos) {
		delete gmo;
	}
	_gmos.clear();*/
	
	/*for (auto & t : _gmo_types) {
		delete t;
	}*/

	_gmo_types.clear();
}


void PathFinderHPA::add_gmo_type(std::string name, std::map<std::string, number> vertex_cost, std::map<std::string, number> edge_cost) {
	_gmo_types.push_back(new GridMovingObjectTypeHPA(name, vertex_cost, edge_cost));
}


void PathFinderHPA::add_gmo_type(GridMovingObjectTypeHPA * gmo_type) {
	_gmo_types.push_back(gmo_type);
}


void PathFinderHPA::compute_clearance() {
	for (auto & gmo_type : _gmo_types) {
		for (int lig=0; lig<_n_ligs; ++lig) {
			for (int col=0; col<_n_cols; ++col) {
				uint id_vertex = col_lig2id(col, lig);
				GraphVertex vertex = get_vertex(id_vertex);
				PathFinderVertexDataHPA * vertex_data = (PathFinderVertexDataHPA *)(vertex._data);
				vertex_data->_clearance[gmo_type->_name] = 0;
				int k = 1;
				while (true) {
					bool obstacle = false;

					if (col + k >= _n_cols || lig + k >= _n_ligs) {
						break;
					}
					
					for (int col_offset=0; col_offset<k; ++col_offset) {
						GraphVertex & vertex_2 = get_vertex(col_lig2id(col + col_offset, lig + k));
						if (is_vertex_obstacle(gmo_type, vertex_2)) {
							obstacle = true;
							break;
						}
					}
					if (obstacle) {
						break;
					}

					for (int lig_offset=0; lig_offset<k; ++lig_offset) {
						GraphVertex & vertex_2 = get_vertex(col_lig2id(col + k, lig + lig_offset));
						if (is_vertex_obstacle(gmo_type, vertex_2)) {
							obstacle = true;
							break;
						}
					}
					if (obstacle) {
						break;
					}

					vertex_data->_clearance[gmo_type->_name]++;
					k++;
				}

				//std::cout << gmo_type->_name << " ; " << vertex_data->_clearance[gmo_type->_name] << "\n";
			}
		}
	}
}


GridMovingObjectTypeHPA * PathFinderHPA::get_gmo_type(std::string name) {
	for (auto & gmot : _gmo_types) {
		if (gmot->_name == name) {
			return gmot;
		}
	}
	std::cerr << "PathFinderHPA::get_gmo_type : " << name << " non reconnu\n";
	return NULL;
}


PathFinderVertexDataHPA * PathFinderHPA::get_vertex_data(const GraphVertex & vertex) {
	return (PathFinderVertexDataHPA *)(vertex._data);
}


PathFinderVertexDataHPA * PathFinderHPA::get_vertex_data(uint id_vertex) {
	return get_vertex_data(get_vertex(id_vertex));
}


uint PathFinderHPA::get_clearance(uint id_vertex, std::string gmo_type_name) {
	return get_vertex_data(id_vertex)->_clearance[gmo_type_name];
}


PathFinderEdgeDataHPA * PathFinderHPA::get_edge_data(uint from , uint to) {
	GraphEdge & edge = get_edge(from, to);
	return (PathFinderEdgeDataHPA *)(edge._data);
}


number PathFinderHPA::cost(GridMovingObjectHPA * gmo, uint from, uint to) {
	_debug++;

	PathFinderEdgeDataHPA * edge_data = get_edge_data(from, to);
	number result = gmo->_gmo_type->_edge_cost[edge_data->_type];

	bool obstacle = false;
	int_quadruplet clmm = col_lig_min_max(to, gmo->_n_grid_size);
	for (int col=clmm.first; col<=clmm.third; ++col) {
		for (int lig=clmm.second; lig<=clmm.fourth; ++lig) {
			//PathFinderVertexDataHPA * vertex_data = get_vertex_data();
			//if ((vertex_data->_gmo != NULL && vertex_data->_gmo != gmo) || (gmo->_gmo_type->_vertex_cost[vertex_data->_type] >= PATH_FIND_OBSTACLE_THRESH)) {
			if (is_vertex_obstacle(gmo->_gmo_type, col_lig2id(col, lig))) {
				obstacle = true;
				break;
			}
		}
		if (obstacle) {
			break;
		}
	}

	if (obstacle) {
		result += PATH_FIND_OBSTACLE_THRESH;
	}

	if (!is_conn4(from, to)) {

		// LENT !!!!!!!!!!!!!
		//result *= 1.414; // sqrt(2)
		//result += 1.0;
	}

	return result;
}


number PathFinderHPA::heuristic(uint i, uint j) {
	//return glm::distance(_vertices[i]._pos, _vertices[j]._pos);
	//return dist(_vertices[i]._pos, _vertices[j]._pos);
	
	// octile distance
	number dx = abs(_vertices[i]._pos.x - _vertices[j]._pos.x);
	number dy = abs(_vertices[i]._pos.y - _vertices[j]._pos.y);
	if (dx > dy) {
		return dx + 0.4142 * dy;
	}
	else {
		return dy + 0.4142 * dx;
	}
}


void PathFinderHPA::path_find(PathFinderInputHPA * input) {
	bool verbose = false;
	std::chrono::steady_clock::time_point begin, end;

	auto frontier_cmp = [](std::pair<uint, number> x, std::pair<uint, number> y) { return x.second > y.second; };
	std::priority_queue< std::pair<uint, number>, std::vector<std::pair<uint, number> >, decltype(frontier_cmp) > frontier(frontier_cmp);
	std::unordered_map<uint, uint> came_from;
	std::unordered_map<uint, number> cost_so_far;

	GridMovingObjectHPA * gmo = input->_gmo;
	uint goal = input->_goal;
	uint start = pt2closest_id(gmo->_aabb_gmo->center());

	if (verbose) {
		std::cout << "path_find : id = " << gmo->_id << " ; start = " << start << " ; goal = " << goal << "\n";
	}

	frontier.emplace(start, 0.0);
	came_from[start] = start;
	cost_so_far[start] = 0.0;

	
	begin = std::chrono::steady_clock::now();
	_debug = 0;

	std::set<uint> close_list;

	while (!frontier.empty()) {
		uint current = frontier.top().first;
		frontier.pop();
		close_list.insert(current);

		if (current == goal) {
			break;
		}

		std::vector<uint> nexts = neighbors(current);

		for (auto & next : nexts) {
			// déjà visité
			if (auto search = close_list.find(next); search != close_list.end()) {
				continue;
			}

			number new_cost = cost_so_far[current] + cost(gmo, current, next);
			if ((!cost_so_far.count(next)) || (new_cost < cost_so_far[next])) {
				cost_so_far[next] = new_cost;
				came_from[next] = current;
				
				if (get_clearance(next, gmo->_gmo_type->_name) >= gmo->_n_grid_size) {
					number priority = new_cost + 1.5 * heuristic(next, goal); // A *
					frontier.emplace(next, priority);
				}
			}
		}
	}
	end = std::chrono::steady_clock::now();
	std::cout << "time = " << std::chrono::duration_cast<std::chrono::milliseconds>(end - begin).count() << " ; n loop cost = " << _debug << "\n";

	std::vector<uint> path_tmp;

	uint current = goal;
	while (current != start) {
		path_tmp.push_back(current);
		current = came_from[current];
	}
	path_tmp.push_back(start);
	std::reverse(path_tmp.begin(), path_tmp.end());

	gmo->_path.clear();
	gmo->_path_cost.clear();
	for (uint i=0; i<path_tmp.size(); ++i) {
		number step_cost = 0.0;
		if (i > 0) {
			step_cost = cost_so_far[path_tmp[i]] - cost_so_far[path_tmp[i - 1]];
		}

		if (step_cost >= PATH_FIND_OBSTACLE_THRESH) {
			break;
		}

		gmo->_path.push_back(path_tmp[i]);
		gmo->_path_cost.push_back(step_cost);
	}

	if (gmo->_path.size() == 1) {
		gmo->_path.clear();
	}

	if (verbose) {
		std::cout << "path_find end : ";
		for (int i=0; i<gmo->_path.size(); ++i) {
			std::cout << "(" << gmo->_path[i] << " , " << gmo->_path_cost[i] << ") ";
		}
		std::cout << "\n";
	}
}


void PathFinderHPA::init_gmo(GridMovingObjectHPA * gmo) {
	gmo->_id = _next_gmo_id++;
	// en pratique on ne fait que des AABB carrés ?
	gmo->_n_grid_size = std::max(uint(gmo->_aabb_gmo->_size.x / _resolution.x), uint(gmo->_aabb_gmo->_size.y / _resolution.y));
	//add_gmo_grid(gmo);
	stop_gmo(gmo);
}


/*void PathFinderHPA::add_gmo_grid(GridMovingObjectHPA * gmo) {
	std::vector<uint> vertices = vertices_in_aabb(gmo->_aabb_gmo);
	for (auto & v : vertices) {
		PathFinderVertexDataHPA * vertex_data = get_vertex_data(v);
		if (vertex_data->_gmo == NULL) {
			vertex_data->_gmo = gmo;
			gmo->_vertices.push_back(v);
		}
	}
}


void PathFinderHPA::remove_gmo_grid(GridMovingObjectHPA * gmo) {
	for (auto & v : gmo->_vertices) {
		PathFinderVertexDataHPA * vertex_data = get_vertex_data(v);
		if (vertex_data->_gmo != gmo) {
			std::cerr << "remove_gmo_grid error\n";
		}
		vertex_data->_gmo = NULL;
	}
	gmo->_vertices.clear();
}


void PathFinderHPA::update_gmo_grid(GridMovingObjectHPA * gmo) {
	remove_gmo_grid(gmo);
	add_gmo_grid(gmo);
}*/


void PathFinderHPA::goto_gmo(GridMovingObjectHPA * gmo, uint id_vertex, bool cancel_if_expecting_path) {
	if (cancel_if_expecting_path && is_gmo_expecting_path(gmo)) {
		return;
	}
	
	for (auto it=_inputs.cbegin(); it!=_inputs.cend(); it++) {
		if ((*it)->_gmo == gmo) {
			(*it)->_valid = false;
		}
	}
	_inputs.push_back(new PathFinderInputHPA(gmo, id_vertex));
}


void PathFinderHPA::goto_gmo(GridMovingObjectHPA * gmo, pt_2d target, bool cancel_if_expecting_path) {
	uint id_vertex = pt2closest_id(target);
	goto_gmo(gmo, id_vertex, cancel_if_expecting_path);
}


void PathFinderHPA::stop_gmo(GridMovingObjectHPA * gmo) {
	gmo->_idx_path = 0;
	gmo->_path.clear();
	gmo->_path_cost.clear();
	gmo->_gmo_status = GMO_IDLE;
}


void PathFinderHPA::remove_gmo(GridMovingObjectHPA * gmo) {
	for (auto it=_inputs.cbegin(); it!=_inputs.cend(); it++) {
		if ((*it)->_gmo == gmo) {
			(*it)->_valid = false;
		}
	}
	//remove_gmo_grid(gmo);
}


void PathFinderHPA::clear() {
	for (auto it=_inputs.cbegin(); it!=_inputs.cend(); it++) {
		delete *it;
	}
	_inputs.clear();
}


void PathFinderHPA::set_vertex(std::string type) {
	_it_v= _vertices.begin();
	while (_it_v!= _vertices.end()) {
		set_vertex(_it_v->first, type);
		_it_v++;
	}
}


void PathFinderHPA::set_vertex(uint v, std::string type) {
	PathFinderVertexDataHPA * vertex_data = get_vertex_data(v);
	vertex_data->_type = type;
}


void PathFinderHPA::set_vertex(std::vector<uint> v_list, std::string type) {
	for (auto & v : v_list) {
		set_vertex(v, type);
	}
}


void PathFinderHPA::set_vertex(AABB_2D * aabb, std::string type) {
	set_vertex(vertices_in_aabb(aabb), type);
}


void PathFinderHPA::set_vertex(Polygon2D * polygon, std::string type) {
	set_vertex(vertices_in_polygon(polygon), type);
}


void PathFinderHPA::set_vertex(pt_2d center, number size, std::string type) {
	AABB_2D * aabb = new AABB_2D(center - 0.5 * pt_2d(size), pt_2d(size));
	set_vertex(aabb, type);
	delete aabb;
}


void PathFinderHPA::set_edge(uint from, uint to, std::string type) {
	PathFinderEdgeDataHPA * edge_data = get_edge_data(from, to);
	edge_data->_type = type;
}


void PathFinderHPA::set_edge(std::string type) {
	_it_v= _vertices.begin();
	while (_it_v!= _vertices.end()) {
		_it_e= _it_v->second._edges.begin();
		while (_it_e!= _it_v->second._edges.end()) {
			set_edge(_it_v->first, _it_e->first, type);
			_it_e++;
		}
		_it_v++;
	}
}


void PathFinderHPA::set_edge(AABB_2D * aabb, std::string type) {
	std::vector<uint_pair> edges = edges_intersecting_aabb(aabb);
	for (auto & e : edges) {
		set_edge(e.first, e.second, type);
	}
}


void PathFinderHPA::set_edge(pt_2d center, number size, std::string type) {
	AABB_2D * aabb = new AABB_2D(center - 0.5 * pt_2d(size), pt_2d(size));
	set_edge(aabb, type);
	delete aabb;
}


bool PathFinderHPA::is_vertex_obstacle(GridMovingObjectTypeHPA * gmo_type, const GraphVertex & vertex) {
	PathFinderVertexDataHPA * vertex_data = get_vertex_data(vertex);
	if (gmo_type->_vertex_cost[vertex_data->_type] >= PATH_FIND_OBSTACLE_THRESH) {
		return true;
	}
	return false;
}


bool PathFinderHPA::is_vertex_obstacle(GridMovingObjectTypeHPA * gmo_type, uint id_vertex) {
	PathFinderVertexDataHPA * vertex_data = get_vertex_data(id_vertex);
	if (gmo_type->_vertex_cost[vertex_data->_type] >= PATH_FIND_OBSTACLE_THRESH) {
		return true;
	}
	return false;
}


bool PathFinderHPA::is_vertex_obstacle(std::string gmo_type_name, uint id_vertex) {
	return is_vertex_obstacle(get_gmo_type(gmo_type_name), id_vertex);
}


bool PathFinderHPA::is_gmo_expecting_path(GridMovingObjectHPA * gmo) {
	for(auto it=_inputs.cbegin(); it!=_inputs.cend(); it++) {
		if ((*it)->_gmo == gmo) {
			return true;
		}
	}
	return false;
}


void PathFinderHPA::randomize_edges(std::vector<std::string> types) {
	_it_v= _vertices.begin();
	while (_it_v!= _vertices.end()) {
		_it_e= _it_v->second._edges.begin();
		while (_it_e!= _it_v->second._edges.end()) {
			PathFinderEdgeDataHPA * edge_data = get_edge_data(_it_v->first, _it_e->first);
			int n = rand_int(0, types.size() - 1);
			edge_data->_type = types[n];
			_it_e++;
		}
		_it_v++;
	}
}


void PathFinderHPA::parse_input_queue(time_point t) {
	if (_inputs.empty()) {
		return;
	}
	
	auto d_last_path_find = std::chrono::duration_cast<std::chrono::milliseconds>(t - _t_last_path_find).count();
	if (d_last_path_find < PATH_FIND_N_MS) {
		return;
	}
	
	_t_last_path_find = t;

	PathFinderInputHPA * input = NULL;
	while (!_inputs.empty()) {
		input = _inputs.front();
		_inputs.pop_front();
		if (input->_valid) {
			break;
		}
		else {
			delete input;
			input = NULL;
		}
	}

	if (input == NULL) {
		return;
	}

	path_find(input);
	input->_gmo->_idx_path = 0;
	if (input->_gmo->_path.empty()) {
		input->_gmo->_gmo_status = GMO_IDLE;
	}
	else {
		input->_gmo->_gmo_status = GMO_MOVING;
	}
	
	delete input;
}


void PathFinderHPA::anim_gmos(std::vector<GridMovingObjectHPA *> & gmos, time_point t) {
	bool verbose = false;

	parse_input_queue(t);

	for (auto & gmo : gmos) {
		if (gmo->_gmo_status == GMO_IDLE) {
			continue;
		}
		
		else if (gmo->_gmo_status == GMO_MOVING) {
			for (uint i=gmo->_idx_path + 1; i<std::min(uint(gmo->_path.size()), gmo->_idx_path + 1 + N_VERTICES_CHECK); ++i) {
				PathFinderVertexDataHPA * vertex_data = get_vertex_data(gmo->_path[i]);
				
				/*if (vertex_data->_gmo != NULL && vertex_data->_gmo != gmo) {
					if (vertex_data->_gmo->_gmo_status == GMO_IDLE) {
						PathFinderVertexDataHPA * goal_data = get_vertex_data(gmo->_path[gmo->_path.size() - 1]);
						if (goal_data->_gmo == vertex_data->_gmo) {
							stop_gmo(gmo);
							if (verbose) {
								std::cout << gmo->_id << " stop a cause de " << vertex_data->_gmo->_id << "\n";
							}
						}
						else {
							goto_gmo(gmo, gmo->_path[gmo->_path.size() - 1], false);
							if (verbose) {
								std::cout << gmo->_id << " contourne " << vertex_data->_gmo->_id << "\n";
							}
						}
					}
					else {
						gmo->_gmo_status = GMO_WAITING;
						gmo->_t_wait = t;
						if (verbose) {
							std::cout << gmo->_id << " attend a cause de " << vertex_data->_gmo->_id << "\n";
						}
					}
					break;
				}
				
				else if (gmo->_gmo_type->_vertex_cost[vertex_data->_type] >= PATH_FIND_OBSTACLE_THRESH) {
					PathFinderVertexDataHPA * goal_data = get_vertex_data(gmo->_path[gmo->_path.size() - 1]);
					if (gmo->_gmo_type->_vertex_cost[goal_data->_type] >= PATH_FIND_OBSTACLE_THRESH) {
						stop_gmo(gmo);
						if (verbose) {
							std::cout << gmo->_id << " stop a cause d'un obstacle sur la destination\n";
						}
					}
					else {
						goto_gmo(gmo, gmo->_path[gmo->_path.size() - 1], false);
						if (verbose) {
							std::cout << gmo->_id << " recalcule a cause d'un nouvel obstacle\n";
						}
					}
					break;
				}*/
			}
		}

		else if (gmo->_gmo_status == GMO_WAITING) {
			auto d_wait = std::chrono::duration_cast<std::chrono::milliseconds>(t - gmo->_t_wait).count();
			if (d_wait > WAIT_N_MS) {
				gmo->_gmo_status = GMO_MOVING;
				if (verbose) {
					std::cout << gmo->_id << " repart\n";
				}
			}
		}
	}

	for (auto & gmo : gmos) {
		if (gmo->_gmo_status == GMO_MOVING) {
			pt_2d next = id2pt_2d(gmo->_path[gmo->_idx_path + 1]);

			if (glm::distance(gmo->_aabb_gmo->center(), next) <= 0.5 * gmo->_speed) {
				gmo->_idx_path++;
				//gmo->_aabb_gmo->set_center(next);
				if (gmo->_idx_path == gmo->_path.size() - 1) {
					stop_gmo(gmo);
					if (verbose) {
						std::cout << gmo->_id << " a atteint sa destination\n";
					}
					continue;
				}
				else {
					next = id2pt_2d(gmo->_path[gmo->_idx_path + 1]);
				}
			}

			/*if (gmo->_idx_path + 1 == gmo->_path.size() - 1) {
				gmo->_direction = normalized(next - gmo->_aabb_gmo->center());
			}
			else {
				pt_2d after_next = id2pt_2d(gmo->_path[gmo->_idx_path + 2]);
				pt_2d direction_next = next - gmo->_aabb_gmo->center();
				pt_2d direction_after_next = after_next - gmo->_aabb_gmo->center();
				number dist_next = dist(next, gmo->_aabb_gmo->center());
				number dist_after_next = dist(after_next, gmo->_aabb_gmo->center());
				number full_dist_next = distance(gmo->_path[gmo->_idx_path], gmo->_path[gmo->_idx_path + 1]);
				number k = dist_next / full_dist_next;
				gmo->_direction = normalized(k * direction_next + (1.0 - k) * direction_after_next);
			}*/
			
			gmo->_direction = normalized(next - gmo->_aabb_gmo->center());
			gmo->_aabb_gmo->translate(gmo->_speed * gmo->_direction);

			//update_gmo_grid(gmo);
		}
	}
}

