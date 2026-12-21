// The examples of the module exchange (src/core/exchange/): a cube from an STL file as a reference beside a block, moved.
#pragma once

#include "example.h"
#include "start.h"

#include "../import_work.h"
#include "../mesh_text.h"

namespace examples {

inline Set exchange() {
    return {"exchange", then(a_sketch(), {{"import", imports::arguments("cube.stl", mesh_text::binary_stl(10), "reference", 25.4)},
                                          {"move_reference", imports::shifted("import-1", 50, 0, 0)}})};
}

} // namespace examples
