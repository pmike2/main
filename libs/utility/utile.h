
#ifndef UTILE_H
#define UTILE_H

#include <string>
#include <vector>

#include "utility/typedefs.h"


// test égalité stricte
bool number_equals_strict(number x, number y);

// test égalité avec marge
bool number_equals_epsilon(number x, number y, number threshold=1e-9);

std::string current_date_time();

std::string get_cmd_output(std::string cmd);


template <typename T> void dfs(std::vector<T> & main_set, int i, std::vector<std::vector<T>> & res, std::vector<T> & subset) {
	if (i == main_set.size()) {
		res.push_back(subset);
		return;
	}

	subset.push_back(main_set[i]);
	dfs(main_set, i + 1, res, subset);
	subset.pop_back();
	dfs(main_set, i + 1, res, subset);
}


template <typename T> std::vector<std::vector<T> > subsets(std::vector<T> & main_set) {
	std::vector<T> subset;
	std::vector<std::vector<T>> res;
	dfs(main_set, 0, res, subset);
	return res;
}


#endif
