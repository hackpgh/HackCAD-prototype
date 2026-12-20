// Examples of the commands of the module params (src/core/params/).
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set params() {
    return {"params",
            then(a_block(),
                 {
                     {"add_parameter", R"({"name":"wall","formula":"2 mm"})"},
                     {"edit_parameter", R"({"parameter":"parameter-1","formula":"3 mm"})"},
                     {"rename_parameter", R"({"parameter":"parameter-1","name":"shell_t"})"},
                     {"arrange_parameters", R"({"parameters":["parameter-1"],"group":"Bin","before":""})"},
                     {"use_parameter", R"({"places":[{"feature":"extrude-1","field":"width"}],"name":"box_w"})"},
                     {"add_parameter", R"({"name":"lid","formula":"yes"})"},
                     {"set_condition", R"({"feature":"extrude-1","parameter":"parameter-3","value":false})"},
                     {"move_parameter", R"({"parameter":"parameter-1","part":"part-1"})"},
                     {"delete_parameter", R"({"parameter":"parameter-1"})"},
                     {"paste_parameters", R"({"text":"{\"hackcadParameters\":1,\"name\":\"Set\",\"needs\":[],\"parameters\":[{\"name\":\"grid\",)"
                                          R"(\"formula\":\"42 mm\",\"kind\":\"length\",\"typed\":\"mm\"}]}"})"},
                     {"set_printer", R"({"printer":{"id":"P1","name":"P1","values":{"slip":0.2}}})"},
                     {"set_stock", R"({"part":"part-1","stock":{"id":"ply","name":"Plywood","values":{"thickness":18}}})"},
                 })};
}

} // namespace examples
