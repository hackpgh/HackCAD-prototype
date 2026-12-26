// The examples of the module library (src/core/library/insert_commands.h): the disc magnet put into the block as a reference, made a
// part of its own and moved, then a footprint, and updated to a newer version of its file. Then the shape of a nut in a
// sketch, as lines and as a reference.
#pragma once

#include "core/json.h"
#include "core/library/part.h"

#include "example.h"
#include "start.h"

#include <string>

namespace examples {

/** The arguments that insert a built-in part: its file as the library has it, and more. */
inline std::string inserted(const std::string &id, const std::string &more) {
    return R"({"file":)" + json::write(json::Value{library::find_part(library::builtin_library(), id)->text}) + "," + more + "}";
}

/** The file of a built-in part as a newer version of it would have it. */
inline std::string newer(const std::string &id) {
    auto text = library::find_part(library::builtin_library(), id)->text;
    const std::string version = R"("version":")";
    const auto at = text.find(version) + version.size();
    text.replace(at, text.find('"', at) - at, "99.0.0");
    return R"({"file":)" + json::write(json::Value{text}) + "}";
}

inline Set library() {
    return {"library", then(a_block(), {{"insert_part", inserted("disc-magnet", R"("as":"reference","into":"part-1")")},
                                        {"edit_part", R"({"feature":"library_part-1","as":"part","at":[1,0,0,0,1,0,0,0,1,10,5,10]})"},
                                        {"edit_part", R"({"feature":"library_part-1","as":"footprint"})"},
                                        {"update_part", newer("disc-magnet")},
                                        {"add_sketch", R"({"part":"part-1","entities":[{"id":"point-1","kind":"point","position":[0,0]}],"constraints":[]})"},
                                        {"add_part_shape", inserted("hex-nut-metric", R"("feature":"sketch-1","side":"top","position":[200,100])")},
                                        {"show_part_shape", inserted("hex-nut-metric", R"("feature":"sketch-1","side":"side","inner":true,"rotation":1)")}})};
}

} // namespace examples
