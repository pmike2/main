#ifndef GLM_H
#define GLM_H

#include <glm/glm.hpp>

#include "utility/typedefs.h"


std::string glm_to_string(pt_2d v, int n_decimals=-1);
std::string glm_to_string(pt_3d v, int n_decimals=-1);
std::string glm_to_string(pt_4d v, int n_decimals=-1);


#endif
