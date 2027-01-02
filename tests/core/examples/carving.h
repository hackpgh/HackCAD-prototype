// The module carving (src/core/carving/): a relief from a small depth picture, and a change of it.
#pragma once

#include "core/carving/depths.h"
#include "core/json.h"

#include "artwork.h"
#include "example.h"
#include "start.h"

#include <cstdint>
#include <string>

namespace examples {

/** `"depths":` with a ramp of five columns and four rows. */
inline std::string small_ramp() {
    core::carving::Depths depths{.columns = 5, .rows = 4, .samples = {}, .across = 5, .down = 4};
    for (std::size_t i = 0; i < 20; ++i)
        depths.samples.push_back(static_cast<std::uint16_t>(i % 5 * 16'000));
    return R"("depths":)" + json::write(json::Value{core::carving::kept_text(depths)});
}

inline Set carving() {
    return {"carving", then(a_block(), {{"add_carved_relief", "{" + small_ramp() + R"(,"width":40,"depth":5,"base":2,"high":"black","smoothing":1,"fade":2,"stock":19})"},
                                        {"edit_carved_relief", R"({"feature":"carved_relief-1","width":"50 mm","depth":6,"clear":["stock"]})"},
                                        {"add_carved_relief", "{" + small_ramp() + "," + BLOCK_TOP + R"(,"raised":true,"width":8,"height":6,"depth":1,"x":1,"y":-1,"angle":30})"}})};
}

} // namespace examples
