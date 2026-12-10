#include "perlin.h"


number * perlin_gradient(uint gradient_w, uint gradient_h) {
	number * gradient = new number[gradient_w * gradient_h * 2];
	for (uint i=0; i<gradient_w; ++i) {
		for (uint j=0; j<gradient_h; ++j) {
			number rand_angle= rand_number(0.0, 2.0* M_PI);
			gradient[2 * (i + j * gradient_w)]     = cos(rand_angle);
			gradient[2 * (i + j * gradient_w) + 1] = sin(rand_angle);
		}
	}
	return gradient;
}


// interpolation linéaire ; w doit etre entre 0 et 1
number perlin_lerp(number a0, number a1, number w) {
	//std::cout << a0 << " : " << a1 << " : " << w << "\n";
	return (1.0- w)* a0+ w* a1;
}


// Computes the dot product of the distance and gradient vectors.
number perlin_dot_gradient(int ix, int iy, number x, number y, number* gradient, uint gradient_w, uint gradient_h) {

	// Compute the distance vector
	number dx= x- (number)ix;
	number dy= y- (number)iy;

	// Compute the dot-product
	return (dx* gradient[2* (ix+ iy* gradient_w)]+ dy* gradient[2* (ix+ iy* gradient_w)+ 1]);
}


// Compute Perlin noise at coordinates x, y
number perlin(number x, number y, number* gradient, uint gradient_w, uint gradient_h) {
	
	// Determine grid cell coordinates
	int x0= int(x);
	int x1= x0 + 1;
	int y0= int(y);
	int y1= y0 + 1;

	// Determine interpolation weights
	// Could also use higher order polynomial/s-curve here
	number sx= x- (number)x0;
	number sy= y- (number)y0;

	// Interpolate between grid point gradients
	number n0, n1, ix0, ix1, value;
	n0= perlin_dot_gradient(x0, y0, x, y, gradient, gradient_w, gradient_h);
	n1= perlin_dot_gradient(x1, y0, x, y, gradient, gradient_w, gradient_h);
	ix0= perlin_lerp(n0, n1, sx);
	n0= perlin_dot_gradient(x0, y1, x, y, gradient, gradient_w, gradient_h);
	n1= perlin_dot_gradient(x1, y1, x, y, gradient, gradient_w, gradient_h);
	ix1= perlin_lerp(n0, n1, sx);
	value= perlin_lerp(ix0, ix1, sy);
	
	return value;
}

