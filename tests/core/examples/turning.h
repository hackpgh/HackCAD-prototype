// The module turning (src/core/turning/): a leg from a square blank, turned to a cone below its square part, and then with less of that.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set turning() {
    const auto line = [](const char *points, const char *from) {
        return Example{"draw_shape", std::string(R"({"feature":"sketch-1","shape":"line","reach":0.01,"automatic":false,"points":)") + points + from + "}"};
    };
    return {"turning", then(a_block(), {{"use_stock", R"({"stock":{"id":"walnut-8-4","name":"Walnut 8/4","values":{"thickness":50,"width":152.4,"length":2438.4},)"
                                                      R"("actual":{"thickness":50,"width":152.4,"length":2438.4},"form":"board","material":"Walnut","grain":true},"project":true})"},
                                        {"add_stock_cut", R"({"length":400,"width":50,"at":[0,200],"name":"Leg"})"},
                                        {"start_turning", R"({"face":{"feature":"stock_cut-1","path":"stock_cut-1/region(line-1,line-2,line-3,line-4)/end"}})"},
                                        line("[[0,-100],[20,-100]]", ""),
                                        line("[[20,-100],[10,-400]]", R"(,"from":{"entity":"line-2","at":"end"})"),
                                        line("[[10,-400],[0,-400]]", R"(,"from":{"entity":"line-3","at":"end"})"),
                                        {"add_rule", R"({"feature":"sketch-1","type":"turning_diameter","value":44,)"
                                                     R"("items":[{"entity":"line-2","at":"end"},{"entity":"line-1"}]})"},
                                        {"add_turning", R"({"sketch":"sketch-1","square":"100 mm"})"},
                                        {"edit_turning", R"({"feature":"turning-1","square":120})"},
                                        {"edit_turning", R"({"feature":"turning-1","square":100})"}})};
}

} // namespace examples
