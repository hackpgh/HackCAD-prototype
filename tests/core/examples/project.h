// Examples of the commands of the module project (src/core/project_commands.cpp).
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set project() {
    return {"project", then(a_block(), {
                                           {"add_plane", R"({"part":"part-1","base":"top","offset":25})"},
                                           {"rename_feature", R"({"feature":"extrude-1","name":"Plate"})"},
                                           {"rename_part", R"({"part":"part-1","name":"Base"})"},
                                           {"set_units", R"({"units":"in_decimals"})"},
                                           {"set_type", R"({"type":"jewelry","basedOn":"machining","toolSets":["motion"]})"},
                                           {"delete_feature", R"({"feature":"extrude-1"})"},
                                           {"delete_part", R"({"part":"part-1"})"},
                                       })};
}

} // namespace examples
