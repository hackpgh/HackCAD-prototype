// A module drawn for the tests, with four holes near its corners or with none.
#pragma once

#include <string>

#include "recipes_modules.h"

namespace recipes {

/** `hole` across, `edge` from the edges; 0 for a board without holes. */
inline std::string plain_module(bool holes, double width = 40, double length = 30, double hole = 3.2, double edge = 4, bool warm = false) {
    Board board{.name = "plain", .width = width, .length = length, .parts = {{0, 0, 10, 10, 4}}, .version = "1", .warm = warm};
    if (holes) {
        const double x = width / 2 - edge, y = length / 2 - edge;
        board.holes = {{-x, -y}, {x, -y}, {-x, y}, {x, y}};
        board.hole = hole;
    }
    return module_file(facts(warm ? "warm" : "plain", warm ? "Warm module" : "Plain module", "boards", "Drawn for a test", {}, wired("U", "BOARD", {{supply("5V", "5V"), {0, 0, 1.6}}, {ground("GND"), {5, 0, 1.6}}})), board).text;
}

} // namespace recipes
