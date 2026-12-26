// The module stock (src/core/stock/): a rough board for the project, for a part, for what is drawn next and at the origin, milled
// to a square, then with another width, and a leg cut
// from it.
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
                                      {"edit_stock_cut", R"({"feature":"stock_cut-1","width":50,"angle":90})"}})};
}

} // namespace examples
