#include "string.h"


// trim from start (in place)
void ltrim(std::string &s) {
	s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](unsigned char ch) {
		return !isspace(ch);
	}));
}


// trim from end (in place)
void rtrim(std::string &s) {
	s.erase(std::find_if(s.rbegin(), s.rend(), [](unsigned char ch) {
		return !isspace(ch);
	}).base(), s.end());
}


// trim from both ends (in place)
void trim(std::string &s) {
	rtrim(s);
	ltrim(s);
}


std::string str_to_lower(std::string s) {
	std::string result = s;
	std::transform(result.begin(), result.end(), result.begin(),
		[](unsigned char c){ return std::tolower(c); }
	);
	return result;
}


std::string str_to_upper(std::string s) {
	std::string result = s;
	std::transform(result.begin(), result.end(), result.begin(),
		[](unsigned char c){ return std::toupper(c); }
	);
	return result;
}


std::vector<std::string> split(const std::string & s, const std::string & delimiter) {
	size_t pos_start = 0, pos_end, delim_len = delimiter.length();
	std::string token;
	std::vector<std::string> res;

	while ((pos_end = s.find(delimiter, pos_start)) != std::string::npos) {
		token = s.substr(pos_start, pos_end - pos_start);
		pos_start = pos_end + delim_len;
		// strip whitespace
		token.erase(remove_if(token.begin(), token.end(), isspace), token.end());
		res.push_back(token);
	}

	token = s.substr(pos_start);
	token.erase(remove_if(token.begin(), token.end(), isspace), token.end());
	res.push_back(token);

	return res;
}

