// Parts on a board that take their place from openings in the case, and openings that follow a part (R-ELEC-029).
#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "core/electronics/cutouts.h"
#include "core/electronics/placed.h"
#include "core/model.h"
#include "../board_work.h"
#include "../drawing_parts.h"
#include "insert_work.h"

namespace {

using namespace insert_work;
using board_work::list, board_work::number, board_work::text;

// A board 220 x 88 with its lower face on z = 0, and a flat case 240 x 108 above it, from z = 8 to 10.
struct Cased : board_work::Drawn {
    std::string part_id;

    explicit Cased(bool with_case = true) : Drawn(R"("width":220,"height":88)") {
        if (!with_case)
            return;
        good(commands::part("Front"));
        part_id = model().parts.back()->id;
        extrude(box(0, 0, 240, 108), R"("plane":"top","offset":8)", R"("distance":2)");
    }
    std::string last() const { return model().parts.back()->features.back()->id; }
    static std::string box(double x, double y, double wide, double deep) {
        const std::vector<std::pair<double, double>> corners{{x - wide / 2, y - deep / 2}, {x + wide / 2, y - deep / 2}, {x + wide / 2, y + deep / 2}, {x - wide / 2, y + deep / 2}};
        std::string lines;
        for (std::size_t i = 0; i < 4; ++i)
            lines += std::string(i ? "," : "") + R"({"id":"line-)" + std::to_string(i + 1) + R"(","kind":"line","start":)" + drawings::at(corners[i].first, corners[i].second) + R"(,"end":)" +
                     drawings::at(corners[(i + 1) % 4].first, corners[(i + 1) % 4].second) + "}";
        return lines;
    }
    static std::string ring(double x, double y, double radius) { return R"({"id":"circle-1","kind":"circle","center":)" + drawings::at(x, y) + R"(,"radius":)" + std::to_string(radius) + "}"; }
    // Draws in a sketch of its own and extrudes that; the step has the name `extrude-N`.
    std::string extrude(const std::string &drawn, const std::string &attachment, const std::string &more) {
        good(commands::make("add_sketch", R"({"part":")" + part_id + R"(","attachment":{)" + attachment + R"(},"entities":[)" + drawn + R"(],"constraints":[]})"));
        const auto region = drawn.find("circle") != std::string::npos ? "circle-1" : "line-1+line-2+line-3+line-4";
        good(commands::make("add_extrude", R"({"part":")" + part_id + R"(","sketch":")" + last() + R"(","regions":[")" + region + R"("],)" + more + "}"));
        return last();
    }
    std::string cut(const std::string &drawn, const std::string &attachment = R"("plane":"top","offset":6)") {
        return extrude(drawn, attachment, R"("distance":10,"operation":"cut","body":"extrude-1")");
    }
    Value opening(const std::string &step, const std::string &more = "") const {
        for (const auto &one : list(view("board_case", more), "openings"))
            if (text(one, "step") == step)
                return one;
        throw std::runtime_error("no opening of " + step);
    }
    std::string picked(const std::string &part, const std::string &step) const { return R"("part":")" + part + R"(","opening":)" + json::write(*opening(step).member("opening")); }
    std::string place(const std::string &part, const std::string &step) { return on("place_from_case", picked(part, step)); }
    std::string reverse(const std::string &part) { return on("reverse_case_link", R"("part":")" + part + "\""); }
    bool behind() const { return *view_of("case_upkeep").member("behind")->as<bool>(); }
    Value view_of(const std::string &name) const {
        for (const auto &[known, read] : core::apart_views())
            if (known == name)
                return read(model(), *json::parse("{}"), {});
        throw std::runtime_error("no view " + name);
    }
    void settle() {
        good(commands::make("settle_case_links", "{}"));
        EXPECT_FALSE(behind());
    }
    void shift(const std::string &sketch, double x, double offset = 6) {
        good(commands::make("attach_sketch", R"({"feature":")" + sketch + R"(","attachment":{"plane":"top","offset":)" + std::to_string(offset) + R"(,"shift":[)" + std::to_string(x) + ",0]}}"));
    }
    kernel::Point2 spot(const std::string &part) const {
        const auto found = std::ranges::find(layout().placements, part, &core::electronics::Placement::part);
        return found->spot->at;
    }
    // The middle of the outline of a part, or of the picture of a display that is not turned (R-ELEC-038).
    kernel::Point2 middle(const std::string &part) const {
        const auto placed = core::electronics::placed_part(model(), *std::ranges::find(layout().placements, part, &core::electronics::Placement::part));
        const auto [left, right] = std::ranges::minmax(placed->outline, {}, &kernel::Point2::x);
        const auto [low, high] = std::ranges::minmax(placed->outline, {}, &kernel::Point2::y);
        const auto &picture = placed->library->electronic->picture;
        return {(left.x + right.x) / 2 + (picture ? picture->right : 0), (low.y + high.y) / 2 + (picture ? picture->up : 0)};
    }
    Value link(const std::string &part) const {
        for (const auto &one : list(view("board_case"), "links"))
            if (text(one, "part") == part)
                return one;
        throw std::runtime_error("no link of " + part);
    }
};

const std::string SCREEN = "display-panel-5-inch-800x480"; // the middle of its picture is 2.14 mm above that of its outline

void expect_at(kernel::Point2 is, double x, double y) {
    EXPECT_NEAR(is.x, x, 0.001);
    EXPECT_NEAR(is.y, y, 0.001);
}

} // namespace

// R-ELEC-029 TC-1
TEST(case_links, a_part_and_an_opening_follow_each_other_in_either_direction) {
    Cased work;
    const auto window = work.cut(Cased::box(4, 2, 110, 66));
    const auto hole = work.cut(Cased::ring(-80, 20, 6));
    work.part(SCREEN, 0, 0);
    work.part("tactile-button", 60, 0);
    const auto screen = work.layout().placements[0].part, button = work.layout().placements[1].part;

    ASSERT_EQ(work.place(screen, window), "ok");
    expect_at(work.middle(screen), 4, 2);
    EXPECT_EQ(text(work.link(screen), "drive"), "case");
    EXPECT_FALSE(work.behind());

    work.shift("sketch-2", 5);
    EXPECT_TRUE(work.behind());
    work.settle();
    expect_at(work.middle(screen), 9, 2);

    EXPECT_NE(work.on("place_on_board", R"("part":")" + screen + R"(","x":20,"y":0)"), "ok") << "the opening has it";
    ASSERT_EQ(work.reverse(screen), "ok");
    EXPECT_EQ(text(work.link(screen), "drive"), "part");
    const auto was = work.spot(screen);
    work.put("place_on_board", R"("part":")" + screen + R"(","x":)" + std::to_string(was.x + 3) + R"(,"y":)" + std::to_string(was.y));
    work.settle();
    const auto moved = work.opening(window);
    EXPECT_NEAR(number(moved, "x"), 12, 0.001);
    EXPECT_NEAR(number(moved, "y"), 2, 0.001);
    EXPECT_NEAR(number(moved, "width"), 110, 0.001);

    ASSERT_EQ(work.place(button, hole), "ok");
    expect_at(work.spot(button), -80, 20);

    // Both are kept in the file, and the follow-up is one undo step with the change.
    work.shift("sketch-3", -4);
    work.settle();
    expect_at(work.spot(button), -84, 20);
    ASSERT_TRUE(work.document.undo());
    expect_at(work.spot(button), -80, 20);
}

TEST(case_links, a_lost_opening_leaves_the_part_where_it_is) {
    Cased work;
    const auto window = work.cut(Cased::box(4, 2, 110, 66));
    work.part(SCREEN, 0, 0);
    const auto screen = work.layout().placements[0].part;
    ASSERT_EQ(work.place(screen, window), "ok");
    work.good(commands::make("delete_feature", R"({"feature":")" + window + "\"}"));
    work.settle();
    EXPECT_EQ(text(work.link(screen), "state"), "lost");
    expect_at(work.middle(screen), 4, 2);
    work.put("drop_case_link", R"("part":")" + screen + "\"");
    EXPECT_TRUE(list(work.view("board_case"), "links").empty());
    work.put("place_on_board", R"("part":")" + screen + R"(","x":20,"y":0)");
}

// R-ELEC-029 TC-2
TEST(case_links, a_part_and_an_opening_cannot_depend_on_each_other) {
    Cased work;
    const auto first = work.cut(Cased::box(0, 0, 70, 34));
    work.part(SCREEN, 0, 0);
    const auto screen = work.layout().placements[0].part;
    ASSERT_EQ(work.place(screen, first), "ok");
    ASSERT_EQ(work.reverse(screen), "ok");
    // The second window is drawn on the top of the case, whose middle moves with the first one.
    const auto second = work.cut(Cased::box(85, 0, 20, 20), R"("face":{"feature":"extrude-1","path":")" + insert_work::REGION + R"(/end"})");
    work.good(commands::make("edit_extrude", R"({"feature":")" + second + R"(","reverse":true})"));
    EXPECT_NEAR(number(work.opening(second), "width"), 20, 0.001);
    const auto before = work.model();
    const auto refused = work.place(screen, second);
    EXPECT_EQ(refused.rfind("drive_cycle", 0), 0U) << refused;
    EXPECT_NE(refused.find(screen), std::string::npos) << refused;
    EXPECT_NE(refused.find("Extrude 3"), std::string::npos) << refused;
    EXPECT_TRUE(work.model().parts == before.parts && work.model().layouts == before.layouts);

    // Another part may take its place there, and a window in a sketch on a plane of its own depends on nothing.
    work.part("tactile-button", 60, 0);
    EXPECT_EQ(work.place(work.layout().placements[1].part, second), "ok");
    const auto third = work.cut(Cased::box(-85, 0, 20, 20));
    EXPECT_EQ(work.place(screen, third), "ok");
}

// R-ELEC-029 C8
TEST(case_links, an_opening_in_a_side_wall_is_not_offered) {
    Cased work;
    const auto hole = work.cut(Cased::box(4, 2, 60, 30));
    const auto side = work.cut(Cased::ring(0, 9, 0.5), R"("plane":"right","offset":115)");
    EXPECT_GT(number(work.opening(hole), "width"), 59);
    for (const auto &one : list(work.view("board_case"), "openings"))
        EXPECT_NE(text(one, "step"), side);
}

// What cannot follow a part is refused with what to do instead.
TEST(case_links, an_opening_follows_a_part_only_when_it_has_a_sketch_of_its_own) {
    Cased work;
    const auto pair = Cased::box(-60, 0, 20, 20);
    auto both = pair + "," + Cased::ring(-20, 0, 5);
    work.good(commands::make("add_sketch", R"({"part":")" + work.part_id + R"(","attachment":{"plane":"top","offset":6},"entities":[)" + both + R"(],"constraints":[]})"));
    work.good(commands::make("add_extrude", R"({"part":")" + work.part_id + R"(","sketch":"sketch-2","regions":["line-1+line-2+line-3+line-4"],"distance":10,"operation":"cut","body":"extrude-1"})"));
    work.part("tactile-button", 60, 0);
    const auto button = work.layout().placements[0].part;
    ASSERT_EQ(work.place(button, "extrude-2"), "ok");
    const auto why = work.reverse(button);
    EXPECT_NE(why.find("Draw the opening in a sketch of its own"), std::string::npos) << why;
    EXPECT_EQ(text(work.link(button), "drive"), "case");

    // An opening that Cutout made for a part follows it already.
    work.part("tactile-button", 90, 20);
    const auto other = work.layout().placements[1].part;
    work.good(commands::make("add_board_cutouts", R"({"part":")" + work.part_id + R"(","body":"extrude-1","board":"board-1","from":"controls","caps":[{"controls":[")" + other +
                                                      R"("],"shape":"round","size":9}],"off":[")" + button + R"("]})"));
    const auto refused = work.place(other, "board_cutouts-1");
    EXPECT_EQ(refused.rfind("drive_cycle", 0), 0U) << refused;
    EXPECT_EQ(work.place(button, "board_cutouts-1"), "ok") << "one part can sit where the opening for another is";
    EXPECT_EQ(work.reverse(button).rfind("drive_cycle", 0), 0U);
}

// R-ELEC-029 C1
TEST(case_links, the_outline_of_the_case_is_seen_from_above_and_has_a_stand_in) {
    const auto box = [](const Value &answer) {
        double left = 1e9, right = -1e9, low = 1e9, high = -1e9;
        for (const auto &line : list(answer, "outline"))
            for (const auto &at : *line.as<json::Array>()) {
                const double x = *(*at.as<json::Array>())[0].as<double>(), y = *(*at.as<json::Array>())[1].as<double>();
                left = std::min(left, x), right = std::max(right, x), low = std::min(low, y), high = std::max(high, y);
            }
        return std::pair{right - left, high - low};
    };
    const Cased bare(false);
    const auto stand_in = bare.view("board_case");
    EXPECT_EQ(text(stand_in, "from"), "stand_in");
    EXPECT_NEAR(box(stand_in).first, 240, 0.01);
    EXPECT_NEAR(box(stand_in).second, 108, 0.01);

    Cased work;
    const auto own = work.view("board_case");
    EXPECT_EQ(text(own, "from"), "case");
    EXPECT_NEAR(box(own).first, 240, 0.01);
    EXPECT_NEAR(box(own).second, 108, 0.01);
}
