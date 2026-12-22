#include <chrono>

#include "path_find.h"


uint PathFinder::_next_gmo_id = 1;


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


// GridMovingObject ------------------------------------------------------------------------------------
GridMovingObject::GridMovingObject() {

}


GridMovingObject::GridMovingObject(GridMovingObjectType * type, pt_2d pos) :
	_gmo_type(type), _idx_path(0), _gmo_status(GMO_IDLE)
{
	//_aabb_gmo = new AABB_2D(pos - 0.5 * size, size);
	_aabb_gmo = new AABB_2D(pos, pt_2d(type->_size));
}


GridMovingObject::~GridMovingObject() {
	delete _aabb_gmo;
}


void GridMovingObject::set_speed(number speed) {
	_speed = speed;
}


// PathFinderInput -------------------------------------------------------------------------------------
PathFinderInput::PathFinderInput() {

}


PathFinderInput::PathFinderInput(GridMovingObject * gmo, uint goal) : _gmo(gmo), _goal(goal), _valid(true) {

}


PathFinderInput::~PathFinderInput() {

}


// PathFinder -------------------------------------------------------------------------------------------
PathFinder::PathFinder() {

}


PathFinder::PathFinder(A_STAR_MODE a_star_mode, pt_2d origin, pt_2d size, uint n_ligs, uint n_cols, time_point t) : 
	GraphGrid(origin, size, n_ligs, n_cols), _t_last_path_find(t), _a_star_mode(a_star_mode)
{
	_it_v= _vertices.begin();
	while (_it_v!= _vertices.end()) {
		GraphVertex & vertex = get_vertex(_it_v->first);
		vertex._data = new AStarVertexData();
		AStarVertexData * vertex_data = (AStarVertexData *)(vertex._data);
		vertex_data->_type = "";
		vertex_data->_changed = true;

		_it_e= _it_v->second._edges.begin();
		while (_it_e!= _it_v->second._edges.end()) {
			GraphEdge & edge = get_edge(_it_v->first, _it_e->first);
			edge._data = new AStarEdgeData();
			AStarEdgeData * edge_data = (AStarEdgeData *)(edge._data);
			edge_data->_type = "";
			_it_e++;
		}
		_it_v++;
	}
}


PathFinder::~PathFinder() {
	_inputs = std::deque<PathFinderInput *>();

	_gmo_types.clear();
}


void PathFinder::add_gmo_type(std::string name, number size, std::map<std::string, number> vertex_cost, std::map<std::string, number> edge_cost) {
	GridMovingObjectType * gmo_type = new GridMovingObjectType(name, size, vertex_cost, edge_cost);
	add_gmo_type(gmo_type);
}


void PathFinder::add_gmo_type(GridMovingObjectType * gmo_type) {
	// on suppose resx == resy ;
	// TODO : ceil ou floor ??
	gmo_type->_n_grid_size = uint(ceil(number(gmo_type->_size) / _resolution.x));
	_gmo_types.push_back(gmo_type);

	/*for (uint i=0; i<_n_cols * _n_ligs; ++i) {
		AStarVertexData * vertex_data = get_vertex_data(i);
		vertex_data->_clearance[gmo_type->_name] = 0;
	}*/
}


GridMovingObjectType * PathFinder::get_gmo_type(std::string name) {
	for (auto & gmot : _gmo_types) {
		if (gmot->_name == name) {
			return gmot;
		}
	}
	std::cerr << "PathFinder::get_gmo_type : " << name << " non reconnu\n";
	return NULL;
}


AStarVertexData * PathFinder::get_vertex_data(const GraphVertex & vertex) {
	return (AStarVertexData *)(vertex._data);
}


AStarVertexData * PathFinder::get_vertex_data(uint id_vertex) {
	GraphVertex & vertex = get_vertex(id_vertex);
	return (AStarVertexData *)(vertex._data);
}


AStarVertexData * PathFinder::get_vertex_data(int col, int lig) {
	return get_vertex_data(col_lig2id(col, lig));
}


AStarEdgeData * PathFinder::get_edge_data(const GraphEdge & edge) {
	return (AStarEdgeData *)(edge._data);
}


AStarEdgeData * PathFinder::get_edge_data(uint from , uint to) {
	GraphEdge & edge = get_edge(from, to);
	return (AStarEdgeData *)(edge._data);
}


void PathFinder::compute_clearance() {
	bool verbose = false;

	std::chrono::steady_clock::time_point begin, end;
	begin = std::chrono::steady_clock::now();

	for (auto & gmo_type : _gmo_types) {
		for (int lig=0; lig<_n_ligs; ++lig) {
			for (int col=0; col<_n_cols; ++col) {
				AStarVertexData * vertex_data = get_vertex_data(col, lig);
				if (!vertex_data->_changed) {
					continue;
				}

				//std::cout << col << " ; " << lig << "\n";

				if (is_vertex_obstacle(gmo_type, col, lig)) {
					vertex_data->_clearance[gmo_type->_name] = 0;
					continue;
				}
				
				//int clearance = vertex_data->_clearance[gmo_type->_name];
				int clearance = 1;
				while (true) {
					bool obstacle = false;

					if (col + clearance >= _n_cols || lig + clearance >= _n_ligs) {
						break;
					}
					
					for (int col_offset=0; col_offset<clearance; ++col_offset) {
						if (is_vertex_obstacle(gmo_type, col + col_offset, lig + clearance)) {
							obstacle = true;
							break;
						}
					}
					if (obstacle) {
						break;
					}

					for (int lig_offset=0; lig_offset<clearance; ++lig_offset) {
						if (is_vertex_obstacle(gmo_type, col + clearance, lig + lig_offset)) {
							obstacle = true;
							break;
						}
					}
					if (obstacle) {
						break;
					}

					if (is_vertex_obstacle(gmo_type, col + clearance, lig + clearance)) {
						break;
					}

					clearance++;
					if (clearance >= GMO_TYPE_MAX_N_GRID_SIZE) {
						break;
					}
				}

				vertex_data->_clearance[gmo_type->_name] = clearance;

				/*for (int lig_offset=0; lig_offset<clearance; ++lig_offset) {
					for (int col_offset=0; col_offset<clearance; ++col_offset) {
						AStarVertexData * vertex_data_offset = get_vertex_data(col + col_offset, lig + lig_offset);
						if (lig_offset > col_offset) {
							vertex_data_offset->_clearance[gmo_type->_name] = clearance - lig_offset;
						}
						else {
							vertex_data_offset->_clearance[gmo_type->_name] = clearance - col_offset;
						}
					}
				}*/
			}
		}
	}

	end = std::chrono::steady_clock::now();
	if (verbose) {
		std::cout << "time compute clearance = " << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "\n";
	}
}


void PathFinder::set_changed2false() {
	_it_v = _vertices.begin();
	while (_it_v != _vertices.end()) {
		AStarVertexData * vertex_data = get_vertex_data(_it_v->second);
		vertex_data->_changed = false;
		_it_v++;
	}
}


void PathFinder::init_gmo(GridMovingObject * gmo) {
	gmo->_id = _next_gmo_id++;
	stop_gmo(gmo);
}


void PathFinder::goto_gmo(GridMovingObject * gmo, uint id_vertex, bool cancel_if_expecting_path) {
	if (cancel_if_expecting_path && is_gmo_expecting_path(gmo)) {
		return;
	}
	
	for (auto it=_inputs.cbegin(); it!=_inputs.cend(); it++) {
		if ((*it)->_gmo == gmo) {
			(*it)->_valid = false;
		}
	}
	_inputs.push_back(new PathFinderInput(gmo, id_vertex));
}


void PathFinder::goto_gmo(GridMovingObject * gmo, pt_2d target, bool cancel_if_expecting_path) {
	uint id_vertex = pt2closest_id(target);
	goto_gmo(gmo, id_vertex, cancel_if_expecting_path);
}


void PathFinder::goto_gmo(std::vector<GridMovingObject *> gmos, pt_2d target, bool cancel_if_expecting_path) {
	pt_2d bary(0.0);
	for (auto & gmo : gmos) {
		bary += gmo->_aabb_gmo->_pos;
	}
	bary /= gmos.size();

	for (auto & gmo : gmos) {
		goto_gmo(gmo, target + gmo->_aabb_gmo->_pos - bary, cancel_if_expecting_path);
	}
}


void PathFinder::stop_gmo(GridMovingObject * gmo) {
	gmo->_idx_path = 0;
	gmo->_path.clear();
	gmo->_path_cost.clear();
	gmo->_gmo_status = GMO_IDLE;
}


void PathFinder::remove_gmo(GridMovingObject * gmo) {
	for (auto it=_inputs.cbegin(); it!=_inputs.cend(); it++) {
		if ((*it)->_gmo == gmo) {
			(*it)->_valid = false;
		}
	}
}


void PathFinder::clear() {
	for (auto it=_inputs.cbegin(); it!=_inputs.cend(); it++) {
		delete *it;
	}
	_inputs.clear();
}


void PathFinder::set_vertex(std::string type) {
	_it_v = _vertices.begin();
	while (_it_v != _vertices.end()) {
		AStarVertexData * vertex_data = get_vertex_data(_it_v->second);
		vertex_data->_type = type;
		vertex_data->_changed = true;
		_it_v++;
	}
}


void PathFinder::set_vertex(uint v, std::string type) {
	set_vertex(std::vector<uint>{v}, type);
}


void PathFinder::set_vertex(std::vector<uint> v_list, std::string type) {
	for (auto & v : v_list) {
		AStarVertexData * vertex_data = get_vertex_data(v);
		vertex_data->_type = type;
	}

	std::vector<uint> v_list_buffered = vertices_in_buffer(v_list, GMO_TYPE_MAX_N_GRID_SIZE - 1);
	for (auto & v : v_list_buffered) {
		AStarVertexData * vertex_data = get_vertex_data(v);
		vertex_data->_changed = true;
	}
}


void PathFinder::set_vertex(AABB_2D * aabb, std::string type) {
	std::vector<uint> v_list = vertices_in_aabb(aabb);
	set_vertex(v_list, type);
}


void PathFinder::set_vertex(Polygon2D * polygon, std::string type) {
	std::vector<uint> v_list = vertices_in_polygon(polygon);
	set_vertex(v_list, type);
}


void PathFinder::set_vertex(pt_2d center, pt_2d size, std::string type) {
	AABB_2D * aabb = new AABB_2D(center - 0.5 * size, size);
	set_vertex(aabb, type);
	delete aabb;
}


void PathFinder::set_edge(uint from, uint to, std::string type) {
	AStarEdgeData * edge_data = get_edge_data(from, to);
	edge_data->_type = type;
}


void PathFinder::set_edge(std::string type) {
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


void PathFinder::set_edge(AABB_2D * aabb, std::string type) {
	std::vector<uint_pair> edges = edges_intersecting_aabb(aabb);
	for (auto & e : edges) {
		set_edge(e.first, e.second, type);
	}
}


void PathFinder::set_edge(pt_2d center, pt_2d size, std::string type) {
	AABB_2D * aabb = new AABB_2D(center - 0.5 * size, size);
	set_edge(aabb, type);
	delete aabb;
}


bool PathFinder::is_vertex_obstacle(GridMovingObjectType * gmo_type, const GraphVertex & vertex) {
	AStarVertexData * vertex_data = get_vertex_data(vertex);

	if (gmo_type->_vertex_cost[vertex_data->_type] >= PATH_FIND_OBSTACLE_THRESH) {
		return true;
	}

	/*if (_a_star_mode == A_STAR_SIMPLE && gmo_type->_vertex_cost[vertex_data->_type] >= PATH_FIND_OBSTACLE_THRESH) {
		return true;
	}
	if (_a_star_mode == A_STAR_ANNOTED && vertex_data->_clearance[gmo_type->_name] < gmo_type->_n_grid_size) {
		return true;
	}*/

	// ------------------
	// TODO : que faire pour abstract ?
	// ------------------

	return false;
}


bool PathFinder::is_vertex_obstacle(GridMovingObjectType * gmo_type, uint id_vertex) {
	return is_vertex_obstacle(gmo_type, get_vertex(id_vertex));
	/*AStarVertexData * vertex_data = get_vertex_data(id_vertex);
	if (gmo_type->_vertex_cost[vertex_data->_type] >= PATH_FIND_OBSTACLE_THRESH) {
		return true;
	}
	return false;*/
}


bool PathFinder::is_vertex_obstacle(GridMovingObjectType * gmo_type, int col, int lig) {
	return is_vertex_obstacle(gmo_type, col_lig2id(col, lig));
}


bool PathFinder::is_vertex_obstacle(std::string gmo_type_name, uint id_vertex) {
	return is_vertex_obstacle(get_gmo_type(gmo_type_name), id_vertex);
}


bool PathFinder::is_vertex_obstacle(std::string gmo_type_name, int col, int lig) {
	return is_vertex_obstacle(gmo_type_name, col_lig2id(col, lig));
}


bool PathFinder::is_gmo_expecting_path(GridMovingObject * gmo) {
	for(auto it=_inputs.cbegin(); it!=_inputs.cend(); it++) {
		if ((*it)->_gmo == gmo) {
			return true;
		}
	}
	return false;
}


void PathFinder::parse_input_queue(time_point t) {
	if (_inputs.empty()) {
		return;
	}
	
	auto d_last_path_find = std::chrono::duration_cast<std::chrono::milliseconds>(t - _t_last_path_find).count();
	if (d_last_path_find < PATH_FIND_N_MS) {
		return;
	}
	
	_t_last_path_find = t;

	PathFinderInput * input = NULL;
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

	bool path_found = path_find(input);

	input->_gmo->_idx_path = 0;
	if (path_found) {
		input->_gmo->_gmo_status = GMO_MOVING;
	}
	else {
		input->_gmo->_gmo_status = GMO_IDLE;
	}
	
	delete input;
}


bool PathFinder::path_find(PathFinderInput * input) {
	std::cerr << "PathFinder::path_find ne devrait pas etre appelé\n";
	return false;
}


void PathFinder::anim_gmos(std::vector<GridMovingObject *> & gmos, time_point t) {
	bool verbose = false;

	parse_input_queue(t);

	for (auto & gmo : gmos) {
		if (gmo->_gmo_status == GMO_IDLE) {
			continue;
		}
		
		else if (gmo->_gmo_status == GMO_MOVING) {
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
			//pt_2d next = id2pt_2d(gmo->_path[gmo->_idx_path + 1]);
			pt_2d next = id2pt_2d(gmo->_path[gmo->_idx_path + 1]) - 0.5 * _resolution;

			//if (glm::distance(gmo->_aabb_gmo->center(), next) <= 0.5 * gmo->_speed) {
			if (dist(gmo->_aabb_gmo->_pos, next) <= 0.5 * gmo->_speed) {
				gmo->_idx_path++;
				if (gmo->_idx_path == gmo->_path.size() - 1) {
					stop_gmo(gmo);
					if (verbose) {
						std::cout << gmo->_id << " a atteint sa destination\n";
					}
					continue;
				}
				else {
					//next = id2pt_2d(gmo->_path[gmo->_idx_path + 1]);
					next = id2pt_2d(gmo->_path[gmo->_idx_path + 1]) - 0.5 * _resolution;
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
			
			//gmo->_direction = normalized(next - gmo->_aabb_gmo->center());
			gmo->_direction = normalized(next - gmo->_aabb_gmo->_pos);
			gmo->_aabb_gmo->translate(gmo->_speed * gmo->_direction);
		}
	}
}


// PathFinderSimple ----------------------------------------------------------------------------
PathFinderSimple::PathFinderSimple() {

}


PathFinderSimple::PathFinderSimple(A_STAR_MODE a_star_mode, pt_2d origin, pt_2d size, uint n_ligs, uint n_cols, time_point t) : 
	PathFinder(a_star_mode, origin, size, n_ligs, n_cols, t) 
{

}


PathFinderSimple::~PathFinderSimple() {

}


bool PathFinderSimple::path_find(PathFinderInput * input) {
	return a_star(_a_star_mode, this, input->_gmo->_gmo_type, pt2id(input->_gmo->_aabb_gmo->_pos), input->_goal, input->_gmo->_path, input->_gmo->_path_cost);
}

