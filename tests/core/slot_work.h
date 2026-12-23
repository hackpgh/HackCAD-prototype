// What the checks of filament slots and of 3MF files share (R-PRT-004, R-XCH-004): commands on a session, a printer, and a block
// raised on a box that stands for embossed letters, since HackCAD has no text yet.
#pragma once

#include "core/files.h"
#include "core/json.h"
#include "core/printers.h"
#include "core/session.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <cstdint>
#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "commands.h"
#include "sketch_fixtures.h"

namespace slot_work {

/** The top of the box `extrude-1`, by its name. */
inline const std::string TOP = "extrude-1/region(line-1,line-2,line-3,line-4)/end";

inline void run(core::Session &session, const std::string &command) {
    ASSERT_TRUE(std::holds_alternative<std::uint64_t>(session.execute(command))) << command;
}

/** The command that chooses a built-in printer. */
inline std::string choose(const std::string &printer) {
    const auto &found = *core::find_printer(core::builtin_printers(), printer);
    return commands::make("set_printer", json::write(json::Value{json::Object{{"printer", core::source_json(found)}}}));
}

/** The command that gives a body a slot. */
inline std::string slot(const std::string &body, int number) {
    return commands::make("set_slot", R"({"body":")" + body + R"(","slot":)" + std::to_string(number) + "}");
}

/** A 10 x 5 block 0.6 mm high, joined to the top of the box `extrude-1`. */
inline void raise_block(core::Session &session) {
    const json::Value drawn{sketch::to_json(fixtures::rectangle(5, 5, 10, 5))};
    run(session, commands::make("add_sketch", R"({"part":"part-1","entities":)" + json::write(*drawn.member("entities")) +
                                                  R"(,"constraints":)" + json::write(*drawn.member("constraints")) +
                                                  R"(,"attachment":{"face":{"feature":"extrude-1","path":")" + TOP + R"("}}})"));
    const auto found = sketch::regions(fixtures::rectangle(5, 5, 10, 5)).list;
    ASSERT_EQ(found.size(), 1u);
    run(session, commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":[")" + found.front().name +
                                                   R"("],"distance":0.6,"operation":"join"})"));
}

} // namespace slot_work
