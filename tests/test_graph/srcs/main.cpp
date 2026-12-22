#include <iostream>
#include <string>
#include <vector>
#include <chrono>

#include <glm/glm.hpp>

#include "pathfind/graph.h"
#include "utility/typedefs.h"
#include "utility/glm.h"


void test_graph() {
	Graph * g = new Graph();
	
	g->add_vertex(0, pt_3d(0.0, 0.0, 0.0));
	g->add_vertex(1, pt_3d(1.0, 0.0, 0.0));
	g->add_vertex(2, pt_3d(1.0, 1.0, 0.0));
	g->add_vertex(3, pt_3d(0.0, 1.0, 0.0));
	g->add_vertex(4, pt_3d(0.5, 0.5, 0.0));

	g->add_edge(0, 1);
	g->add_edge(1, 0);
	g->add_edge(0, 2);
	g->add_edge(2, 0);
	g->add_edge(0, 3);
	g->add_edge(3, 0);
	g->add_edge(0, 4);
	g->add_edge(4, 0);
	g->add_edge(1, 2);
	g->add_edge(2, 1);
	g->add_edge(1, 3);
	g->add_edge(3, 1);
	g->add_edge(1, 4);
	g->add_edge(4, 1);
	g->add_edge(2, 3);
	g->add_edge(3, 2);
	g->add_edge(2, 4);
	g->add_edge(4, 2);
	g->add_edge(3, 4);

	AABB_2D * aabb = new AABB_2D(pt_2d(0.1, 0.1), pt_2d(1.0, 1.0));
	g->clear(aabb);

	std::cout << *g << "\n";
}


void test_graph_grid() {
	/*int_pair p1(0, 1);
	int_pair p2(4, 8);
	p1 = p2;
	std::cout << p1.first << " ; " << p1.second << "\n";*/

	pt_2d origin(-500.0, -500.0);
	pt_2d size(1000.0, 1000.0);
	uint n_ligs = 101;
	uint n_cols = 101;
	GraphGrid * grid = new GraphGrid(origin, size, n_ligs, n_cols);

	std::vector<uint> v = grid->vertices_in_cell_containing_pt(pt_2d(-224.822034 , -209.976783));
	for (auto & x : v) {
		std::cout << glm_to_string(grid->id2pt_3d(x)) << "\n";
	}
	
	/*std::vector<pt_2d> pts = {
		pt_2d(0.0, 1.0), pt_2d(1.0, 1.0), pt_2d(2.0, 1.0), pt_2d(2.0, 0.0), pt_2d(3.0, 1.0),
		pt_2d(3.0, 0.0), pt_2d(3.0, 2.0)
	};
	Polygon2D * polygon = grid->pts2polygon(pts);
	std::cout << *polygon << "\n";*/

	/*uint id = 10;
	uint distance = 2;
	std::vector<uint> ids = grid->neighbors_dist(id, distance);
	for (auto & i : ids) {
		std::cout << i << " ; ";
	}
	std::cout << "\n";*/
	
	delete grid;
}


// main ----------------------------------------------------------------
int main(int argc, char *argv[]) {
	srand(time(NULL));
	time_point t1= std::chrono::system_clock::now();

	//test_graph_grid();
	test_graph();
	
	time_point t2= std::chrono::system_clock::now();
	auto d= std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1).count();
	std::cout << d << " ms\n";

	return 0;
}
