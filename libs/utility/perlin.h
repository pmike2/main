#ifndef PERLIN_H
#define PERLIN_H

#include "utility/typedefs.h"


number * perlin_gradient(uint gradient_w, uint gradient_h);
number perlin_lerp(number a0, number a1, number w);
number perlin_dot_gradient(int ix, int iy, number x, number y, number * gradient, uint gradient_w, uint gradient_h);
number perlin(number x, number y, number * gradient, uint gradient_w, uint gradient_h);


#endif
