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

static inline void inc_field(std::string f) {
	std::vector<std::pair<std::string, int>> data = read_data();
	for (int i = 0; i < data.size(); i++) {
		if (data[i].first == f) {
			data[i].second++;
		}
	}

	std::ofstream file("data.txt");
	for (int i = 0; i < data.size(); i++) {
		file << data[i].first << " " << data[i].second << std::endl;
	}

	file.close();
}
