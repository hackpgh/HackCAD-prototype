// The module stock (src/core/stock/): a rough board for the project, for a part, for what is drawn next and at the origin, milled
// to a square, and then with another width.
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
                                      {"change_stock", R"({"id":"maple-12-4","actual":{"width":160}})"}})};
}

} // namespace examples
