#ifndef STRING_H
#define STRING_H

#include <string>
#include <vector>
#include <algorithm>


void ltrim(std::string &s);
void rtrim(std::string &s);
void trim(std::string &s);
std::string str_to_lower(std::string s);
std::string str_to_upper(std::string s);
std::vector<std::string> split(const std::string & s, const std::string & delimiter);


#endif
