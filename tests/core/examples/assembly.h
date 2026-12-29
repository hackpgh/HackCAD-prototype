// The module assembly (src/core/assembly/): the rail of the module joints 2 mm short of its post and made to fit again, and the post first.
// Then both placed in the assembly, grouped, taken apart and out again.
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
    list.push_back({"insert_instance", R"({"part":"part-1","name":"Left","at":[1,0,0,0,1,0,0,0,1,100,0,0]})"});
    list.push_back({"insert_instance", R"({"part":"part-1","mode":"reference"})"});
    list.push_back({"create_assembly", R"({"name":"Frame","instances":["inst-1","inst-2"]})"});
    list.push_back({"set_instance", R"({"instance":"inst-3","name":"Gantry","hidden":true})"});
    list.push_back({"move_instances", R"({"instances":["inst-1"],"by":[0,1,0,-1,0,0,0,0,1,0,50,0]})"});
    list.push_back({"regroup_instances", R"({"instances":["inst-2"],"from":"inst-3"})"});
    list.push_back({"dissolve_assembly", R"({"instance":"inst-3"})"});
    list.push_back({"delete_instances", R"({"instances":["inst-1","inst-2"]})"});
    return {"assembly", std::move(list)};
}

} // namespace examples
