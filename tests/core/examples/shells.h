// Examples of the commands of the module shells (src/core/features/shell_commands.cpp): the block hollowed to a wall of 2 mm
// open at the top, the wall changed to a formula; then a draft that leans two sides of the block by 2 degrees away from the
// bottom, turned the other way.
#pragma once

#include "example.h"
#include "start.h"

#include <string>

namespace examples {

inline Set shells() {
    const auto face = [](const char *path) { return std::string(R"({"feature":"extrude-1","path":"extrude-1/)") + path + "\"}"; };
    const auto top = face("region(line-1,line-2,line-3,line-4)/end");
    const auto bottom = face("region(line-1,line-2,line-3,line-4)/start");
    return {"shells",
            then(a_block(),
                 {{"add_draft", R"({"part":"part-1","faces":[)" + face("line-1/side") + "," + face("line-3/side") + R"(],"pull":)" + bottom +
                                    R"(,"angle":2})"},
                  {"edit_draft", R"({"feature":"draft-1","flip":true,"angle":"1.5"})"},
                  {"add_shell", R"({"part":"part-1","body":"extrude-1","faces":[)" + top + R"(],"wall":2})"},
                  {"edit_shell", R"({"feature":"shell-1","wall":"1.5 mm"})"}})};
}

} // namespace examples
