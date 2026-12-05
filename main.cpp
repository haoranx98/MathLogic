#include <fstream>
#include <iostream>
#include <string>

#include "tseitin.h"

namespace {

bool file_exists(const std::string& path) {
    std::ifstream f(path);
    return f.good();
}

} // namespace

int main(int argc, char* argv[]) {
    std::string input_filename = "../file/input.txt";
    std::string output_filename = "../file/output.txt";

    if (argc >= 2) {
        input_filename = argv[1];
        if (argc >= 3) {
            output_filename = argv[2];
        } else {
            output_filename.clear();
        }
    } else if (!file_exists(input_filename) && file_exists("file/input.txt")) {
        input_filename = "file/input.txt";
        output_filename = "file/output.txt";
    }

    ParseResult result = parse_formulas_from_file(input_filename);
    if (!result.ok) {
        std::cerr << result.error_message << std::endl;
        return 1;
    }

    for (const auto& cnf : result.cnf_formulas) {
        std::cout << cnf << std::endl;
    }

    if (!output_filename.empty()) {
        std::ofstream output_file(output_filename);
        if (!output_file.is_open()) {
            std::cerr << "Cannot open output file: " << output_filename << std::endl;
            return 1;
        }
        for (const auto& cnf : result.cnf_formulas) {
            output_file << cnf << '\n';
        }
    }

    return 0;
}
