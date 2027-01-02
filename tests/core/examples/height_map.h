// The commands of the module height_map, each as it is stored (R-CAM-037).
#pragma once

#include "example.h"

#include <string>

namespace examples {

/** What the heights are measured for, as its view says it. */
inline std::string measured_place() {
    return R"("area":[20,20,90,60],"place":"top","columns":2,"rows":2,"machines":[{"id":"shapeoko-3-xl","name":"Shapeoko 3 XL","units":"mm"}])";
}

inline Set height_map() {
    return {"height_map",
            then(a_block(),
                 {{"add_job", R"({"machine":{"id":"shapeoko-3-xl","name":"Shapeoko 3 XL"},"travel":{"x":812,"y":406},"body":"extrude-1","blank":{"kind":"margin","margin":10}})"},
                  {"change_height_map", R"({"setup":"setup-1","on":true})"},
                  {"change_height_map", R"({"setup":"setup-1","columns":2,"rows":2,"clear":true})"},
                  {"set_heights", R"({"setup":"setup-1","points":[{"point":1,"z":0.05},{"point":2}],)" + measured_place() + "}"},
                  {"load_heights", R"({"setup":"setup-1","inches":false,"text":"20 20 0.05\n90 20 0\n20 60 -0.02\n90 60 0.1\n",)" + measured_place() + "}"}})};
}

} // namespace examples
