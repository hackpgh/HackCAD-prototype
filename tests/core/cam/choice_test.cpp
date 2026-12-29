// Which bit is recommended (R-CAM-006), what stands in for a missing one, and the bits of a job with their numbers (R-CAM-008).
#include "bit_work.h"
#include "core/schema.h"

#include <algorithm>
#include <cmath>
#include <variant>

using namespace cam_work;

namespace {

/** The slot of R-CAM-006 TC-1. */
const cam::Need SLOT{.type = "pocket", .narrowest = 0.75 * INCH, .corner = 0.125 * INCH, .depth = 0.375 * INCH};

json::Value needs(json::Object fields) { return {std::move(fields)}; }

core::Model reopened(const std::string &file) { return std::get<core::Model>(core::read(file)); }

/** A board with a job on it. */
struct Shop : Mill {
    Shop() { EXPECT_EQ(add_job(board("Top", {0, 0, 0}, {20, 14, 0.75})), ""); }
    /** Adds an operation; its ID. */
    std::string cut(const std::string &kind, json::Object more = {}) {
        more.emplace("setup", text(job().setups.front().id));
        more.emplace("type", text(kind));
        good("add_operation", std::move(more));
        return job().setups.front().operations.back().id;
    }
    json::Value view(json::Object args = {}) const { return shown({shapeoko()}, std::move(args)); }
    std::string state(std::size_t place = 0) const { return word(cam_work::list(cam_work::list(view(), "setups").front(), "operations").at(place), "state"); }
    json::Value choice(const std::string &operation, const std::vector<cam::Bit> &bits) const {
        return read("bit_choice", {json::Object{{"operation", text(operation)}, {"bits", {json_of(bits)}}, {"machine", cam::to_json(shapeoko())}}});
    }
    std::string numbers() const {
        std::string result;
        for (const auto &tool : job().tools)
            result += "T" + std::to_string(tool.number) + " " + tool.id + "; ";
        return result;
    }
};

/** The screws of R-CAM-008 TC-1: #10, whose flat head is 0.385 in wide. */
json::Value countersink_need() { return needs({{"hole", num(0.201 * INCH)}, {"head", num(0.385 * INCH)}, {"angle", num(82)}}); }

} // namespace

// trace: R-CAM-006.TC-1, C1, C2, C5
TEST(choice, the_largest_owned_bit_that_fits_is_recommended_with_the_limit_that_decided) {
    const auto bits = drawers();
    const auto best = cam::best_bit(bits, SLOT, {}, true, core::Units::inch_fractions);
    ASSERT_TRUE(best);
    EXPECT_EQ(best->bit->id, "quarter");
    EXPECT_EQ(best->bit->drawer, "B3");
    EXPECT_NE(best->reason.find("inside corners of 1/8 in radius"), std::string::npos) << best->reason;
    EXPECT_EQ(std::ranges::count(best->reason, '.'), 1) << best->reason; // one sentence
}

// trace: R-CAM-006.TC-2, C4
TEST(choice, thin_engraved_lines_get_the_sixty_degree_bit) {
    const auto bits = drawers();
    const auto best = cam::best_bit(bits, {.type = "engrave", .line = 0.508}, {}, true, core::Units::inch_fractions);
    ASSERT_TRUE(best);
    EXPECT_EQ(best->bit->id, "v60");
}

// trace: R-CAM-006.TC-3, C1, C6, C7
TEST(choice, a_pocket_that_no_bit_reaches_says_what_is_needed) {
    auto deep = SLOT;
    deep.depth = 30;
    const auto bits = drawers();
    EXPECT_FALSE(cam::best_bit(bits, deep, {}, true, core::Units::inch_fractions));
    EXPECT_EQ(cam::needed_text(deep, core::Units::mm), "No flat bit at most 6.35 mm wide that reaches at least 30 mm in the space library.");
    EXPECT_TRUE(cam::substitutes(bits, deep, core::Units::inch_fractions).empty());
}

// trace: R-CAM-006.C2, C3
TEST(choice, ties_go_by_flutes_the_job_and_the_drawer) {
    auto down = bit("down", "flat", 0.25, 1, "A1"), up = upcut("up", 0.25, 1, "A9"), other = upcut("other", 0.25, 1, "A5");
    down.flute = "downcut";
    const std::vector<cam::Bit> bits{down, up, other};
    const auto id = [&](cam::Need need, std::vector<std::string> used) { return cam::best_bit(bits, need, used, true, core::Units::inch_fractions)->bit->id; };
    EXPECT_EQ(id({.type = "pocket"}, {}), "other"); // the lower drawer
    EXPECT_EQ(id({.type = "pocket"}, {"up"}), "up"); // no change of bit
    EXPECT_EQ(id({.type = "contour", .sheet = true}, {}), "down");
}

// trace: R-CAM-008.TC-1, C1, C3, C4, C5
TEST(choice, a_ninety_degree_bit_stands_in_for_a_countersink_and_says_how_far_the_head_stands_out) {
    Shop shop;
    const auto operation = shop.cut("countersink", {{"need", countersink_need()}});
    EXPECT_EQ(shop.state(), "needs_bit");
    const auto choice = shop.choice(operation, drawers());
    EXPECT_EQ(choice.member("recommended"), nullptr);
    EXPECT_NE(word(choice, "needed").find("82\xC2\xB0 countersink"), std::string::npos);
    const auto &others = list(choice, "substitutes");
    ASSERT_EQ(others.size(), 1U); // the 60 degree bit would cut below the head
    EXPECT_EQ(word(*others.front().member("bit"), "id"), "v90");
    EXPECT_NEAR(*others.front().member("effect")->as<double>() / INCH, 0.0138, 0.0001);
    EXPECT_EQ(word(others.front(), "text"), "A 90\xC2\xB0 V-bit leaves the screw head about 0.01 in proud.");
    EXPECT_TRUE(*others.front().member("safe")->as<bool>());
}

// trace: R-CAM-008.TC-2, C3
TEST(choice, a_bit_that_would_cut_outside_the_shape_is_never_offered) {
    const cam::Need pocket{.type = "pocket", .narrowest = 5};
    const auto bits = drawers();
    const auto others = cam::substitutes(bits, pocket, core::Units::mm);
    ASSERT_EQ(others.size(), 1U);
    EXPECT_EQ(others.front().bit->id, "eighth");
    EXPECT_NE(cam::harm_of(bits.front(), pocket, core::Units::mm), std::nullopt);
}

// trace: R-CAM-008.C3, C5
TEST(choice, a_flat_bit_too_wide_for_the_corners_says_what_stays) {
    const std::vector<cam::Bit> bits{upcut("quarter", 0.25, 1, "B3")};
    const auto others = cam::substitutes(bits, {.type = "pocket", .narrowest = 20, .corner = 1}, core::Units::mm);
    ASSERT_EQ(others.size(), 1U);
    EXPECT_NEAR(others.front().effect, (3.175 - 1) * (std::sqrt(2) - 1), 1e-9);
    EXPECT_EQ(others.front().text, "It is too wide for the inside corners: about 0.90 mm of material stays in each.");
}

// trace: R-CAM-008.TC-3, C2, C6, C9, R-CAM-001.TC-5, C10
TEST(choice, a_missing_bit_stays_missing_until_somebody_takes_another) {
    Shop shop;
    const auto operation = shop.cut("countersink", {{"need", countersink_need()}});
    const auto &before = *shop.document().snapshot();
    const auto again = reopened(core::write(before));
    EXPECT_TRUE(again.jobs.front()->setups.front().operations.front().tool.empty());
    EXPECT_EQ(shop.state(), "needs_bit");

    const auto key = word(shop.view(), "key");
    shop.good("change_operation", {{"operation", text(operation)}, {"bit", cam::to_json(drawers()[3])}});
    EXPECT_EQ(shop.state(), "no_toolpath");
    EXPECT_EQ(word(shop.view({{"simulated", {json::Object{{"job-1", text(key)}}}}}), "simulation"), "out_of_date");
    // The job knows the bit without the library, also in the file.
    const auto kept = reopened(core::write(*shop.document().snapshot()));
    ASSERT_EQ(kept.jobs.front()->tools.size(), 1U);
    EXPECT_EQ(kept.jobs.front()->tools.front().bit->angle, 90);
    EXPECT_EQ(json::write(cam::to_json(*kept.jobs.front())), json::write(cam::to_json(shop.job())));
    EXPECT_EQ(schema::check(cam::to_json(shop.job()), *schema::definition("cam_job")).value_or(""), "");
}

// trace: R-CAM-008.C3
TEST(choice, a_bit_that_would_spoil_the_cut_is_a_problem_of_the_operation) {
    Shop shop;
    shop.cut("pocket", {{"need", needs({{"narrowest", num(5)}})}, {"bit", cam::to_json(drawers()[0])}});
    EXPECT_EQ(shop.state(), "problem");
}

// trace: R-CAM-008.TC-4, C6, C7, C8, C9
TEST(choice, numbers_stay_until_somebody_asks_for_new_ones) {
    Shop shop;
    std::vector<std::string> operations;
    for (const auto *id : {"a", "b", "c", "d", "e"})
        operations.push_back(shop.cut("pocket", {{"bit", cam::to_json(upcut(id, 0.25, 1, "B1"))}}));
    EXPECT_EQ(shop.numbers(), "T1 a; T2 b; T3 c; T4 d; T5 e; ");
    shop.good("delete_operation", {{"operation", text(operations[3])}});
    EXPECT_EQ(shop.numbers(), "T1 a; T2 b; T3 c; T5 e; ");
    EXPECT_EQ(word(shop.view(), "gap"), "Tool numbers skip from T3 to T5");

    const auto key = word(shop.view(), "key"), post = word(shop.view(), "postKey");
    shop.good("renumber_tools", {{"job", text("job-1")}});
    EXPECT_EQ(shop.numbers(), "T1 a; T2 b; T3 c; T4 e; ");
    const auto now = shop.view({{"simulated", {json::Object{{"job-1", text(key)}}}}, {"posted", {json::Object{{"job-1", text(post)}}}}});
    EXPECT_EQ(word(now, "gap"), "");
    EXPECT_EQ(word(now, "simulation"), "current"); // the cuts are the same
    EXPECT_EQ(word(now, "posted"), "out_of_date"); // the files name other numbers
    EXPECT_EQ(list(now, "tools").size(), 4U);
    EXPECT_NE(shop.refused("renumber_tools", {{"job", text("job-1")}}), ""); // nothing to change
    shop.undo();
    EXPECT_EQ(shop.numbers(), "T1 a; T2 b; T3 c; T5 e; ");
}

// trace: R-CAM-006.C6, R-MACH-004.C1
TEST(choice, a_drill_is_called_as_the_hole_tool_calls_it) {
    using enum core::Units;
    EXPECT_EQ(cam::drill_text(0.201 * INCH, inch_fractions), "#7 (0.201 in)");
    EXPECT_EQ(cam::drill_text(0.257 * INCH, inch_fractions), "F (0.257 in)");
    EXPECT_EQ(cam::drill_text(17.0 / 64 * INCH, inch_fractions), "17/64 (0.2656 in)");
    EXPECT_EQ(cam::drill_text(4.2, mm), "4.2 mm");
    EXPECT_EQ(cam::drill_text(5.1, mm), "5.1 mm"); // close to a #7, but not one
    EXPECT_EQ(cam::needed_text({.type = "drill", .hole = 0.201 * INCH}, inch_fractions), "No drill of #7 (0.201 in) in the space library.");
    EXPECT_EQ(cam::needed_text({.type = "tap", .hole = 0.25 * INCH}, inch_fractions), "No tap of 1/4 in in the space library.");
}

// trace: R-CAM-007.TC-7, C7, C16
TEST(choice, a_circuit_board_never_gets_the_numbers_of_the_stock_of_the_project) {
    Mill mill;
    mill.use("plywood-3-4");
    mill.good("add_layout", {{"type", text("milled")}, {"width", num(80)}, {"height", num(60)}});
    ASSERT_EQ(mill.add_job("board-1"), "");
    EXPECT_EQ(word(*mill.shown({shapeoko()}).member("material"), "id"), "circuit_board");
    for (const auto &bit : cam::starter_bits().bits)
        EXPECT_FALSE(bit.cutting.contains("circuit_board")) << bit.id;
}
