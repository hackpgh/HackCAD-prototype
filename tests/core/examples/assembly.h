// The module assembly (src/core/assembly/): the rail of the module joints 2 mm short of its post and made to fit again, and the post first.
#pragma once

#include "example.h"
#include "joints.h"

namespace examples {

inline Set assembly() {
    auto list = joints().commands;
    list.push_back({"edit_joint", R"({"feature":"joint-1","gap":0})"});
    list.push_back({"edit_extrude", R"({"feature":"extrude-1","width":38})"});
    list.push_back({"fix_fit", R"({"joint":"joint-1"})"});
    list.push_back({"set_build_order", R"({"bodies":["extrude-1","extrude-2"]})"});
    return {"assembly", std::move(list)};
}

} // namespace examples
