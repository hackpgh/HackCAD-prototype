// The module tolerance (src/core/tolerance/): a tolerance on the height of a block, two limits instead, none again, and one on a dimension of a sheet.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set tolerance() {
    const std::string of = R"([{"kind":"edge","feature":"extrude-1","path":"extrude-1/line-1/side+extrude-1/region(line-1,line-2,line-3,line-4)/start"}])";
    return {"tolerance", then(a_block(), {{"set_tolerance", R"({"feature":"extrude-1","field":"distance","type":"deviations","upper":"0.02","lower":"-0.01"})"},
                                          {"set_tolerance", R"({"feature":"extrude-1","field":"distance","type":"limits","upper":"10.05 mm","lower":"9.95"})"},
                                          {"set_tolerance", R"({"feature":"extrude-1","field":"distance","type":"none"})"},
                                          {"add_sheet", R"({"parts":["part-1"],"size":"A4","projection":"first","layout":"plain","scale":1,)"
                                                        R"("views":[{"kind":"front","x":100,"y":150}],"date":"2026-12-28","drawnBy":"Sam"})"},
                                          {"add_dimension", R"({"sheet":"sheet-1","view":"front","of":)" + of + R"(,"at":{"x":100,"y":130},"date":"2026-12-28"})"},
                                          {"set_sheet_tolerance", R"({"sheet":"sheet-1","dimension":"dimension-1","type":"plusMinus","upper":"0.1","date":"2026-12-28"})"}})};
}

} // namespace examples
