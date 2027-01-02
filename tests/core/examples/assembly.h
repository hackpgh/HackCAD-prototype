// The module assembly (src/core/assembly/): the rail of the module joints 2 mm short of its post and made to fit again, and the post first.
// Then the part placed twice in the assembly, grouped, taken apart, joined and out again.
#pragma once

#include "belts.h"
#include "example.h"
#include "interfaces.h"
#include "joints.h"
#include "lifts.h"

#include "core/json.h"
#include "core/library/part.h"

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
    list.push_back({"insert_instance", R"({"part":"part-1","at":[1,0,0,0,1,0,0,0,1,0,300,0]})"});
    list.push_back({"add_mate", R"({"type":"slider","still":{"place":"inst-1"},"moving":{"place":"inst-2","on":"face",)"
                                R"("name":{"feature":"extrude-1","path":"extrude-1/line-1/side"}},"limits":{"travel":{"lowest":0,"highest":"=100 mm"}}})"});
    list.push_back({"edit_mate", R"({"mate":"mate-1","values":{"travel":20}})"});
    list.push_back({"repeat_mate", R"({"mate":"mate-1","instances":["inst-4"]})"});
    const std::string edge = R"("on":"edge","name":{"feature":"extrude-1","path":"extrude-1/line-1/side+extrude-1/line-2/side"}})";
    list.push_back({"edit_mate", R"({"mate":"mate-2","type":"revolute","still":{"place":"inst-1",)" + edge + R"(,"moving":{"place":"inst-4",)" + edge + "}"});
    list.push_back({"add_link", R"({"kind":"belt","drivers":["mate-2"],"driven":"mate-1","sizes":{"teeth":20,"pitch":2}})"});
    list.push_back({"edit_link", R"({"link":"link-1","reverse":true,"microsteps":32})"});
    list.push_back({"add_drive", R"({"mate":"mate-2"})"});
    list.push_back({"edit_drive", R"({"drive":"drive-1","speed":-30})"});
    list.push_back({"drive_joint", R"({"mate":"mate-2","value":90})"});
    list.push_back({"add_study", R"({"kind":"turn","mate":"mate-2"})"});
    list.push_back({"edit_study", R"({"study":"study-1","plots":[{"mate":"mate-1","freedom":"travel"}]})"});
    list.push_back({"delete_studies", R"({"studies":["study-1"]})"});
    list.push_back({"delete_drives", R"({"drives":["drive-1"]})"});
    list.push_back({"delete_links", R"({"links":["link-1"]})"});
    list.push_back({"delete_mates", R"({"mates":["mate-1","mate-2"]})"});
    list.push_back({"add_automatic_mates", R"({"pairs":[{"still":"inst-1","moving":"inst-2"}]})"});
    list.push_back({"settle_mates", R"({})"});
    list.push_back({"add_placing", R"({"kind":"distance","ends":[{"place":"inst-4"},{"place":"inst-1"}],"along":"x","value":"=30 mm"})"});
    list.push_back({"edit_placing", R"({"placing":"placing-1","value":25})"});
    list.push_back({"delete_placings", R"({"placings":["placing-1"]})"});
    list.push_back({"accept_offer", R"({"instance":"inst-4","at":[1,0,0,0,1,0,0,0,1,0,400,0],"still":{"place":"inst-1"}})"});
    list.push_back({"add_gear_pair", R"({"host":{"place":"inst-1","on":"face","name":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}},"ratio":2,"direction":90})"});
    list.push_back({"edit_gear_pair", R"({"link":"link-2","ratio":3,"module":1.5,"backlash":0.2})"});
    list.push_back({"move_gear", R"({"link":"link-2","direction":120})"});
    list.push_back({"drive_gear", R"({"mate":"mate-5","side":"gear","motor":{"file":)" +
                                      json::write(json::Value{library::find_part(library::builtin_library(), "gear-motor-n20")->text}) + "}}"});
    list.push_back({"delete_instances", R"({"instances":["inst-1","inst-2","inst-4"]})"});
    const auto more = belts(8, 3, 2);
    list.insert(list.end(), more.begin(), more.end());
    const auto halves = interfaces(10, 3, 13, 11, 2);
    list.insert(list.end(), halves.begin(), halves.end());
    const auto mechanisms = lifts(15);
    list.insert(list.end(), mechanisms.begin(), mechanisms.end());
    return {"assembly", std::move(list)};
}

} // namespace examples
