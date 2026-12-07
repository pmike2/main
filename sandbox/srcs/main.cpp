#define GLM_ENABLE_EXPERIMENTAL

#include <iostream>
#include <string>
#include <chrono>

#include <glm/gtx/transform.hpp>
#include <glm/glm.hpp>

#include "typedefs.h"
#include "bbox.h"
#include "bbox_2d.h"
#include "geom.h"
#include "geom_2d.h"
#include "utile.h"


int main() {
	pt_2d p1(1.0, 2.0);
	pt_2d p2(4.0, 7.0);

	std::chrono::steady_clock::time_point begin, end;

	begin = std::chrono::steady_clock::now();
	number x = glm::distance(p1, p2);
	end = std::chrono::steady_clock::now();
	std::cout << "time = " << std::chrono::duration_cast<std::chrono::nanoseconds>(end - begin).count() << "\n";

	begin = std::chrono::steady_clock::now();
	//number y = sqrt((p1.x - p2.x) * (p1.x - p2.x) + (p1.y - p2.y) * (p1.y - p2.y));
	//number y = norm(p2 - p1);
	number y = dist(p1, p2);
	end = std::chrono::steady_clock::now();
	std::cout << "time = " << std::chrono::duration_cast<std::chrono::nanoseconds>(end - begin).count() << "\n";

	return 0;
}
