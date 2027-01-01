// Examples of the commands of the module board_milling (src/core/cam/board_commands.cpp): a board from its files, and jobs that mill it.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

/** The files of a small board with one trace between two pads, for the args of `import_board`: open for more. */
inline std::string small_board() {
    const std::string head = R"(<svg xmlns='http://www.w3.org/2000/svg' width='40mm' height='30mm' viewBox='0 0 40 30'>)";
    const auto file = [&](const std::string &name, const std::string &shapes) { return R"({"name":")" + name + R"(","text":")" + head + shapes + R"(</svg>"})"; };
    return R"({"bottom":)" + file("copper.svg", "<path fill='none' stroke='#c83434' stroke-width='1' d='M10 15L30 15'/><circle cx='10' cy='15' r='1.5'/><circle cx='30' cy='15' r='1.5'/>") +
           R"(,"holes":)" + file("holes.svg", "<circle cx='10' cy='15' r='0.5'/><circle cx='30' cy='15' r='0.5'/>") +
           R"(,"outline":)" + file("edge.svg", "<path fill='none' stroke='black' d='M0 0L40 0L40 30L0 30Z'/>");
}

inline Set board_milling() {
    const std::string machine = R"("machine":{"id":"shapeoko-3-xl","name":"Shapeoko 3 XL"},"travel":{"x":812,"y":406})";
    return {"board_milling",
            {{"import_board", small_board() + R"(,"name":"Night light"})"},
             {"import_board", small_board() + R"(,"thickness":1.6,"copper":0.035,"job":{)" + machine + "}}"},
             {"add_board_job", R"({"body":"milled_board-1",)" + machine + "}"},
             {"insert_board_template", R"({"template":"game-controller"})"},
             {"mill_board", R"({"layout":"layout-1","openConnections":true,"job":{)" + machine + "}}"},
             {"update_board_job", R"({"job":"job-3","openConnections":true,"travel":{"x":812,"y":406},"bits":[],"again":true})"},
             {"update_board_job", R"({"job":"job-3","layout":"layout-1","again":true})"}}};
}

} // namespace examples
