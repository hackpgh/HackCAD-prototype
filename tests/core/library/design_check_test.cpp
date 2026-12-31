// What is around a module: its room, and the openings in front of its ports (R-ELEC-023 C6).
#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "core/electronics/design_check.h"
#include "core/library/part.h"
#include "insert_work.h"

namespace {

using namespace insert_work;
using core::electronics::ModuleFinding;

constexpr double USB_UP = 5.68; // of the ESP32-C3 SuperMini, over its lowest plastic

constexpr double MIDDLE = 20;  // the case has a corner at the origin

/** Cuts a rectangle out of the case: on a plane, by its corners, from the middle of the case. */
void cut_out(Work &work, int number, const std::string &plane, double offset, std::pair<double, double> low, std::pair<double, double> high, const std::string &how) {
    const std::vector<std::pair<double, double>> corners{low, {high.first, low.second}, high, {low.first, high.second}};
    const double up = plane == "top" ? MIDDLE : 0;
    const auto at = [&](const auto &corner) { return "[" + std::to_string(MIDDLE + corner.first) + "," + std::to_string(up + corner.second) + "]"; };
    std::string lines;
    for (std::size_t i = 0; i < 4; ++i)
        lines += (i ? R"(,{"id":"line-)" : R"({"id":"line-)") + std::to_string(i + 1) + R"(","kind":"line","start":)" + at(corners[i]) + R"(,"end":)" + at(corners[(i + 1) % 4]) + "}";
    const auto n = std::to_string(number);
    work.good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":")" + plane + R"(","offset":)" + std::to_string(offset) + R"(},"entities":[)" + lines + R"(],"constraints":[]})"));
    work.good(commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-)" + n + R"(","regions":[")" + work.region("sketch-" + n) + R"("],"operation":"cut","body":"extrude-1",)" + how + "}"));
}

/** A case that is open at the top, 3 mm around the board, its floor 3 mm thick, with a hole for the plug `off` beside the middle. */
void case_around(Work &work, double off, double wide = 10) {
    work.good(commands::part("Case"));
    work.good(commands::extrude("part-1", 40, 40, 25));
    cut_out(work, 1, "top", 3, {-12, -16.16}, {12, 14.26}, R"("distance":30)");
    cut_out(work, 2, "front", 0, {off - wide / 2, 8 + USB_UP - 2.5}, {off + wide / 2, 8 + USB_UP + 2.5}, R"("distance":60,"direction":"symmetric")");
}

std::vector<ModuleFinding> checked(const Work &work) { return core::electronics::design_check(work.model(), [] { return false; }).value(); }
ModuleFinding first(const std::vector<ModuleFinding> &all, ModuleFinding::Kind kind) { return *std::ranges::find(all, kind, &ModuleFinding::kind); }

std::string board() { return builtin("esp32-c3-supermini").text; }

} // namespace

TEST(design_check, measures_the_room_and_finds_the_hole_for_the_plug) {
    Work work;
    case_around(work, 0);
    EXPECT_EQ("ok", work.insert(board(), place(MIDDLE, MIDDLE, 8)));
    const auto all = checked(work);
    ASSERT_EQ(all.size(), 2U);
    const auto room = first(all, ModuleFinding::Kind::clearance), usb = first(all, ModuleFinding::Kind::port);
    EXPECT_NEAR(room.distance, 3, 1e-3);
    EXPECT_EQ(room.level, ModuleFinding::Level::ok);
    EXPECT_EQ(room.other, "extrude-1");
    EXPECT_EQ(usb.state, ModuleFinding::State::aligned);
    EXPECT_NEAR(usb.offset, 0, 0.05);
    EXPECT_EQ(usb.port, "USB");
}

TEST(design_check, warns_when_the_hole_is_beside_the_plug) {
    for (const auto &[off, state] : std::vector<std::pair<double, ModuleFinding::State>>{{0.8, ModuleFinding::State::aligned}, {2, ModuleFinding::State::off}, {7, ModuleFinding::State::off}}) {
        SCOPED_TRACE(off);
        Work work;
        case_around(work, off);
        EXPECT_EQ("ok", work.insert(board(), place(MIDDLE, MIDDLE, 8)));
        const auto usb = first(checked(work), ModuleFinding::Kind::port);
        EXPECT_EQ(usb.state, state);
        EXPECT_NEAR(usb.offset, off, 0.05);
        EXPECT_EQ(usb.level == ModuleFinding::Level::warning, state == ModuleFinding::State::off);
    }
}

TEST(design_check, leaves_out_what_holds_the_module) {
    Work work;
    case_around(work, 0);
    const auto floor = R"(,"joint":{"body":"extrude-1","face":"extrude-2/region(line-1,line-2,line-3,line-4)/start"})";
    ASSERT_EQ("ok", work.insert(board(), R"("as":"mount",)" + place(MIDDLE, MIDDLE, 3) + floor));
    const auto all = checked(work);
    const auto room = first(all, ModuleFinding::Kind::clearance);
    EXPECT_NEAR(room.distance, 3, 1e-3);
    EXPECT_NE(first(all, ModuleFinding::Kind::port).state, ModuleFinding::State::blocked);
}

TEST(design_check, tells_a_touch_a_closed_wall_and_no_case) {
    Work closed;
    closed.good(commands::part("Case"));
    closed.good(commands::extrude("part-1", 40, 40, 25));
    cut_out(closed, 1, "top", 3, {-9, -13.6}, {12, 14.26}, R"("distance":30)");
    EXPECT_EQ("ok", closed.insert(board(), place(MIDDLE, MIDDLE, 8)));
    const auto all = checked(closed);
    EXPECT_EQ(first(all, ModuleFinding::Kind::clearance).level, ModuleFinding::Level::error); // it touches the wall at its left
    EXPECT_EQ(first(all, ModuleFinding::Kind::port).state, ModuleFinding::State::blocked);

    Work alone;
    EXPECT_EQ("ok", alone.insert(board(), place(MIDDLE, MIDDLE, 8)));
    const auto free = checked(alone);
    EXPECT_EQ(free.front().kind, ModuleFinding::Kind::unchecked);
    EXPECT_EQ(first(free, ModuleFinding::Kind::port).state, ModuleFinding::State::open);
}
