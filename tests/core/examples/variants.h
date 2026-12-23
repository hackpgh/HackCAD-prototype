// Examples of the commands of the module variants (src/core/params/variants.h).
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set variants() {
    return {"variants",
            then(a_block(),
                 {
                     {"add_parameter", R"({"name":"wall","formula":"2 mm"})"},
                     {"vary_parameter", R"({"parameter":"parameter-1","vary":true})"},
                     {"add_variant", R"({"name":"Small","values":{"parameter-1":"3 mm"}})"},
                     {"add_variant", R"({"name":"Big","copy":"variant-1","quantity":2})"},
                     {"change_variant", R"({"variant":"variant-2","values":{"parameter-1":"5 mm"}})"},
                     {"move_variant", R"({"variant":"variant-2","to":0})"},
                     {"use_variant", R"({"variant":"variant-2"})"},
                     {"delete_variant", R"({"variant":"variant-1"})"},
                     {"vary_parameter", R"({"parameter":"parameter-1","vary":false})"},
                 })};
}

} // namespace examples
