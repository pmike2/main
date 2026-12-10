#include <iostream>
#include <string>
#include <chrono>

#include "typedefs.h"
#include "bbox_2d.h"
#include "geom_2d.h"
#include "utile.h"
#include "view_system.h"

#include "quadtree.h"


template <class T>
struct DataTest : QuadTreeEntry<T> {
	DataTest() { }
	DataTest(AABB_2D * aabb, std::string name) : QuadTreeEntry<T>(aabb), _name(name) {}
	~DataTest() {}

	std::string _name;
};


void test_aabb() {
	AABB_2D * aabb = new AABB_2D(pt_2d(0.0), pt_2d(10.0));
	// il faut ajuster cette valeur pour avoir la meilleure perfo
	uint capacity = 1000;

	AABB_2D * aabb_test = new AABB_2D(pt_2d(0.0), pt_2d(3.0));
	uint compt = 0;

	auto f = [&aabb_test, &compt](AABB_2D * aabb){ compt++; return aabb2d_intersects_aabb2d(aabb_test, aabb); };

	QuadTree * qtree = new QuadTree<std::function<bool (AABB_2D *)>(capacity, aabb);

	std::vector<DataTest *> data;
	const uint N = 10000000;
	for (uint i=0; i<N; ++i) {
		AABB_2D * aabb = new AABB_2D(rand_pt_2d(pt_2d(0.0), pt_2d(10.0)), pt_2d(0.1));
		data.push_back(new DataTest(aabb, "bob_" + std::to_string(i)));
	}

	for (auto & d : data) {
		qtree->insert(d);
	}

	// -----------------

	std::vector<QuadTreeEntry *> result;
	auto start1 = std::chrono::high_resolution_clock::now();
	// c'est + rapide de passer directement par la AABB plutot que par la lambda function
	//qtree->query(aabb_test, result);
	qtree->query(f, result);
	auto stop1 = std::chrono::high_resolution_clock::now();
	auto duration1 = std::chrono::duration_cast<std::chrono::milliseconds>(stop1 - start1);
	std::cout << "durée quadtree = " << duration1.count() << " ms\n";
	std::cout << "result size = " << result.size() << "\n";
	std::cout << "nombre de tests AABB = " << compt << "\n";
	std::cout << "-----------\n";

	// -----------------
	std::vector<QuadTreeEntry *> result2;
	auto start2 = std::chrono::high_resolution_clock::now();
	for (auto & d : data) {
		if (aabb2d_intersects_aabb2d(d->_aabb, aabb_test)) {
			result2.push_back(d);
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

int main() {
	test_aabb();
	//test_view_system();
	//test_anim();

	return 0;
}
