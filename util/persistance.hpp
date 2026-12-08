#include <iostream>
#include <cstdlib>
#include <fstream>
#include <vector>
#include <utility>

static inline std::vector<std::pair<std::string, int>> read_data() {
	std::vector<std::pair<std::string, int>> out;

	std::ifstream file("data.txt");
	if (!file.is_open()) {
		fprintf(stderr, "Could not open data.txt");
		exit(-1);
	}

	std::string field;
	int value;
	while (file >> field >> value) {
		std::pair<std::string, int> b(field, value);
		out.push_back(b);
	}

	file.close();
	return out;
}

static inline void edit_field(std::string f, int v) {
}
