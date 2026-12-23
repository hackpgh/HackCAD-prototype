// The examples of the module library (src/core/library/insert_commands.h): the disc magnet put into the block as a reference, made a
// part of its own and moved, then a footprint.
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

inline Set library() {
    return {"library", then(a_block(), {{"insert_part", inserted("disc-magnet", R"("as":"reference","into":"part-1")")},
                                        {"edit_part", R"({"feature":"library_part-1","as":"part","at":[1,0,0,0,1,0,0,0,1,10,5,10]})"},
                                        {"edit_part", R"({"feature":"library_part-1","as":"footprint"})"}})};
}

} // namespace examples
