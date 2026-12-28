// The module artwork (src/core/artwork/): words, a drawing and a scale on a face, and changes of them.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

/** The top of a_block(). */
inline constexpr const char *BLOCK_TOP = R"("face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";

inline Set artwork() {
    const std::string face = BLOCK_TOP;
    return {"artwork", then(a_block(), {{"add_artwork", "{" + face + R"(,"source":"text","words":"TOAST","font":"Inter Bold","height":6,"raise":true,"depth":0.6})"},
                                        {"edit_artwork", R"({"feature":"artwork-1","words":"HOT","height":"8 mm","angle":90,"x":-12})"},
                                        {"add_artwork", "{" + face + R"(,"source":"drawing","file":"square.svg","width":8,"x":12,"depth":0.3,)"
                                                        R"("drawing":"{\"drawing\":1,\"filled\":[],\"loops\":[[[0,0,10,0],[10,0,10,10],[10,10,0,10],[0,10,0,0]]],\"open\":[]}"})"},
                                        {"add_artwork", "{" + face + R"(,"source":"scale","length":30,"tick":5,"numberEvery":10,"unit":"mm","direction":"right","depth":0.2,"y":-6})"},
                                        {"edit_artwork", R"({"feature":"artwork-3","clear":["direction"],"length":25})"}})};
}

} // namespace examples
