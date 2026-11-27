#include <iostream>
#include <string>
#include <chrono>

#include "typedefs.h"
#include "bbox_2d.h"
#include "geom_2d.h"
#include "utile.h"
#include "view_system.h"

#include "quadtree.h"


struct Data {
	std::string _s;
	AABB_2D * _aabb;
};


void test_aabb() {
	AABB_2D * aabb = new AABB_2D(pt_2d(0.0), pt_2d(10.0));
	// il faut ajuster cette valeur pour avoir la meilleure perfo
	uint capacity = 1000;
	QuadTree<std::string> * qtree = new QuadTree<std::string>(capacity, aabb);

	std::vector<Data> data;
	const uint N = 1000000;
	for (uint i=0; i<N; ++i) {
		data.push_back(Data{"bob_" + std::to_string(i), new AABB_2D(rand_pt_2d(pt_2d(0.0), pt_2d(10.0)), pt_2d(0.1))});
	}

	for (auto & d : data) {
		qtree->insert(d._s, d._aabb);
	}

	AABB_2D * aabb_test = new AABB_2D(pt_2d(0.0), pt_2d(3.0));

	// -----------------
	uint compt = 0;
	auto f = [&aabb_test, &compt](AABB_2D * aabb){ compt++; return aabb2d_intersects_aabb2d(aabb_test, aabb); };

	std::vector<std::string> result;
	auto start1 = std::chrono::high_resolution_clock::now();
	// c'est + rapide de passer directement par la AABB plutot que par la lambda function
	qtree->query(aabb_test, result);
	//qtree->query(f, result);
	auto stop1 = std::chrono::high_resolution_clock::now();
	auto duration1 = std::chrono::duration_cast<std::chrono::milliseconds>(stop1 - start1);
	std::cout << "durée quadtree = " << duration1.count() << " ms\n";
	std::cout << "result size = " << result.size() << "\n";
	std::cout << "nombre de tests AABB = " << compt << "\n";
	std::cout << "-----------\n";

	// -----------------
	std::vector<std::string> result2;
	auto start2 = std::chrono::high_resolution_clock::now();
	for (auto & d : data) {
		if (aabb2d_intersects_aabb2d(d._aabb, aabb_test)) {
			result2.push_back(d._s);
		}
	}
	auto stop2 = std::chrono::high_resolution_clock::now();
	auto duration2 = std::chrono::duration_cast<std::chrono::milliseconds>(stop2 - start2);
	std::cout << "durée brute = " << duration2.count() << " ms\n";
	std::cout << "result size = " << result2.size() << "\n";
	std::cout << "nombre de tests AABB = " << data.size() << "\n";
	std::cout << "-----------\n";

	delete qtree;
}


void test_view_system() {
	const int MAIN_WIN_WIDTH = 1280;
	const int MAIN_WIN_HEIGHT = 1024;
	ViewSystem * view_system = new ViewSystem(1280, 1024);
	//view_system->set(pt_3d(10.0, 10.0, 0.0), M_PI * 0.25, M_PI * 0.25, 70.0);
	view_system->set_2d(3.0);

	AABB_2D * aabb = new AABB_2D(pt_2d(0.0), pt_2d(10.0));
	// il faut ajuster cette valeur pour avoir la meilleure perfo
	uint capacity = 1000;
	QuadTree<std::string> * qtree = new QuadTree<std::string>(capacity, aabb);

	std::vector<Data> data;
	const uint N = 1000000;
	for (uint i=0; i<N; ++i) {
		data.push_back(Data{"bob_" + std::to_string(i), new AABB_2D(rand_pt_2d(pt_2d(0.0), pt_2d(10.0)), pt_2d(0.1))});
	}

	for (auto & d : data) {
		qtree->insert(d._s, d._aabb);
	}

	// -----------------
	uint compt = 0;
	auto f = [&view_system, &compt](AABB_2D * aabb){ compt++; return view_system->intersects_aabb_2d(aabb); };

	std::vector<std::string> result;
	auto start1 = std::chrono::high_resolution_clock::now();
	qtree->query(f, result);
	auto stop1 = std::chrono::high_resolution_clock::now();
	auto duration1 = std::chrono::duration_cast<std::chrono::milliseconds>(stop1 - start1);
	std::cout << "durée quadtree = " << duration1.count() << " ms\n";
	std::cout << "result size = " << result.size() << "\n";
	std::cout << "nombre de tests AABB = " << compt << "\n";
	std::cout << "-----------\n";

	// -----------------
	std::vector<std::string> result2;
	auto start2 = std::chrono::high_resolution_clock::now();
	for (auto & d : data) {
		if (view_system->intersects_aabb_2d(d._aabb)) {
			result2.push_back(d._s);
		}
	}
	auto stop2 = std::chrono::high_resolution_clock::now();
	auto duration2 = std::chrono::duration_cast<std::chrono::milliseconds>(stop2 - start2);
	std::cout << "durée brute = " << duration2.count() << " ms\n";
	std::cout << "result size = " << result2.size() << "\n";
	std::cout << "nombre de tests AABB = " << data.size() << "\n";
	std::cout << "-----------\n";

	delete qtree;
	delete view_system;
}


void test_anim() {
	AABB_2D * aabb = new AABB_2D(pt_2d(0.0), pt_2d(10.0));
	// il faut ajuster cette valeur pour avoir la meilleure perfo
	uint capacity = 1000;
	QuadTree<std::string> * qtree = new QuadTree<std::string>(capacity, aabb);

	std::vector<Data> data;
	const uint N = 100000;
	for (uint i=0; i<N; ++i) {
		data.push_back(Data{"bob_" + std::to_string(i), new AABB_2D(rand_pt_2d(pt_2d(1.0), pt_2d(9.0)), pt_2d(0.1))});
	}

	for (auto & d : data) {
		qtree->insert(d._s, d._aabb);
	}

	AABB_2D * aabb_test = new AABB_2D(pt_2d(0.0), pt_2d(3.0));
	const uint N_LOOPS = 100;
	const number MOVEMENT = 0.01;

	// -----------------
	auto start1 = std::chrono::high_resolution_clock::now();
	auto stop1 = std::chrono::high_resolution_clock::now();
	auto duration1 = std::chrono::duration_cast<std::chrono::milliseconds>(stop1 - start1);
	for (uint i=0; i<N_LOOPS; ++i) {
		for (auto & d : data) {
			d._aabb->translate(rand_pt_2d(pt_2d(-1.0 * MOVEMENT), pt_2d(MOVEMENT)));
			if (d._aabb->_pos.x < 0.0 || d._aabb->_pos.y < 0.0 || d._aabb->_pos.x >= 10.0  || d._aabb->_pos.y >= 10.0) {
				d._aabb->set_pos(rand_pt_2d(pt_2d(1.0), pt_2d(9.0)));
			}
		}

		start1 = std::chrono::high_resolution_clock::now();
		// si on fait update à chaque fois on pert en perfo
		if (i % 20 == 0) {
			qtree->update();
		}
		std::vector<std::string> result;
		qtree->query(aabb_test, result);
		stop1 = std::chrono::high_resolution_clock::now();
		duration1 += std::chrono::duration_cast<std::chrono::milliseconds>(stop1 - start1);
	}
	
	std::cout << "durée quadtree = " << duration1.count() << " ms\n";

	// -----------------
	auto start2 = std::chrono::high_resolution_clock::now();
	auto stop2 = std::chrono::high_resolution_clock::now();
	auto duration2 = std::chrono::duration_cast<std::chrono::milliseconds>(stop2 - start2);
	for (uint i=0; i<N_LOOPS; ++i) {
		for (auto & d : data) {
			d._aabb->translate(rand_pt_2d(pt_2d(-1.0 * MOVEMENT), pt_2d(MOVEMENT)));
			if (d._aabb->_pos.x < 0.0 || d._aabb->_pos.y < 0.0 || d._aabb->_pos.x >= 10.0  || d._aabb->_pos.y >= 10.0) {
				d._aabb->set_pos(rand_pt_2d(pt_2d(1.0), pt_2d(9.0)));
			}
		}

		std::vector<std::string> result2;
		start2 = std::chrono::high_resolution_clock::now();
		for (auto & d : data) {
			if (aabb2d_intersects_aabb2d(d._aabb, aabb_test)) {
				result2.push_back(d._s);
			}
		}
		stop2 = std::chrono::high_resolution_clock::now();
		duration2 += std::chrono::duration_cast<std::chrono::milliseconds>(stop2 - start2);
	}
	std::cout << "durée brute = " << duration2.count() << " ms\n";
}


int main() {
	//test_aabb();
	//test_view_system();
	test_anim();

	return 0;
}
