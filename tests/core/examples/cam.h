// Examples of the commands of the module cam (src/core/cam/commands.cpp): a job with two setups and two operations, changed and deleted.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set cam() {
    const std::string top = R"({"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}})";
    return {"cam",
            then(a_block(), {{"add_job", R"({"machine":{"id":"shapeoko-3-xl","name":"Shapeoko 3 XL"},"travel":{"x":812,"y":406},"body":"extrude-1","blank":{"kind":"margin","margin":10}})"},
                             {"change_job", R"({"job":"job-1","name":"Lid","zero":{"height":"top","place":"center"}})"},
                             {"add_setup", R"({"job":"job-1","flip":"x"})"},
                             {"change_setup", R"({"setup":"setup-2","name":"Underside","pins":[{"x":5,"y":5,"diameter":6.35}]})"},
                             {"add_operation", R"({"setup":"setup-1","type":"pocket","tool":"bit-1-4","need":{"narrowest":8},"geometry":[)" + top + R"(],"settings":{"depth":3,"stepover":40}})"},
                             {"add_operation", R"({"setup":"setup-1","type":"drill","tool":"bit-1-8"})"},
                             {"change_operation", R"({"operation":"operation-1","geometry":[)" + top + R"(],"tool":"bit-1-2","settings":{"depth":4,"preset":"gentle","stepover":null,"tabs":{"count":4,"width":6,"height":2}},"on":false})"},
                             {"move_operation", R"({"operation":"operation-2","to":0,"setup":"setup-2"})"},
                             {"renumber_tools", R"({"job":"job-1"})"},
                             {"delete_operation", R"({"operation":"operation-2"})"},
                             {"delete_setup", R"({"setup":"setup-2"})"},
                             {"add_model_operations", R"({"setup":"setup-1"})"},
                             {"delete_job", R"({"job":"job-1"})"}})};
}

} // namespace examples
