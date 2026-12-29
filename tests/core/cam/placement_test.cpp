// The blank around a part and the work zero on it (R-CAM-002, R-CAM-003).
#include "cam_work.h"

using namespace cam_work;

namespace {

json::Object asked(const std::string &body, const cam::Machine &machine, json::Object more = {}) {
    more.insert_or_assign("machine", cam::to_json(machine));
    more.insert_or_assign("body", text(body));
    return more;
}

json::Value item(const std::string &stock, double x, double y) {
    return {json::Object{{"kind", text("item")}, {"item", cut_list_work::sheet(stock)}, {"alongX", {x * INCH}}, {"alongY", {y * INCH}}}};
}

/** A point of the model as a setup tells it to the machine, in whole micrometres. */
std::array<long, 3> told(const cam::Box &blank, const cam::Zero &zero, const kernel::Vec3 &point, const char *flip = "none") {
    const auto at = cam::frame_of(blank, zero, flip).in_machine(point);
    return {std::lround(at.x * 1000), std::lround(at.y * 1000), std::lround(at.z * 1000)};
}

} // namespace

// trace: R-CAM-002.TC-1, C1, C2
TEST(blank, the_usual_margin_in_inches_makes_21_by_15) {
    Mill mill;
    const auto top = mill.board("Top", {0, 0, 0}, {20, 14, 0.75});
    ASSERT_EQ(mill.add_job(top, wide()), "");
    EXPECT_DOUBLE_EQ(mill.job().blank.margin, 12.7);
    const auto size = cam::place(*mill.document().snapshot(), top, mill.job().blank).blank->size();
    EXPECT_NEAR(size.x, 533.4, 1e-6);
    EXPECT_NEAR(size.y, 381.0, 1e-6);
    EXPECT_NEAR(size.z, 19.05, 1e-6);
    const auto job = mill.shown({wide()});
    EXPECT_EQ(word(job, "size"), "21 × 15 in");
    EXPECT_EQ(word(job, "thickness"), "3/4 in");
    EXPECT_EQ(word(job, "fit"), "fits");
    EXPECT_DOUBLE_EQ(cam::usual_margin(core::Units::mm), 10);
}

// trace: R-CAM-002.TC-2, C5, C6
TEST(blank, one_that_is_too_large_is_refused_with_both_sizes) {
    Mill mill;
    const auto large = mill.board("Large", {0, 0, 0}, {40, 15, 0.75}), turned = mill.board("Turned", {0, 0, 0}, {16, 32, 0.75});
    EXPECT_EQ(mill.add_job(large, wide(), {{"blank", margin(0)}}), "The blank is 40 × 15 in. The Shapeoko 3 XL can move 33 × 17 in.");
    EXPECT_EQ(mill.add_job(turned, wide(), {{"blank", margin(0)}}), "The blank is 16 × 32 in. The Shapeoko 3 XL can move 33 × 17 in.");
    EXPECT_TRUE(mill.document().snapshot()->jobs.empty());
}

// trace: R-CAM-002.TC-3, C1, C3, C4
TEST(blank, a_negative_margin_and_a_piece_that_is_too_small_are_refused) {
    Mill mill;
    const auto top = mill.board("Top", {0, 0, 0}, {20, 14, 0.75});
    EXPECT_EQ(mill.add_job(top, wide(), {{"blank", margin(-1)}}), "The stock margin cannot be negative.");
    const auto thin = mill.board("Thin", {0, 0, 0}, {20, 14, 0.5});
    EXPECT_EQ(mill.add_job(thin, wide(), {{"blank", item("plywood-3-4", 19, 15)}}), "The part does not fit into the blank. Missing: 1 in along X (left to right).");
}

// trace: R-CAM-002.C1, C4
TEST(blank, a_piece_of_a_stock_and_another_body_can_be_the_blank) {
    Mill mill;
    const auto top = mill.board("Top", {0, 0, 0}, {20, 14, 0.5}), slab = mill.board("Slab", {-1, -1, 0}, {22, 14.5, 1});
    const auto piece = cam::place(*mill.document().snapshot(), top, cam::blank_of(item("plywood-3-4", 24, 16)));
    EXPECT_EQ(piece.problem, "");
    EXPECT_NEAR(piece.blank->low.x, -2 * INCH, 1e-6);
    EXPECT_NEAR(piece.blank->size().y, 16 * INCH, 1e-6);
    EXPECT_GT(piece.blank->size().z, 0.5 * INCH);
    const auto by_body = cam::place(*mill.document().snapshot(), top, {.kind = "body", .body = slab});
    EXPECT_EQ(by_body.problem, "The part does not fit into the blank. Missing: 1/2 in at the back.");
    EXPECT_EQ(cam::place(*mill.document().snapshot(), top, {.kind = "body", .body = top}).problem, "Choose another body as the blank.");
}

// trace: R-CAM-002.C5, C7, C8, R-CAM-002.TC-4
TEST(blank, the_plan_says_before_the_job_is_made_whether_it_fits) {
    Mill mill;
    const auto top = mill.board("Top", {0, 0, 0}, {20, 14, 0.75}), large = mill.board("Large", {0, 0, 0}, {40, 15, 0.75});
    const auto good = mill.read("job_plan", {asked(top, shapeoko())});
    EXPECT_EQ(word(good, "size") + ", " + word(good, "travel") + ", " + word(good, "fit") + word(good, "problem"), "21 × 15 in, 32 × 16 in, fits");
    EXPECT_EQ(list(good, "bodies").size(), 2U);
    const auto bad = mill.read("job_plan", {asked(large, shapeoko(), {{"blank", margin(0)}})});
    EXPECT_EQ(word(bad, "problem"), "The blank is 40 × 15 in. The Shapeoko 3 XL can move 32 × 16 in.");
    const auto almost = mill.read("job_plan", {asked(top, shapeoko(), {{"blank", margin(INCH)}})}); // 16 in on 406 mm
    EXPECT_EQ(word(almost, "problem"), "The blank is 22 × 16 in. The Shapeoko 3 XL can move 31.969 × 15.984 in.");
    auto unknown = shapeoko();
    unknown.travel = {};
    const auto open = mill.read("job_plan", {asked(large, unknown)});
    EXPECT_EQ(word(open, "fit") + word(open, "problem") + word(open, "travel"), "unknown");
    EXPECT_EQ(mill.add_job(large, unknown), "");
    EXPECT_EQ(word(mill.shown({unknown}), "line"), "Shapeoko 3 XL · 41 × 16 in · not ready: travel missing");
}

// trace: R-CAM-003.TC-1, C1, C2, C3
TEST(zero, the_hole_in_the_middle_is_told_from_the_zero) {
    const cam::Box blank{.low = {7, -3, 2}, .high = {107, 57, 22}};
    const kernel::Vec3 above{57, 27, 22}, below{57, 27, 2};
    using Told = std::array<long, 3>;
    EXPECT_EQ(told(blank, {}, above), (Told{50000, 30000, 0}));
    EXPECT_EQ(told(blank, {}, below), (Told{50000, 30000, -20000}));
    EXPECT_EQ(told(blank, {.place = "center"}, above), (Told{0, 0, 0}));
    EXPECT_EQ(told(blank, {.place = "center"}, below), (Told{0, 0, -20000}));
    EXPECT_EQ(told(blank, {.top = false}, above), (Told{50000, 30000, 20000}));
    EXPECT_EQ(told(blank, {.top = false}, below), (Told{50000, 30000, 0}));
    EXPECT_EQ(told(blank, {.at = kernel::Vec3{10, 0, 20}}, above), (Told{40000, 30000, 0}));
    // Turned over around X, what lay in front lies at the back; the front left corner is read on the blank as it lies then.
    EXPECT_EQ(told(blank, {}, below, "x"), (Told{50000, 30000, 0}));
    EXPECT_EQ(told(blank, {}, {17, -3, 2}, "x"), (Told{10000, 60000, 0}));
    EXPECT_EQ(told(blank, {}, {17, -3, 2}, "y"), (Told{90000, 0, 0}));
}

// trace: R-CAM-003.TC-2, C6
TEST(zero, another_zero_makes_the_simulation_out_of_date) {
    Mill mill;
    ASSERT_EQ(mill.add_job(mill.board("Top", {0, 0, 0}, {20, 14, 0.75})), "");
    const auto key = word(mill.shown({shapeoko()}), "key");
    const json::Object simulated{{"simulated", {json::Object{{"job-1", text(key)}}}}};
    EXPECT_EQ(word(mill.shown({shapeoko()}, simulated), "simulation"), "current");
    mill.good("change_job", {{"job", text("job-1")}, {"name", text("Router top")}}); // a name cuts nothing
    EXPECT_EQ(word(mill.shown({shapeoko()}, simulated), "simulation"), "current");
    mill.good("change_job", {{"job", text("job-1")}, {"zero", zero("top", "center")}});
    EXPECT_EQ(word(mill.shown({shapeoko()}, simulated), "simulation"), "out_of_date");
    EXPECT_EQ(word(mill.shown({shapeoko()}), "simulation"), "none");
}

// trace: R-CAM-003.C1
TEST(zero, a_picked_point_has_to_be_on_the_blank) {
    Mill mill;
    const auto top = mill.board("Top", {0, 0, 0}, {20, 14, 0.75});
    const auto at = [](double x, double y, double z) { return json::Object{{"zero", {json::Object{{"at", {json::Object{{"x", {x}}, {"y", {y}}, {"z", {z}}}}}}}}}; };
    EXPECT_EQ(mill.add_job(top, shapeoko(), at(100, 100, 5)), "The picked zero is not on the blank any more. Choose the zero again.");
    EXPECT_EQ(mill.add_job(top, shapeoko(), at(100, 100, 19.05)), "");
}

// trace: R-CAM-002.C2, R-ELEC-008.C2
TEST(blank, a_circuit_board_is_a_part_like_any_other) {
    Mill mill;
    mill.good("add_layout", {{"type", text("milled")}, {"width", num(80)}, {"height", num(60)}});
    ASSERT_EQ(mill.add_job("board-1", shapeoko(), {{"blank", margin(10)}}), "");
    const auto placed = cam::place(*mill.document().snapshot(), "board-1", mill.job().blank);
    ASSERT_TRUE(placed.blank.has_value()) << placed.problem;
    const auto size = placed.blank->size();
    EXPECT_NEAR(size.x, 100, 1e-6);
    EXPECT_NEAR(size.y, 80, 1e-6);
    EXPECT_NEAR(size.z, 1.6, 1e-6);
    const auto before = mill.shown({shapeoko()});
    EXPECT_EQ(word(before, "fit"), "fits");
    mill.good("set_board", {{"layout", text("layout-1")}, {"corner", num(5)}}); // the blank stays, the outline does not
    EXPECT_EQ(word(mill.shown({shapeoko()}), "size"), word(before, "size"));
    EXPECT_NE(word(mill.shown({shapeoko()}), "key"), word(before, "key"));
}
