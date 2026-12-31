// A board typed from measurements (R-ELEC-025).
#include <array>
#include <string>

#include <gtest/gtest.h>

#include "core/electronics/modules.h"
#include "core/electronics/typed_board.h"
#include "core/eval/model_imports.h"
#include "insert_work.h"

namespace {

using namespace insert_work;
namespace electronics = core::electronics;

const std::string BOARD = R"("length":"100 mm","width":"70 mm","hole":"3.2 mm","across":"92 mm","along":"62 mm")";

electronics::Module board(const Work &work) { return electronics::module_of(work.model(), *core::attach::feature_of(work.model(), "reference_board-1")).value(); }

} // namespace

// R-ELEC-025 TC-1
TEST(reference_board, has_its_holes_and_ports_where_they_were_measured) {
    Work work;
    EXPECT_EQ("ok", work.run(commands::make("add_reference_board", "{" + BOARD + R"(,"ports":[{"name":"USB","edge":"left","distance":20,"width":12,"height":6,"above":1}]})")));
    const auto made = board(work);
    const auto &corner = made.outline.front();
    ASSERT_EQ(made.holes.size(), 4U);
    const std::array<std::array<double, 2>, 4> wanted{{{4, 4}, {96, 4}, {4, 66}, {96, 66}}};
    for (std::size_t i = 0; i < 4; ++i) {
        EXPECT_NEAR(made.holes[i].at.x - corner.x, wanted[i][0], 1e-6);
        EXPECT_NEAR(made.holes[i].at.y - corner.y, wanted[i][1], 1e-6);
        EXPECT_NEAR(made.holes[i].size, 3.2, 1e-6);
    }
    ASSERT_EQ(made.ports.size(), 1U);
    const auto &port = made.ports[0];
    EXPECT_NEAR(port.at.x - corner.x, 0, 1e-6);
    EXPECT_NEAR(port.at.y - corner.y, 20, 1e-6);
    EXPECT_NEAR(port.direction.x, -1, 1e-6); // it faces left
    EXPECT_NEAR(port.width, 12, 1e-6);
    EXPECT_NEAR(port.height, 6, 1e-6);
    EXPECT_NEAR(*port.up, 1.6 + 1 + 3, 1e-6);
    const auto size = work.measures("reference_board-1");
    EXPECT_NEAR(size.high.x - size.low.x, 100, 1e-3);
    EXPECT_NEAR(size.high.y - size.low.y, 70, 1e-3);
    EXPECT_NEAR(size.high.z - size.low.z, 1.6, 1e-3);
    EXPECT_NEAR(size.volume, (7000 - 4 * PI * 1.6 * 1.6) * 1.6, 1);
    EXPECT_TRUE(eval::model_imports::is_reference(*eval::body_in(eval::plan_of(work.model()), "reference_board-1")));
}

TEST(reference_board, refuses_a_hole_outside_the_board_and_names_it) {
    Work work;
    const auto refusal = work.run(commands::make("add_reference_board", R"({"length":"100 mm","width":"70 mm","hole":"3.2 mm","across":"99 mm","along":"62 mm"})"));
    EXPECT_EQ(refusal.find("Hole 1 is outside the board"), 0U) << refusal;
    EXPECT_TRUE(work.model().parts.empty());
}

TEST(reference_board, stands_beside_what_is_there_and_can_be_changed) {
    Work work;
    work.good(commands::part("Block"));
    work.good(commands::extrude("part-1", 50, 50, 10));
    EXPECT_EQ("ok", work.run(commands::make("add_reference_board", "{" + BOARD + "}")));
    EXPECT_GT(work.measures("reference_board-1").low.x, work.measures("extrude-1").high.x);
    EXPECT_EQ("ok", work.run(commands::make("edit_reference_board", R"({"feature":"reference_board-1","below":"0 mm"})"))); // no part below
    EXPECT_EQ("ok", work.run(commands::make("edit_reference_board", R"({"feature":"reference_board-1","holes":[{"x":4,"y":4,"diameter":3.2},{"x":60,"y":30,"diameter":2.2}]})")));
    ASSERT_EQ(board(work).holes.size(), 2U);
    EXPECT_NEAR(board(work).holes[1].size, 2.2, 1e-6);
}
