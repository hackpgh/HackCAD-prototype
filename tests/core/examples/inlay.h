// The module inlay (src/core/inlay/): a square drawn on the block, its pocket and its insert.
#pragma once

#include "artwork.h"
#include "example.h"
#include "start.h"

namespace examples {

inline Set inlay() {
    return {"inlay", then(a_block(), {{"add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":10},"entities":[)"
                                                     R"({"id":"line-1","kind":"line","start":[-10,-6],"end":[10,-6]},{"id":"line-2","kind":"line","start":[10,-6],"end":[0,6]},)"
                                                     R"({"id":"line-3","kind":"line","start":[0,6],"end":[-10,-6]}],"constraints":[]})"},
                                      {"add_inlay", std::string("{") + BLOCK_TOP + R"(,"source":"sketch","sketch":"sketch-1","regions":["line-1+line-2+line-3"],"fit":"standard","depth":3,)"
                                                    R"("stock":{"id":"maple-1-8","name":"Maple 1/8 in","values":{"thickness":3.175,"width":152.4,"length":609.6},"form":"board","material":"Maple"}})"},
                                      {"edit_inlay", R"({"feature":"inlay-1","fit":"loose","bit":3.175})"},
                                      {"edit_inlay", R"({"feature":"inlay-1","clear":["bit"],"gap":0.1})"}})};
}

} // namespace examples
