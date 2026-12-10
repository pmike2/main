#ifndef RAND_H
#define RAND_H

#include <glm/glm.hpp>

#include "utility/typedefs.h"


bool rand_bool();
int rand_int(int x0, int x1);
double rand_double(double x0, double x1);
float rand_float(float x0, float x1);
number rand_number(number x0, number x1);

pt_2d rand_pt_2d(number xmin, number xmax, number ymin, number ymax);
pt_2d rand_pt_2d(pt_2d pt_min, pt_2d pt_max);
pt_2d rand_pt_2d(pt_2d circle_center, number radius_max, number radius_min = 0.0);

pt_3d rand_pt_3d(number xmin, number xmax, number ymin, number ymax, number zmin, number zmax);
pt_3d rand_pt_3d(pt_3d pt_min, pt_3d pt_max);
pt_3d rand_pt_3d_spherical(number rho_min, number rho_max, number theta_min, number theta_max, number phi_min, number phi_max);

quat rand_quat();

number rand_gaussian(number mean, number deviation);
pt_2d rand_gaussian(pt_2d mean, pt_2d deviation);


#endif
