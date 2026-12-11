#define GLM_ENABLE_EXPERIMENTAL

#include <iostream>
#include <string>
#include <chrono>
#include <fstream>
#include <sstream>

#include <glm/gtx/transform.hpp>
#include <glm/glm.hpp>

#include "utility/typedefs.h"
#include "utility/rand.h"


const uint n_ligs = 10;
const uint n_cols = 10;

//const uint n_ligs = 1000;
//const uint n_cols = 1000;


uint col_lig2id(uint col, uint lig) {
	return lig * n_cols + col;
}


void f1(bool * in, uint * out) {
	uint debug = 0;

	for (int lig=0; lig<n_ligs; ++lig) {
		for (int col=0; col<n_cols; ++col) {
			if (in[col_lig2id(col, lig)]) {
				out[col_lig2id(col, lig)] = 0;
				continue;
			}
			
			int clearance = 1;
			while (true) {
				debug++;
				bool obstacle = false;

				if (col + clearance >= n_cols || lig + clearance >= n_ligs) {
					break;
				}
				
				for (int col_offset=0; col_offset<clearance; ++col_offset) {
					if (in[col_lig2id(col + col_offset, lig + clearance)]) {
						obstacle = true;
						break;
					}
				}
				if (obstacle) {
					break;
				}

				for (int lig_offset=0; lig_offset<clearance; ++lig_offset) {
					if (in[col_lig2id(col + clearance, lig + lig_offset)]) {
						obstacle = true;
						break;
					}
				}
				if (obstacle) {
					break;
				}

				if (in[col_lig2id(col + clearance, lig + clearance)]) {
					obstacle = true;
					break;
				}

				clearance++;
			}

			out[col_lig2id(col, lig)] = clearance;
		}
	}

	std::cout << debug << "\n";
}


void f2(bool * in, uint * out) {
	uint debug = 0;

	/*for (uint i=0; i<n_ligs * n_cols; ++i) {
		if (in[i]) {
			out[i] = 0;
		}
		else {
			out[i] = 1;
		}
	}*/

	for (uint lig=0; lig<n_ligs; ++lig) {
		for (uint col=0; col<n_cols; ++col) {
			uint id = col_lig2id(col, lig);

			if (in[id]) {
				out[id] = 0;
				continue;
			}

			int clearance = out[id];
			while (true) {
				debug++;
				bool obstacle = false;

				if (col + clearance >= n_cols || lig + clearance >= n_ligs) {
					break;
				}
				
				for (int col_offset=0; col_offset<clearance; ++col_offset) {
					if (in[col_lig2id(col + col_offset, lig + clearance)]) {
						obstacle = true;
						break;
					}
				}
				if (obstacle) {
					break;
				}

				for (int lig_offset=0; lig_offset<clearance; ++lig_offset) {
					if (in[col_lig2id(col + clearance, lig + lig_offset)]) {
						obstacle = true;
						break;
					}
				}
				if (obstacle) {
					break;
				}

				if (in[col_lig2id(col + clearance, lig + clearance)]) {
					obstacle = true;
					break;
				}

				clearance++;
			}

			for (uint lig_offset=0; lig_offset<clearance; ++lig_offset) {
				for (uint col_offset=0; col_offset<clearance; ++col_offset) {
					//out[col_lig2id(col + col_offset, lig + lig_offset)] = clearance - std::max(lig_offset, col_offset);
					if (lig_offset > col_offset) {
						out[col_lig2id(col + col_offset, lig + lig_offset)] = clearance - lig_offset;
					}
					else {
						out[col_lig2id(col + col_offset, lig + lig_offset)] = clearance - col_offset;
					}
				}
			}
		}
	}

	std::cout << debug << "\n";
}


void test1() {
	bool in[n_ligs * n_cols];
	uint out[n_ligs * n_cols];
	std::chrono::steady_clock::time_point begin, end;

	std::ifstream infile("../data/in.txt");
	std::string line;
	uint lig = n_ligs - 1;
	uint col = 0;
	while (std::getline(infile, line)) {
		std::stringstream ss(line);
		while (ss >> in[col_lig2id(col, lig)]) {
			col++;
		}
		lig--;
		col = 0;
	}

	// --------------------------------------------------------------
	begin = std::chrono::steady_clock::now();
	f1(in, out);
	end = std::chrono::steady_clock::now();
	std::cout << "time f1 = " << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "\n";

	std::ofstream outfile1("../data/out1.txt");
	for (int lig=n_ligs - 1; lig>=0; --lig) {
		for (int col=0; col<n_cols; ++col) {
			outfile1 << out[col_lig2id(col, lig)];
			if (col != n_cols - 1) {
				outfile1 << " ";
			}
		}
		outfile1 << "\n";
	}
	outfile1.close();

	// --------------------------------------------------------------
	begin = std::chrono::steady_clock::now();
	f2(in, out);
	end = std::chrono::steady_clock::now();
	std::cout << "time f2 = " << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "\n";

	std::ofstream outfile2("../data/out2.txt");
	for (int lig=n_ligs - 1; lig>=0; --lig) {
		for (int col=0; col<n_cols; ++col) {
			outfile2 << out[col_lig2id(col, lig)];
			if (col != n_cols - 1) {
				outfile2 << " ";
			}
		}
		outfile2 << "\n";
	}
	outfile2.close();
}


void test2() {
	bool in[n_ligs * n_cols];
	uint out[n_ligs * n_cols];
	std::chrono::steady_clock::time_point begin, end;

	for (uint i=0; i<n_ligs * n_cols; ++i) {
		//in[i] = rand_bool();
		if (rand_int(0, 100) == 0) {
			in[i] = true;
		}
		else {
			in[i] = false;
		}
	}

	begin = std::chrono::steady_clock::now();
	f1(in, out);
	end = std::chrono::steady_clock::now();
	std::cout << "time f1 = " << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "\n";

	begin = std::chrono::steady_clock::now();
	f2(in, out);
	end = std::chrono::steady_clock::now();
	std::cout << "time f2 = " << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "\n";
}


int main() {
	test1();
	//test2();
	return 0;
}
