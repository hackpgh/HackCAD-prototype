// The module drawing (src/core/drawing/commands.cpp): a sheet of a block with a hole, a view moved and set, a cell of its title block typed
// over, dimensions added, moved, given another edge and removed, a section and a detail taken from a view, the suggestion of a
// section put away, a hole table added, moved, given another point 0,0 and removed, a view removed, and the sheet deleted.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set drawing() {
    // Two edges of the block along x: the lower one in front and the lower one at the back.
    const std::string start = "+extrude-1/region(line-1,line-2,line-3,line-4)/start\"}";
    const auto edge = [&](const std::string &line) { return R"({"kind":"edge","feature":"extrude-1","path":"extrude-1/)" + line + "/side" + start; };
    const std::string top = R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";
    return {"drawing", then(a_block(), {{"add_hole", R"({"part":"part-1","kind":"tapped","size":"M5","face":)" + top +
                                                         R"(,"through":true,"positions":[{"x":10,"y":10}]})"},
                                        {"add_sheet", R"({"parts":["part-1"],"size":"A4","projection":"first","layout":"plain","scale":1,)"
                                                       R"("views":[{"kind":"front","x":100,"y":150},{"kind":"top","x":100,"y":80},)"
                                                       R"({"kind":"iso","x":220,"y":150}],"date":"2026-12-22","drawnBy":"Sam"})"},
                                        {"move_view", R"({"sheet":"sheet-1","view":"front","x":110,"y":160})"},
                                        {"set_view", R"({"sheet":"sheet-1","view":"iso","hidden":true,"scale":0.5})"},
                                        {"set_title_cell", R"({"sheet":"sheet-1","cell":"material","text":"PLA"})"},
                                        {"add_dimension", R"({"sheet":"sheet-1","view":"front","of":[)" + edge("line-1") +
                                                              R"(],"at":{"x":110,"y":140},"date":"2026-12-23"})"},
                                        {"add_dimensions", R"({"sheet":"sheet-1","dimensions":[{"view":"front",)"
                                                           R"("sources":[{"feature":"extrude-1","size":"distance"}],"turn":0,)"
                                                           R"("label":{"along":0,"across":10},"last":{"form":"straight","value":10,"first":[0,0],"second":[0,10],"way":[0,1]}}],"date":"2026-12-23"})"},
                                        {"move_dimension", R"({"sheet":"sheet-1","dimension":"dimension-1","at":{"x":112,"y":136}})"},
                                        {"repair_dimension", R"({"sheet":"sheet-1","dimension":"dimension-1","of":[)" + edge("line-3") + "]}"},
                                        {"remove_dimension", R"({"sheet":"sheet-1","dimension":"dimension-2"})"},
                                        {"add_section", R"({"sheet":"sheet-1","view":"front","from":{"x":80,"y":160},"to":{"x":140,"y":160},"at":{"x":110,"y":30}})"},
                                        {"add_detail", R"({"sheet":"sheet-1","view":"front","centre":{"x":110,"y":160},"radius":6,"at":{"x":180,"y":60}})"},
                                        {"hide_depth_hint", R"({"sheet":"sheet-1"})"},
                                        {"add_hole_table", R"({"sheet":"sheet-1","view":"top","date":"2026-12-25"})"},
                                        {"move_hole_table", R"({"sheet":"sheet-1","table":"hole-table-1","at":{"x":180,"y":190}})"},
                                        {"set_hole_origin", R"({"sheet":"sheet-1","table":"hole-table-1","of":{"kind":"corner","feature":"extrude-1",)"
                                                            R"("path":"extrude-1/line-1/side+extrude-1/line-2/side",)"
                                                            R"("other":"extrude-1/line-2/side+extrude-1/region(line-1,line-2,line-3,line-4)/end","at":[40,0,10]}})"},
                                        {"remove_hole_table", R"({"sheet":"sheet-1","table":"hole-table-1"})"},
                                        {"add_geometric_tolerance", R"({"sheet":"sheet-1","face":{"body":"extrude-1","face":2},"characteristic":"flatness","value":0.05})"},
                                        {"set_geometric_tolerance", R"({"sheet":"sheet-1","tolerance":"geometric-tolerance-1","value":0.1})"},
                                        {"move_geometric_tolerance", R"({"sheet":"sheet-1","tolerance":"geometric-tolerance-1","at":{"x":150,"y":120}})"},
                                        {"remove_geometric_tolerance", R"({"sheet":"sheet-1","tolerance":"geometric-tolerance-1"})"},
                                        {"remove_view", R"({"sheet":"sheet-1","view":"iso"})"},
                                        {"delete_sheet", R"({"sheet":"sheet-1"})"}})};
}

} // namespace examples
