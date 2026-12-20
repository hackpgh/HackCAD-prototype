// Examples of the commands of the module fits (src/core/features/fit_commands.cpp): a pin standing in the block, a socket
// for it in the top of the block made deeper, a hole with a slip fit for it, five test pieces of the fit, the gap that
// fitted kept in the printer, and a machine chosen.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set fits() {
    const std::string top = R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";
    return {"fits",
            then(a_block(),
                 {{"add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":0},)"
                                 R"("entities":[{"id":"circle-1","kind":"circle","center":[5,5],"radius":2}],"constraints":[]})"},
                  {"add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["circle-1"],"distance":20})"},
                  {"add_socket", R"({"part":"part-1","face":)" + top + R"(,"holds":"extrude-2","fit":"slip","depth":5})"},
                  {"edit_socket", R"({"feature":"socket-1","depth":"6 mm","keepHoles":true})"},
                  {"add_hole", R"({"part":"part-1","kind":"simple","size":"custom","face":)" + top +
                                   R"(,"through":true,"fit":"running","holds":"extrude-2","positions":[{"x":12,"y":5}]})"},
                  {"add_fit_test", R"({"holds":"extrude-2","fit":"slip","part":"part-1"})"},
                  {"save_fit", R"({"fit":"slip","gap":0.25,"date":"2026-12-20","scope":"printer"})"},
                  {"set_machine", R"({"machine":{"id":"router","name":"Router","values":{"slip":0.05,"tool":3.175}}})"}})};
}

} // namespace examples
