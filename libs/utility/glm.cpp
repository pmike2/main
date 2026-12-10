#include <iostream>
#include <sstream>
#include <fstream>


#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "glm.h"


// remplace glm::to_string en supprimant les 0 dans les décimales ou en se restreignant à un nombre de décimales fixe
std::string glm_to_string(pt_2d v, int n_decimals) {
	std::string str_x, str_y;
	if (n_decimals < 0) {
		str_x= std::to_string(v.x);
		str_x.erase(str_x.find_last_not_of('0')+ 1, std::string::npos);
		str_x.erase(str_x.find_last_not_of('.')+ 1, std::string::npos);

		str_y= std::to_string(v.y);
		str_y.erase(str_y.find_last_not_of('0')+ 1, std::string::npos);
		str_y.erase(str_y.find_last_not_of('.')+ 1, std::string::npos);
	}
	else {
		std::stringstream stream_x, stream_y;
		stream_x << std::fixed << std::setprecision(n_decimals) << v.x;
		stream_y << std::fixed << std::setprecision(n_decimals) << v.y;
		str_x = stream_x.str();
		str_y = stream_y.str();
	}
	return "("+ str_x+ " , "+ str_y+ ")";
}


std::string glm_to_string(pt_3d v, int n_decimals) {
	std::string str_x, str_y, str_z;
	if (n_decimals < 0) {
		str_x= std::to_string(v.x);
		str_x.erase(str_x.find_last_not_of('0')+ 1, std::string::npos);
		str_x.erase(str_x.find_last_not_of('.')+ 1, std::string::npos);

		str_y= std::to_string(v.y);
		str_y.erase(str_y.find_last_not_of('0')+ 1, std::string::npos);
		str_y.erase(str_y.find_last_not_of('.')+ 1, std::string::npos);

		str_z= std::to_string(v.z);
		str_z.erase(str_z.find_last_not_of('0')+ 1, std::string::npos);
		str_z.erase(str_z.find_last_not_of('.')+ 1, std::string::npos);
	}
	else {
		std::stringstream stream_x, stream_y, stream_z;
		stream_x << std::fixed << std::setprecision(n_decimals) << v.x;
		stream_y << std::fixed << std::setprecision(n_decimals) << v.y;
		stream_z << std::fixed << std::setprecision(n_decimals) << v.z;
		str_x = stream_x.str();
		str_y = stream_y.str();
		str_z = stream_z.str();
	}
	return "(" + str_x + " , " + str_y + " , " + str_z + ")";
}


std::string glm_to_string(pt_4d v, int n_decimals) {
	std::string str_x, str_y, str_z, str_w;
	if (n_decimals < 0) {
		str_x= std::to_string(v.x);
		str_x.erase(str_x.find_last_not_of('0')+ 1, std::string::npos);
		str_x.erase(str_x.find_last_not_of('.')+ 1, std::string::npos);

		str_y= std::to_string(v.y);
		str_y.erase(str_y.find_last_not_of('0')+ 1, std::string::npos);
		str_y.erase(str_y.find_last_not_of('.')+ 1, std::string::npos);

		str_z= std::to_string(v.z);
		str_z.erase(str_z.find_last_not_of('0')+ 1, std::string::npos);
		str_z.erase(str_z.find_last_not_of('.')+ 1, std::string::npos);

		str_w= std::to_string(v.w);
		str_w.erase(str_w.find_last_not_of('0')+ 1, std::string::npos);
		str_w.erase(str_w.find_last_not_of('.')+ 1, std::string::npos);
	}
	else {
		std::stringstream stream_x, stream_y, stream_z, stream_w;
		stream_x << std::fixed << std::setprecision(n_decimals) << v.x;
		stream_y << std::fixed << std::setprecision(n_decimals) << v.y;
		stream_z << std::fixed << std::setprecision(n_decimals) << v.z;
		stream_w << std::fixed << std::setprecision(n_decimals) << v.w;
		str_x = stream_x.str();
		str_y = stream_y.str();
		str_z = stream_z.str();
		str_w = stream_w.str();
	}
	return "(" + str_x + " , " + str_y + " , " + str_z +  " , " + str_w + ")";
}


