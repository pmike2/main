#include "utile.h"


// test égalité stricte
bool number_equals_strict(number x, number y) {
	return x == y;
}


// test égalité avec marge
bool number_equals_epsilon(number x, number y, number threshold) {
	return abs(x - y) < threshold;
}


std::string current_date_time() {
	time_t now = time(0);
	struct tm tstruct;
	char buf[256];
	tstruct= *localtime(&now);
	strftime(buf, sizeof(buf), "%Y_%m_%d_%H_%M_%S", &tstruct);

	return buf;
}


std::string get_cmd_output(std::string cmd) {
	std::array<char, 128> buffer;
	std::string result;
	std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"), pclose);
	if (!pipe) {
		throw std::runtime_error("popen() failed!");
	}
	while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe.get()) != nullptr) {
		result += buffer.data();
	}
	return result;
}

