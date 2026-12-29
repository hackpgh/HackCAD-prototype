// The test fit (R-WOOD-011): gaps and overlaps between joined parts and between any two parts, and their repair.
#include "assembly_work.h"
#include "cabinet_work.h"
#include "timing.h"

#include <chrono>
#include <cstdio>
#include <string>

namespace {

using namespace assembly_work;
using params_fixtures::refusal;
using params_fixtures::run;

/** The end of the shelf at the right side comes 1/16 in short. */
void shorten(Bookshelf &shop, const std::string &shelf, const std::string &length = "23 15/16 in") {
    run(shop, command("edit_extrude", {{"feature", {shelf}}, {"distance", {length}}}));
}

std::string fix(const json::Value &place) { return command("fix_fit", {{"joint", *place.member("joint")}}); }

/** Holds undo and redo to the same document (A-DOC-1). */
std::string written(const core::Session &shop) { return core::write(*shop.document().snapshot()); }

// R-WOOD-011 TC-1: C1, C2, C3
TEST(test_fit, a_bookshelf_as_designed_fits) {
    const Bookshelf shop;
    EXPECT_EQ(said(places(shop)), "");
    EXPECT_EQ(number_of(look(shop, "test_fit"), "joints"), 6);
}

// R-WOOD-011 TC-1: C1, C3
TEST(test_fit, a_short_shelf_is_one_gap) {
    Bookshelf shop;
    shorten(shop, shop.shelves[1]);
    const auto found = places(shop);
    EXPECT_EQ(said(found), "gap 0.0625 Shelf 2 in Right side");
    ASSERT_EQ(found.size(), 1u);
    EXPECT_EQ(text_of(*found[0].member("size"), "text"), "1/16 in");
    EXPECT_NEAR((*found[0].member("at")->as<json::Array>())[0].as<double>()[0], 24.72 * INCH, 0.05 * INCH);
}

// R-WOOD-011 TC-1: C1, C3
TEST(test_fit, a_shelf_short_at_the_first_joint_is_one_gap_too) {
    Bookshelf shop;
    run(shop, command("edit_extrude", {{"feature", {shop.shelves[0]}}, {"offset", {std::string("1/16 in")}}, {"distance", {std::string("23 15/16 in")}}}));
    EXPECT_EQ(said(places(shop)), "gap 0.0625 Shelf in Left side"); // the joints behind it wait, and their parts still meet
}

// R-WOOD-011 TC-1: C2, C3
TEST(test_fit, a_shelf_moved_into_a_side_comes_first) {
    Bookshelf shop;
    run(shop, command("edit_extrude", {{"feature", {shop.shelves[2]}}, {"offset", {std::string("-1/8 in")}}}));
    EXPECT_EQ(said(places(shop)), "overlap 0.1250 Shelf 3 in Left side; gap 0.1250 Shelf 3 in Right side");
}

// trace: R-FAB-002.TC-2: C4
TEST(test_fit, a_ref_body_still_collides) {
    joint_work::Shop shop;
    const auto mill = shop.board("Mill", {0, 0, 0}, {17, 16, 15});
    const auto panel = shop.board("Panel", {16.75, 0, 0}, {0.75, 16, 15});
    run(shop, command("set_process", {{"bodies", {json::Array{{mill}}}}, {"process", {std::string("ref")}}}));
    run(shop, command("set_process", {{"bodies", {json::Array{{panel}}}}, {"process", {std::string("cut")}}}));
    EXPECT_EQ(said(places(shop)), "overlap 0.2500 Panel in Mill");
}

// R-WOOD-011: C2, C3 (parts without a joint between them)
TEST(test_fit, two_boards_without_a_joint_overlap) {
    joint_work::Shop shop;
    shop.board("Rail", {0, 0, 0}, {10, 1, 1});
    shop.board("Post", {4, 0.75, 0.5}, {1, 1, 10});
    shop.board("Beside", {0, 1, 0}, {3, 1, 1}); // touches the rail only
    const auto found = places(shop);
    EXPECT_EQ(said(found), "overlap 0.2500 Post in Rail");
    ASSERT_EQ(found.size(), 1u);
    EXPECT_EQ(found[0].member("joint"), nullptr);
    EXPECT_NE(text_of(found[0], "reason"), "");
}

// R-WOOD-011: C1 (what is less than 0.010 in is no gap, and what is more is, also where a joint still holds)
TEST(test_fit, a_hundredth_of_an_inch_is_the_limit) {
    joint_work::Shop shop;
    const auto leg = shop.board("Leg", {0, 0, 0}, {2.25, 2.25, 29});
    const auto rail = shop.board("Rail", {2.25, 0.5, 20}, {20, 0.75, 4}, {}, "right");
    run(shop, joint_work::Shop::join("tenon", leg, rail));
    EXPECT_EQ(said(places(shop)), "");
    run(shop, command("edit_extrude", {{"feature", {rail}}, {"offset", {std::string("0.009 in")}}}));
    EXPECT_EQ(said(places(shop)), "");
    run(shop, command("edit_extrude", {{"feature", {rail}}, {"offset", {std::string("0.012 in")}}}));
    EXPECT_EQ(said(places(shop)), "gap 0.0120 Rail in Leg");
}

// R-WOOD-011: C1, C2 (every kind of joint as it is made reports nothing)
TEST(test_fit, no_kind_of_joint_reports_itself) {
    for (const std::string kind : {"dado", "rabbet", "box", "tenon", "dowel", "pocket"}) {
        joint_work::Shop shop;
        const bool corner = kind == "rabbet" || kind == "box";
        const auto side = shop.board("Side", {0, 0, 0}, {kind == "tenon" ? 2.25 : 0.75, 8, 20});
        const auto shelf = shop.board("Shelf", {kind == "tenon" ? 2.25 : 0.75, 0, corner ? 0.0 : 10.0}, {20, 8, 0.75}, {}, "right");
        json::Object more;
        if (kind != "pocket")
            more.emplace("gap", json::Value{std::string("1/32 in")});
        run(shop, joint_work::Shop::join(kind, side, shelf, more));
        EXPECT_EQ(said(places(shop)), "") << kind;
    }
}

// R-WOOD-011: C1, C2 (a cabinet with drawers and bought slides as it is made; F-WOOD-8 AC3)
TEST(test_fit, a_cabinet_as_designed_fits) {
    cabinet_work::Workshop shop;
    run(shop, shop.cabinet("24 in", "22 in", "30 in"));
    run(shop, shop.drawers(3));
    EXPECT_EQ(said(places(shop)), "");
}

// R-WOOD-011 TC-2: C5
TEST(test_fit, the_repair_makes_the_shelf_longer_in_one_step) {
    Bookshelf shop("23 15/16 in + 1/16 in");
    shorten(shop, shop.shelves[1]);
    const auto before = written(shop);
    const auto found = places(shop);
    ASSERT_EQ(found.size(), 1u);
    EXPECT_TRUE(*found[0].member("fix")->as<bool>());
    run(shop, fix(found[0]));
    EXPECT_EQ(said(places(shop)), "");
    EXPECT_NEAR(shop.size(shop.shelves[1])[0], 24.5, 1e-4); // with 1/4 in in each dado
    const auto after = written(shop);
    ASSERT_TRUE(shop.undo());
    EXPECT_EQ(written(shop), before);
    ASSERT_TRUE(shop.redo());
    EXPECT_EQ(written(shop), after);
}

// R-WOOD-011: C5 (the end where the board starts, and an overlap)
TEST(test_fit, the_repair_works_at_the_other_end_and_for_an_overlap) {
    Bookshelf shop;
    run(shop, command("edit_extrude", {{"feature", {shop.shelves[1]}}, {"offset", {std::string("-1/8 in")}}}));
    for (int left = 2; left > 0; --left) {
        const auto found = places(shop);
        ASSERT_EQ(found.size(), static_cast<std::size_t>(left)) << said(found);
        run(shop, fix(found[0]));
    }
    EXPECT_EQ(said(places(shop)), "");
    EXPECT_NEAR(shop.size(shop.shelves[1])[0], 24.5, 1e-4);
}

/** Two sides and a shelf drawn from above, so that no size of its steps says how long it is; the right side then moves 1/16 in away. */
struct FromAbove : joint_work::Shop {
    std::string shelf;
    explicit FromAbove(const std::vector<std::string> &rules = {}) {
        const auto left = board("Left", {0, 0, 0}, {0.75, 8, 20}), right = board("Right", {20.75, 0, 0}, {0.75, 8, 20}, {}, "right");
        shelf = board("Shelf", {0.75, 0, 10}, {20, 8, 0.75});
        for (const auto &rule : rules)
            run(*this, rule);
        for (const auto &side : {left, right})
            run(*this, join("dado", side, shelf));
        run(*this, command("edit_extrude", {{"feature", {right}}, {"offset", {std::string("1/16 in")}}}));
    }

    /** The newest step of a type in the part of the shelf, and whether it comes before the joints. */
    bool has(const char *type) const {
        for (const auto &step : document().snapshot()->parts[2]->features) {
            if (step->type == "joint")
                return false;
            if (step->type == type)
                return true;
        }
        return false;
    }
};

// R-WOOD-011: C5 (the length is a dimension of the drawing)
TEST(test_fit, the_repair_changes_a_dimension_of_the_drawing) {
    std::vector<std::string> rules;
    const auto rule = [&](const std::string &more) { rules.push_back(commands::make("add_rule", R"({"feature":"sketch-3","type":)" + more + "}")); };
    for (int i = 1; i <= 4; ++i) {
        const auto line = R"({"entity":"line-)" + std::to_string(i) + R"(")", next = R"({"entity":"line-)" + std::to_string(i % 4 + 1) + R"(")";
        rule(R"("coincident","items":[)" + line + R"(,"at":"end"},)" + next + R"(,"at":"start"}])");
        rule((i % 2 == 1 ? R"("horizontal","items":[)" : R"("vertical","items":[)") + line + "}]");
    }
    rule(R"("lock","items":[{"entity":"line-1","at":"start"}])");
    rule(R"("length","items":[{"entity":"line-1"}],"value":508)");
    FromAbove shop(rules);
    const auto found = places(shop);
    ASSERT_EQ(said(found), "gap 0.0625 Shelf in Right");
    run(shop, fix(found[0]));
    EXPECT_EQ(said(places(shop)), "");
    EXPECT_FALSE(shop.has("push_pull"));
    EXPECT_NEAR(shop.size(shop.shelf)[0], 20.5625, 1e-4);
}

// R-WOOD-011: C5 (nobody typed the length)
TEST(test_fit, the_repair_pulls_the_end_of_a_drawing_without_sizes) {
    FromAbove shop;
    const auto found = places(shop);
    ASSERT_EQ(said(found), "gap 0.0625 Shelf in Right");
    run(shop, fix(found[0]));
    EXPECT_EQ(said(places(shop)), "");
    EXPECT_TRUE(shop.has("push_pull"));
    EXPECT_NEAR(shop.size(shop.shelf)[0], 20.5625, 1e-4);
}

// R-WOOD-011 TC-2: C5
TEST(test_fit, a_length_from_a_parameter_is_not_changed) {
    Bookshelf shop("shelf_l");
    run(shop, params_fixtures::edit(params_fixtures::id_of(shop.document(), "shelf_l"), "23 15/16 in"));
    const auto found = places(shop);
    ASSERT_EQ(said(found), "gap 0.0625 Shelf 2 in Right side");
    const auto before = written(shop);
    EXPECT_NE(refusal(shop, fix(found[0])).find("shelf_l"), std::string::npos) << refusal(shop, fix(found[0]));
    EXPECT_EQ(written(shop), before);
}

// R-WOOD-011: C2 (a reference counts), C5 (its size does not change)
TEST(test_fit, a_reference_in_a_part_is_an_overlap) {
    joint_work::Shop shop;
    shop.board("Rail", {0, 0, 0}, {10, 1, 1});
    const auto post = shop.board("Post", {4, 0.75, 0.5}, {1, 1, 10});
    run(shop, command("set_process", {{"bodies", {json::Array{{post}}}}, {"process", {std::string("ref")}}}));
    EXPECT_EQ(said(places(shop)), "overlap 0.2500 Post in Rail");
}

// R-WOOD-011: C5 (the cabinet sets the sizes of its panels)
TEST(test_fit, a_panel_of_a_cabinet_is_changed_there) {
    cabinet_work::Workshop shop;
    run(shop, shop.cabinet("24 in", "22 in", "30 in"));
    const auto side = text_of(shop.part("left"), "body");
    const auto base = shop.board("Base", {-2, -30, -1}, {30, 60, 1});
    run(shop, command("add_joint", {{"kind", {std::string("dado")}}, {"first", {base}}, {"second", {side}}}));
    ASSERT_EQ(said(places(shop)), "");
    run(shop, command("edit_extrude", {{"feature", {base}}, {"distance", {std::string("15/16 in")}}}));
    const auto found = places(shop);
    ASSERT_EQ(said(found), "gap 0.0625 Left side in Base");
    EXPECT_NE(refusal(shop, fix(found[0])).find("cabinet"), std::string::npos) << refusal(shop, fix(found[0]));
}

/** A cabinet project of 50 parts and 60 joints: ten cases of two sides, a top and a bottom, and shelves. */
struct FiftyParts : joint_work::Shop {
    std::string last;
    int joints = 0;

    FiftyParts() {
        for (int i = 0; i < 10; ++i) {
            const double x = 40.0 * i;
            const auto number = std::to_string(i + 1);
            const auto left = board("Left " + number, {x, 0, 0}, {0.75, 22, 30});
            const auto right = board("Right " + number, {x + 24.75, 0, 0}, {0.75, 22, 30});
            for (int k = 0; k < 3; ++k) {
                last = board("Shelf " + number + " " + std::to_string(k), {x + 0.75, 0, 2.0 + 12 * k}, {24, 22, 0.75}, {}, "right");
                for (const auto &side : {left, right}) {
                    run(*this, join("dado", side, last, {{"gap", {std::string("1/32 in")}}}));
                    ++joints;
                }
            }
        }
    }
};

// R-WOOD-011 TC-3: C4 (that the window asks by itself is held by shell.viewport_test_fit_test)
TEST(test_fit, fifty_parts_are_checked_within_two_seconds) {
    FiftyParts shop;
    ASSERT_EQ(shop.boards, 50);
    ASSERT_EQ(shop.joints, 60);
    int sixtyfourths = 23;
    const double seconds = timing::best_within(2.0, [&] {
        run(shop, command("edit_joint", {{"feature", {std::string("joint-60")}}, {"depth", {std::to_string(++sixtyfourths) + "/64 in"}}}));
        const auto from = std::chrono::steady_clock::now();
        const auto found = places(shop);
        const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - from).count();
        EXPECT_EQ(said(found), "");
        return took;
    });
    std::printf("[ measured ] test fit of 50 parts and 60 joints after a change: %.3f s\n", seconds);
    if (timing::SLOW_BUILD.empty() && !timing::SIMULATOR && !timing::WEBASSEMBLY) {
        const double slower = timing::slower();
        EXPECT_LE(seconds, 2.0 * slower);
    }
}

} // namespace
