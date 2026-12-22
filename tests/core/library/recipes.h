// How the files of the built-in library (data/library) are made: each part drawn with the commands that people use, with
// its sizes from the tables of its standard. library_maker writes them; library_tests checks that the files are what the
// recipes make, so that a file is never changed by hand.
#pragma once

#include <string>
#include <vector>

namespace recipes {

/** A file of the built-in library. */
struct File {
    std::string name; ///< Such as `socket-head-cap-screw-metric.json`.
    std::string text;
};

/** Every file, in the order of their names. */
std::vector<File> all();

} // namespace recipes
