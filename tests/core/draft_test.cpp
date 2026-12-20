// Draft (R-FEAT-015), through the commands that a member's clicks become.
#include "core/kernel/kernel.h"
#include "core/naming/words.h"

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "pattern_work.h"

namespace {

using pattern_work::Work;

const std::string TOP_PATH = "extrude-1/region(line-1,line-2,line-3,line-4)/end";

std::string side(int line) { return R"({"feature":"extrude-1","path":"extrude-1/line-)" + std::to_string(line) + R"(/side"})"; }
std::string sides() { return side(1) + "," + side(2) + "," + side(3) + "," + side(4); }

// How wide the block is along x and along y at a height, through its middle.
std::vector<double> widths(const Work &work, double z) {
    const auto across = work.along("extrude-1", {-10, 15, z}, {1, 0, 0});
    const auto deep = work.along("extrude-1", {20, -10, z}, {0, 1, 0});
    if (across.size() != 2 || deep.size() != 2)
        return {};
    return {across[1] - across[0], deep[1] - deep[0]};
}

void about(const std::vector<double> &got, const std::vector<double> &wanted) {
    ASSERT_EQ(got.size(), wanted.size());
    for (std::size_t i = 0; i < got.size(); ++i)
        EXPECT_NEAR(got[i], wanted[i], 0.001) << i;
}

// R-FEAT-015 TC-1: a block, then the arrow turned.
TEST(draft, sides_lean_in_the_pull_direction_and_the_other_way_when_turned) {
    Work work;
    work.block(0, 0, 40, 30, "20");
    ASSERT_EQ(work.command("add_draft", R"({"part":"part-1","faces":[)" + sides() + R"(],"pull":)" + Work::face("extrude-1", "start") +
                                            R"(,"angle":2})"),
              "ok");
    EXPECT_EQ(work.error("extrude-1", "draft-1"), "");
    about(widths(work, 20 - 1e-5), {38.603, 28.603});
    about(widths(work, 1e-5), {40, 30});

    ASSERT_EQ(work.command("edit_draft", R"({"feature":"draft-1","flip":true})"), "ok");
    about(widths(work, 20 - 1e-5), {41.397, 31.397});
    about(widths(work, 1e-5), {40, 30});
}

// R-FEAT-015 TC-2: only the picked faces lean, names are kept, and a face that cannot lean is named.
TEST(draft, keeps_names_and_names_a_face_that_cannot_lean) {
    Work work;
    work.block(0, 0, 40, 30, "20");
    ASSERT_EQ(work.command("add_draft", R"({"part":"part-1","faces":[)" + side(1) + R"(],"pull":)" + Work::face("extrude-1", "start") +
                                            R"(,"angle":2})"),
              "ok");
    ASSERT_EQ(work.command("add_fillet", R"({"part":"part-1","groups":[{"letter":"A","edges":[{"feature":"extrude-1","path":"extrude-1/line-1/side+)" +
                                             TOP_PATH + R"("}]}],"sizeA":1})"),
              "ok");
    EXPECT_EQ(work.error("extrude-1", "draft-1"), "");
    EXPECT_EQ(work.error("extrude-1", "fillet-1"), "");
    EXPECT_TRUE(work.body("extrude-1").up_to_date);
    // The back, the ends and the bottom are where they were; the front leans in.
    const auto deep = work.along("extrude-1", {20, -10, 10}, {0, 1, 0});
    ASSERT_EQ(deep.size(), 2u);
    EXPECT_NEAR(deep[1], 40, 1e-6);
    EXPECT_GT(deep[0], 10.1);
    about(work.along("extrude-1", {-10, 15, 10}, {1, 0, 0}), {10, 50});

    ASSERT_EQ(work.command("edit_draft", R"({"feature":"draft-1","faces":[)" + side(1) + R"(,{"feature":"extrude-1","path":")" + TOP_PATH +
                                             R"("}]})"),
              "ok");
    const auto report = work.step("extrude-1", "draft-1");
    ASSERT_TRUE(report.failure);
    EXPECT_EQ(kernel::name(report.failure->error), std::string("cannot_draft"));
    EXPECT_NE(report.failure->reason.find(naming::words(kernel::Part::face, TOP_PATH)), std::string::npos) << report.failure->reason;
}

// Angles beyond what draft takes are refused.
TEST(draft, refuses_angles_outside_its_range) {
    Work work;
    work.block(0, 0, 40, 30, "20");
    const auto with = [&](const std::string &angle) {
        return work.command("add_draft", R"({"part":"part-1","faces":[)" + side(1) + R"(],"pull":)" + Work::face("extrude-1", "start") +
                                             R"(,"angle":)" + angle + "}");
    };
    EXPECT_NE(with("0"), "ok");
    EXPECT_NE(with("46"), "ok");
    EXPECT_EQ(with("45"), "ok");
}

} // namespace
