// Modelled threads in the kernel (R-FEAT-017 TC-2).
#include "core/kernel/history.h"
#include "core/kernel/thread.h"

#include <cmath>
#include <cstddef>
#include <numbers>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "solids.h"

using namespace kernel;
using namespace solids;

namespace {

const Plane STANDING{{0, 0, 0}, {1, 0, 0}, {0, -1, 0}};
const Axis UPRIGHT{{0, 0, 0}, {0, 0, 1}};

/** The pieces of material along a line parallel to the axis, as (start, width) from below. */
std::vector<std::pair<double, double>> teeth(const Shape &shape, double radius) {
    const auto along = crossings(shape, {radius, 0, -5}, {0, 0, 1});
    EXPECT_TRUE(along) << along.failure().reason;
    std::vector<std::pair<double, double>> found;
    if (!along || along->size() % 2 != 0)
        return found;
    for (std::size_t i = 0; i + 1 < along->size(); i += 2)
        found.emplace_back((*along)[i] - 5, (*along)[i + 1] - (*along)[i]);
    return found;
}

/** Checks the teeth inside the thread: one pitch apart, and as wide as the pitch line less the clearance. */
void expect_teeth(const std::vector<std::pair<double, double>> &found, double pitch, double clear) {
    ASSERT_GE(found.size(), 4u);
    const double wide = pitch / 2 - 2 * (clear / 2) / std::cos(std::numbers::pi / 6);
    for (std::size_t i = 1; i + 2 < found.size(); ++i) {
        EXPECT_NEAR(found[i + 1].first - found[i].first, pitch, 0.005) << "tooth " << i;
        EXPECT_NEAR(found[i].second, wide, 0.005) << "tooth " << i;
    }
}

} // namespace

// TC-2: an M8 × 1.25 shaft and an M20 × 2.5 nut, modelled with printer.clear = 0.25.
TEST(thread, a_modelled_shaft_and_nut_are_closed_valid_and_measure_right) {
    const auto shaft = revolve_traced({rectangle(0, 0, 4, 20), {}, STANDING}, UPRIGHT, 360);
    ASSERT_TRUE(shaft);
    const auto groove = thread_cutter({.origin = {0, 0, 20}, .axis = {0, 0, -1}, .major = 8, .pitch = 1.25, .length = 20,
                                       .inside = false, .clear = 0.25, .left = false});
    ASSERT_TRUE(groove) << groove.failure().reason;
    const auto threaded = combine(Boolean::cut, shaft->shape, *groove);
    ASSERT_TRUE(threaded) << threaded.failure().reason;
    EXPECT_EQ(measured(*threaded).solids, 1);
    expect_teeth(teeth(*threaded, (8 - 0.649519 * 1.25) / 2), 1.25, 0.25);

    const auto block = moved(*box(40, 40, 16), {-20, -20, 0});
    ASSERT_TRUE(block);
    const auto cutter = thread_cutter({.origin = {0, 0, 16}, .axis = {0, 0, -1}, .major = 20, .pitch = 2.5, .length = 16,
                                       .inside = true, .clear = 0.25, .left = false});
    ASSERT_TRUE(cutter) << cutter.failure().reason;
    const auto nut = combine(Boolean::cut, *block, *cutter);
    ASSERT_TRUE(nut) << nut.failure().reason;
    EXPECT_EQ(measured(*nut).solids, 1);
    expect_teeth(teeth(*nut, (20 - 0.649519 * 2.5) / 2), 2.5, 0.25);
}

// C4: the limits.
TEST(thread, refuses_pitches_and_lengths_beyond_its_limits) {
    EXPECT_EQ(outcome(thread_cutter({.origin = {}, .axis = {0, 0, 1}, .major = 3, .pitch = 0.3, .length = 5, .inside = true,
                                     .clear = 0, .left = false})),
              "bad_input");
    EXPECT_EQ(outcome(thread_cutter({.origin = {}, .axis = {0, 0, 1}, .major = 8, .pitch = 1.25, .length = 30, .inside = true,
                                     .clear = 0, .left = false})),
              "bad_input");
}
