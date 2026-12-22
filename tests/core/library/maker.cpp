// Writes the files of the built-in library: library_maker <folder>, usually data/library. Run it after a recipe changes.
#include "recipes.h"

#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

int main(int count, char **arguments) {
    if (count != 2) {
        std::cerr << "library_maker <folder>\n";
        return 2;
    }
    try {
        const std::string name = arguments[1];
        const std::filesystem::path folder = std::u8string(name.begin(), name.end());
        std::filesystem::create_directories(folder);
        for (const auto &file : recipes::all()) {
            std::ofstream out(folder / file.name, std::ios::binary);
            out << file.text;
            if (!out)
                throw std::runtime_error("cannot write " + file.name);
        }
    } catch (const std::exception &problem) {
        std::cerr << problem.what() << "\n";
        return 1;
    }
    return 0;
}
