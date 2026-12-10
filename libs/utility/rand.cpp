#include <random>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "rand.h"


bool rand_bool() {
	if (rand() % 2) {
		return true;
	}
	return false;
}


// renvoie un int aléatoire entre x0 et x1 compris
int rand_int(int x0, int x1) {
	if (x1> x0)
		return x0+ rand()% (x1- x0+ 1);
	else
		return x1+ rand()% (x0- x1+ 1);
}


// renvoie un number aléatoire entre x0 et x1
double rand_double(double x0, double x1) {
	if (x1> x0)
		return x0+ (x1- x0)* (double)(rand()% 10000)/ 10000;
	else
		return x1+ (x0- x1)* (double)(rand()% 10000)/ 10000;
}


// renvoie un float aléatoire entre x0 et x1
float rand_float(float x0, float x1) {
	if (x1> x0)
		return x0+ (x1- x0)* (float)(rand()% 10000)/ 10000;
	else
		return x1+ (x0- x1)* (float)(rand()% 10000)/ 10000;
}


number rand_number(number x0, number x1) {
	if (x1> x0)
		return x0+ (x1- x0)* (number)(rand()% 10000)/ 10000;
	else
		return x1+ (x0- x1)* (number)(rand()% 10000)/ 10000;
}


pt_2d rand_pt_2d(number xmin, number xmax, number ymin, number ymax) {
	return pt_2d(rand_number(xmin, xmax), rand_number(ymin, ymax));
}


pt_2d rand_pt_2d(pt_2d pt_min, pt_2d pt_max) {
	return rand_pt_2d(pt_min.x, pt_max.x, pt_min.y, pt_max.y);
}


pt_2d rand_pt_2d(pt_2d circle_center, number radius_max, number radius_min) {
	number radius = rand_number(radius_min, radius_max);
	number angle = rand_number(0.0, 2.0 * M_PI);
	return circle_center + radius * pt_2d(cos(angle), sin(angle));
}


pt_3d rand_pt_3d(number xmin, number xmax, number ymin, number ymax, number zmin, number zmax) {
	return pt_3d(rand_number(xmin, xmax), rand_number(ymin, ymax), rand_number(zmin, zmax));
}


pt_3d rand_pt_3d(pt_3d pt_min, pt_3d pt_max) {
	return rand_pt_3d(pt_min.x, pt_max.x, pt_min.y, pt_max.y, pt_min.z, pt_max.z);
}


// https://en.wikipedia.org/wiki/Spherical_coordinate_system
pt_3d rand_pt_3d_spherical(number rho_min, number rho_max, number theta_min, number theta_max, number phi_min, number phi_max) {
	number rho = rand_number(rho_min, rho_max);
	if (rho < 0.0) {
		rho = 0.0;
	}

	number theta = rand_number(theta_min, theta_max);
	if (theta < 0.0) {
		theta = 0.0;
	}
	if (theta > M_PI) {
		theta = M_PI;
	}

	number phi = rand_number(phi_min, phi_max);
	if (phi < 0.0) {
		phi = 0.0;
	}
	if (phi > M_PI * 2.0) {
		phi = M_PI * 2.0;
	}

	return pt_3d(rho * sin(theta) * cos(phi), rho * sin(theta) * sin(phi), rho * cos(theta));
}


quat rand_quat() {
	return glm::angleAxis(rand_number(0.0, M_PI * 2.0), rand_pt_3d_spherical(1.0, 1.0, 0.0, M_PI, 0.0, M_PI * 2.0));
}


number rand_gaussian(number mean, number deviation) {
	std::random_device rd;
	std::default_random_engine generator;
	generator.seed(rd());
	std::normal_distribution<number> distribution(mean, deviation);
	return distribution(generator);
}


pt_2d rand_gaussian(pt_2d mean, pt_2d deviation) {
	return pt_2d(rand_gaussian(mean.x, deviation.x), rand_gaussian(mean.y, deviation.y));
}
