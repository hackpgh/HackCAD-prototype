// The module cabinets (src/core/cabinets/): a cabinet from a sheet, a panel that stands out, and drawers that become more.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set cabinets() {
    return {"cabinets", then(a_block(), {{"use_stock", R"({"stock":{"id":"plywood","name":"Plywood 18 mm","values":{"thickness":18,"width":1220,"length":2440},)"
                                                       R"("form":"sheet","material":"Plywood","grain":true},"next":true})"},
                                         {"add_cabinet", R"({"width":500,"depth":"600 mm","height":700,"at":[200,0,0]})"},
                                         {"edit_cabinet", R"({"feature":"cabinet-1","width":520})"},
                                         {"edit_panel", R"({"feature":"panel-3","offset":10})"},
                                         {"add_drawers", R"({"cabinet":"cabinet-1","count":1,"heights":"even","fronts":"inset",)"
                                                         R"("slides":{"id":"slide","size":"22 in","name":"22 in","length":558.8,"gap":12.7,"travel":558.8,"height":45.5}})"},
                                         {"edit_drawers", R"({"feature":"drawers-1","count":2,"heights":"graduated"})"}})};
}

} // namespace examples
