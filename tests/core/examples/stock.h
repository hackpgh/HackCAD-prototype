// The module stock (src/core/stock/): a rough board for the project, for a part, for what is drawn next and at the origin, milled
// to a square, then with another width, and a leg cut
// from it, a panel glued up from boards of it, and a length of flat bar.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set stock() {
    return {"stock", then(a_block(), {{"use_stock", R"({"stock":{"id":"maple-12-4","name":"Maple 12/4","values":{"thickness":76.2,"width":152.4,"length":2438.4},)"
                                                    R"("actual":{"thickness":76.2,"width":152.4,"length":2438.4},"nominal":{"thickness":76.2,"width":152.4},)"
                                                    R"("form":"rough","material":"Maple","sold":"12/4","grain":true,"source":"NHLA"},)"
                                                    R"("project":true,"parts":["part-1"],"next":true,"laid":true})"},
                                      {"change_stock", R"({"id":"maple-12-4","milled":{"kind":"square","formula":"57.15"}})"},
                                      {"change_stock", R"({"id":"maple-12-4","actual":{"width":160}})"},
                                      {"add_stock_cut", R"({"length":508,"grain":"length","at":[25,0],"name":"Leg",)"
                                                        R"("saw":{"id":"table-saw","name":"Table saw","kerf":3.175,"keepGrain":true}})"},
                                      {"edit_stock_cut", R"({"feature":"stock_cut-1","width":50,"angle":90})"},
                                      {"add_glue_up", R"({"length":600,"width":"400 mm","board":140,"at":[400,0],"name":"Top"})"},
                                      {"edit_glue_up", R"({"feature":"glue_up-1","moved":[20,0]})"},
                                      {"add_stock_bar", R"({"stock":{"id":"metal-flat-6x50-mm-steel-1018","name":"Flat bar 6 × 50 mm, Steel 1018",)"
                                                        R"("values":{"thickness":6,"width":50},"actual":{"thickness":6,"width":50},)"
                                                        R"("form":"bar","material":"Steel 1018"},"length":300,"at":[800,0],"name":"Rail"})"},
                                      {"edit_stock_bar", R"({"feature":"stock_bar-1","length":"250 mm"})"},
                                      {"set_cut_list", R"({"waste":30,"kerf":2.4,"keepGrain":false})"}})};
}

} // namespace examples
