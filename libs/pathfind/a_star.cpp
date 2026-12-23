#include "a_star.h"


// GridMovingObjectType ------------------------------------------------------------
GridMovingObjectType::GridMovingObjectType() : _name("") {

}


GridMovingObjectType::GridMovingObjectType(std::string name, number size, std::map<std::string, number> vertex_cost, std::map<std::string, number> edge_cost) :
	_name(name), _size(size), _vertex_cost(vertex_cost), _edge_cost(edge_cost)
{

}


GridMovingObjectType::~GridMovingObjectType() {

}


// Path ----------------------------------------------------------------------------
Path::Path() {

}


Path::Path(GridMovingObjectType * type, uint start, uint goal) : _type(type), _start(start), _goal(goal) {

}


Path::~Path() {

}


std::ostream & operator << (std::ostream & os, Path & p) {
	os << "start = " << p._start << " ; goal = " << p._goal << " ; path size = " << p._path.size() << " ; total_cost = " << p._total_cost;
	return os;
}


// fonctions ---------------------------------------------------------------------
number heuristic(Graph * graph, uint i, uint j) {
	//return glm::distance(_vertices[i]._pos, _vertices[j]._pos);
	//return dist(_vertices[i]._pos, _vertices[j]._pos);
	
	// octile distance
	number dx = abs(graph->_vertices[i]._pos.x - graph->_vertices[j]._pos.x);
	number dy = abs(graph->_vertices[i]._pos.y - graph->_vertices[j]._pos.y);
	if (dx > dy) {
		return dx + 0.4142 * dy;
	}
	else {
		return dy + 0.4142 * dx;
	}
}


number a_star_cost(Graph * graph, GridMovingObjectType * type, uint from, uint to) {
	AStarEdgeData * edge_data = (AStarEdgeData *)(graph->get_edge_data(from, to));
	number result = type->_edge_cost[edge_data->_type];

	AStarVertexData * vertex_data = (AStarVertexData *)(graph->get_vertex_data(to));
	result += type->_vertex_cost[vertex_data->_type];

	return result;
}


number annoted_a_star_cost(Graph * graph, GridMovingObjectType * type, uint from, uint to) {
	AStarEdgeData * edge_data = (AStarEdgeData *)(graph->get_edge_data(from, to));
	number result = type->_edge_cost[edge_data->_type];

	AStarVertexData * vertex_data = (AStarVertexData *)(graph->get_vertex_data(to));

	if (vertex_data->_clearance[type->_name] < type->_n_grid_size) {
		result += PATH_FIND_OBSTACLE_THRESH;
	}

	return result;
}


number abstract_a_star_cost(Graph * graph, GridMovingObjectType * type, uint from, uint to) {
	AStarEdgeData * edge_data = (AStarEdgeData *)(graph->get_edge_data(from, to));
	if (!edge_data->_weight.count(type->_name)) {
		return PATH_FIND_OBSTACLE_THRESH;
	}
	return edge_data->_weight[type->_name];
}


bool a_star(A_STAR_MODE mode, Graph * graph, Path * path, AABB_2D * aabb) {
	bool verbose = false;
	std::chrono::steady_clock::time_point begin, end;

	auto frontier_cmp = [](std::pair<uint, number> x, std::pair<uint, number> y) { return x.second > y.second; };
	std::priority_queue< std::pair<uint, number>, std::vector<std::pair<uint, number> >, decltype(frontier_cmp) > frontier(frontier_cmp);
	std::unordered_map<uint, uint> came_from;
	std::unordered_map<uint, number> cost_so_far;
	std::set<uint> close_list;

	frontier.emplace(path->_start, 0.0);
	came_from[path->_start] = path->_start;
	cost_so_far[path->_start] = 0.0;
	
	begin = std::chrono::steady_clock::now();
	uint n_cost_call = 0;

	while (!frontier.empty()) {
		uint current = frontier.top().first;
		frontier.pop();
		close_list.insert(current);

		if (current == path->_goal) {
			break;
		}

		std::vector<uint> nexts = graph->neighbors(current);

		for (auto & next : nexts) {
			// en dehors de AABB
			if (aabb != NULL && !pt_in_aabb2d(pt_2d(graph->_vertices[next]._pos), aabb)) {
				continue;
			}

			// déjà visité
			if (auto search = close_list.find(next); search != close_list.end()) {
				continue;
			}
			
			// -------------------
			// TODO : ajouter un test graph->is_vertex_obstacle ici plutot que de gérer dans les couts, ce qui permettrait d'économiser ?
			// -------------------

			n_cost_call++;
			number new_cost = cost_so_far[current];
			if (mode == A_STAR_ANNOTED) {
				new_cost += annoted_a_star_cost(graph, path->_type, current, next);
			}
			else if (mode == A_STAR_SIMPLE) {
				new_cost += a_star_cost(graph, path->_type, current, next);
			}
			else if (mode == A_STAR_ABSTRACT) {
				new_cost += abstract_a_star_cost(graph, path->_type, current, next);
			}
			
			if (!cost_so_far.count(next) || new_cost < cost_so_far[next]) {
				cost_so_far[next] = new_cost;
				came_from[next] = current;
				
				//number priority = new_cost; // dijkstra
				//number priority = heuristic(next, goal); // greedy best first search
				//number priority = new_cost + heuristic(next, goal); // A *

				// on multiplie par un facteur afin d'être + greedy, ce qui réduit le nombre de vertex visités
				// avec le risque que parfois on a pas le chemin optimal
				number priority = new_cost + 1.5 * heuristic(graph, next, path->_goal); // A *
				frontier.emplace(next, priority);
			}
		}
	}
	end = std::chrono::steady_clock::now();
	if (verbose) {
		std::cout << "time = " << std::chrono::duration_cast<std::chrono::milliseconds>(end - begin).count() << " ; n cost call = " << n_cost_call << "\n";
	}

	std::vector<uint> path_tmp;

	uint current = path->_goal;
	while (current != path->_start) {
		path_tmp.push_back(current);
		current = came_from[current];
	}
	path_tmp.push_back(path->_start);
	std::reverse(path_tmp.begin(), path_tmp.end());

	path->_path.clear();
	path->_cost.clear();
	for (uint i=0; i<path_tmp.size(); ++i) {
		number step_cost = 0.0;
		if (i > 0) {
			step_cost = cost_so_far[path_tmp[i]] - cost_so_far[path_tmp[i - 1]];
		}

		if (step_cost >= PATH_FIND_OBSTACLE_THRESH) {
			break;
		}

		path->_path.push_back(path_tmp[i]);
		path->_cost.push_back(step_cost);
	}

	path->_total_cost = std::reduce(path->_cost.begin(), path->_cost.end());

	if (path->_path.size() == 1) {
		path->_path.clear();
	}

	if (verbose) {
		std::cout << "path_find end : ";
		for (int i=0; i<path->_path.size(); ++i) {
			std::cout << "(" << path->_path[i] << " , " << path->_cost[i] << ") ";
		}
		std::cout << "\n";
	}

	if (path->_path.empty()) {
		return false;
	}

	// faut-il toujours faire cela ?
	if (path->_path[path->_path.size() - 1] != path->_goal) {
		return false;
	}

	return true;
}
