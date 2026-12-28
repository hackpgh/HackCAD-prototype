// An inlay as a step: the pocket in a panel and the insert beside it (R-WOOD-015).
#include "core/artwork/artwork.h"
#include "core/attach/attachment.h"
#include "core/eval/model_inlay.h"
#include "core/eval/preview.h"
#include "core/inlay/inlay.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/measure.h"
#include "core/print/process.h"
#include "core/stock/cut_list.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "core/pattern_work.h"

namespace {

constexpr double INCH = 25.4, PI = std::numbers::pi;

std::string stock(const std::string &material, double thickness) {
    return R"({"id":"thin-)" + material + R"(","name":")" + material + R"( thin","values":{"thickness":)" + pattern_work::number(thickness) +
           R"(,"width":152.4,"length":609.6},"form":"board","material":")" + material + R"("})";
}

/** The points of a polygon as entities of a sketch, and the region they enclose. */
struct Drawn {
    std::string entities, region;
};
Drawn polygon(const std::vector<kernel::Point2> &points) {
    Drawn drawn;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const auto &from = points[i], &to = points[(i + 1) % points.size()];
        const auto id = "line-" + std::to_string(i + 1);
        const auto at = [](const kernel::Point2 &p) { return "[" + pattern_work::number(p.x) + "," + pattern_work::number(p.y) + "]"; };
        drawn.entities += (i ? "," : "") + (R"({"id":")" + id) + R"(","kind":"line","start":)" + at(from) + R"(,"end":)" + at(to) + "}";
        drawn.region += (i ? "+" : "") + id;
    }
    return drawn;
}
std::vector<kernel::Point2> star(double across) {
    std::vector<kernel::Point2> points;
    for (int i = 0; i < 8; ++i) {
        const double r = (i % 2 ? 0.33 : 1) * across / 2, angle = PI * i / 4;
        points.push_back({100 + r * std::cos(angle), 100 + r * std::sin(angle)});
    }
    return points;
}

/** A panel of 200 x 200 mm, 3/4 in thick, with a shape drawn on its top. */
struct Bench : pattern_work::Work {
    std::string panel = block(0, 0, 200, 200, "19.05");

    void draw(const std::vector<kernel::Point2> &points) {
        const auto drawn = polygon(points);
        good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":19.05},"entities":[)" + drawn.entities + R"(],"constraints":[]})"));
        ++sketches;
    }
    std::string add(const std::string &more = "", const std::string &wood = stock("Maple", 3.175)) {
        return command("add_inlay", R"({"face":)" + face(panel) + R"(,"source":"sketch","sketch":"sketch-2","regions":[")" + region("sketch-2") +
                                        R"("],"stock":)" + wood + more + "}");
    }
    std::string edit(const std::string &more) { return command("edit_inlay", R"({"feature":"inlay-1",)" + more + "}"); }

    /** The lines of a body that lie at a height, but for those of the panel's own outline. */
    std::vector<std::vector<kernel::Vec3>> lines(const std::string &id, double z) const {
        const auto mesh = kernel::tessellate(body(id).solid->shape, 0.0005, 1);
        std::vector<std::vector<kernel::Vec3>> all;
        for (const auto &edge : mesh->edges)
            if (std::ranges::all_of(edge.points, [&](const auto &p) { return std::abs(p.z - z) < 1e-6 && p.x > 1 && p.x < 199 && p.y > 1 && p.y < 199; }))
                all.push_back(edge.points);
        return all;
    }
    /** The least and the most distance of the insert's outline from the pocket's, at the floor. */
    std::pair<double, double> gaps(double floor) const {
        double least = 1e9, most = 0;
        const auto pocket = lines(panel, floor);
        for (const auto &line : lines("inlay-1", floor))
            for (const auto &p : line) {
                double away = 1e9;
                for (const auto &other : pocket)
                    for (std::size_t i = 1; i < other.size(); ++i) {
                        const auto &a = other[i - 1], &b = other[i];
                        const double dx = b.x - a.x, dy = b.y - a.y, t = std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / (dx * dx + dy * dy), 0.0, 1.0);
                        away = std::min(away, std::hypot(p.x - a.x - t * dx, p.y - a.y - t * dy));
                    }
                least = std::min(least, away);
                most = std::max(most, away);
            }
        return {least, most};
    }
    /** The radius of the smallest round edge at a height. */
    double smallest(const std::string &id) const {
        double least = 1e9;
        const auto &shape = body(id).solid->shape;
        const auto count = measures(id).edges;
        for (int i = 1; i <= count; ++i)
            if (const auto size = kernel::size_of(shape, kernel::Part::edge, static_cast<std::uint32_t>(i)); size && size->radius)
                least = std::min(least, *size->radius);
        return least;
    }
    std::string failure(const std::string &id) const {
        const auto step = this->step(panel, id);
        return step.failure ? step.failure->reason : "state " + std::to_string(int(step.state)) + step.waits_for + step.because + step.check;
    }
    eval::Ghost ghost() {
        const auto plan = eval::preview_plan(model(), "inlay-1");
        const auto results = eval::evaluate(plan->plan, {.cache = cache, .steps = true});
        return eval::ghost_of(*results, *plan);
    }
};

// trace: R-WOOD-015.TC-1
TEST(Inlay, a_star_gives_a_pocket_and_an_insert) {
    Bench bench;
    bench.draw(star(6 * INCH));
    ASSERT_EQ(bench.add(R"(,"bit":3.175,"fit":"standard")"), "ok");
    const double floor = 19.05 - 3.175;
    const auto step = bench.step(bench.panel, "inlay-1");
    ASSERT_FALSE(step.failure) << step.failure->reason;
    EXPECT_EQ(step.check, "");
    EXPECT_EQ(bench.along(bench.panel, {100, 100, 100}, {0, 0, -1}).front(), 100 - floor);
    EXPECT_NEAR(bench.smallest(bench.panel), INCH / 16, 0.001);
    const auto [least, most] = bench.gaps(floor);
    EXPECT_NEAR(least, 0.127, 0.0127);
    EXPECT_NEAR(most, 0.127, 0.0127);
    const auto insert = bench.body("inlay-1");
    EXPECT_EQ(insert.name, "Insert, maple");
    EXPECT_EQ(insert.material, "Maple");
    EXPECT_EQ(insert.solid->unnamed, 0);
    const auto box = *kernel::bounding_box(insert.solid->shape);
    EXPECT_NEAR(box.high.z - box.low.z, 3.175, 1e-6);
    EXPECT_NEAR(box.low.z, floor, 1e-6);
    const auto plan = eval::plan_of(bench.model());
    EXPECT_EQ(core::print::process_of(bench.model(), plan, *eval::body_in(plan, "inlay-1")), "cnc");
    EXPECT_EQ(eval::body_in(plan, bench.panel)->steps.back().references.at("operation"), "pocket");
    const auto marks = json::parse(bench.ghost().about);
    ASSERT_TRUE(marks);
    EXPECT_EQ(marks->member("inlay")->member("corners")->as<json::Array>()->size(), 8U); // four tips and four notches
    // One step in the history: undoing it takes both away.
    EXPECT_TRUE(bench.document.undo());
    EXPECT_EQ(eval::body_in(eval::plan_of(bench.model()), "inlay-1"), nullptr);
}

/** Two squares joined by a neck. */
std::vector<kernel::Point2> necked(double wide) {
    const double h = wide / 2;
    return {{40, 70}, {80, 70}, {80, 100 - h}, {120, 100 - h}, {120, 70}, {160, 70}, {160, 130}, {120, 130}, {120, 100 + h}, {80, 100 + h}, {80, 130}, {40, 130}};
}

// trace: R-WOOD-015.TC-2
TEST(Inlay, the_largest_bit_that_reaches_everything_is_chosen) {
    const auto bit = [](Bench &bench) { return *json::parse(bench.ghost().about)->member("inlay")->member("bit")->as<double>(); };
    Bench ring;
    std::vector<kernel::Point2> segment; // 1 in wide, of straight pieces
    for (int i = 0; i <= 12; ++i)
        segment.push_back({100 + 70 * std::cos(i * 0.1), 100 + 70 * std::sin(i * 0.1)});
    for (int i = 12; i >= 0; --i)
        segment.push_back({100 + (70 - INCH) * std::cos(i * 0.1), 100 + (70 - INCH) * std::sin(i * 0.1)});
    ring.draw(segment);
    ASSERT_EQ(ring.add(), "ok");
    EXPECT_EQ(bit(ring), 6.35);
    Bench neck;
    neck.draw(necked(INCH * 3 / 32));
    ASSERT_EQ(neck.add(), "ok");
    EXPECT_EQ(bit(neck), 1.5875);
    EXPECT_EQ(neck.step(neck.panel, "inlay-1").check, "");
    ASSERT_EQ(neck.edit(R"("bit":3.175)"), "ok");
    EXPECT_EQ(neck.step(neck.panel, "inlay-1").check, "A 1/8 in bit can't reach here.");
    const auto marks = json::parse(neck.ghost().about);
    const auto &missed = *marks->member("inlay")->member("missed")->as<json::Array>();
    ASSERT_FALSE(missed.empty());
    for (const auto &line : missed)
        for (const auto &point : *line.as<json::Array>())
            EXPECT_NEAR(*(*point.as<json::Array>())[0].as<double>(), 100, 22); // the neck, not the squares
    ASSERT_EQ(neck.edit(R"("clear":["bit"])"), "ok");
    EXPECT_EQ(bit(neck), 1.5875);
}

// trace: R-WOOD-015.TC-3
TEST(Inlay, both_parts_follow_the_shape_and_the_fit) {
    Bench bench;
    bench.draw(star(6 * INCH));
    ASSERT_EQ(bench.add(R"(,"bit":3.175)"), "ok");
    const auto before = bench.measures("inlay-1").volume;
    const auto from = star(6 * INCH), to = star(5 * INCH);
    const auto at = [](const kernel::Point2 &p) { return "[" + pattern_work::number(p.x) + "," + pattern_work::number(p.y) + "]"; };
    for (std::size_t i = 0; i < from.size(); ++i)
        for (const auto &[line, end] : {std::pair{i + 1, "start"}, std::pair{(i + from.size() - 1) % from.size() + 1, "end"}})
            ASSERT_EQ(bench.command("drag_sketch", R"({"feature":"sketch-2","entity":"line-)" + std::to_string(line) + R"(","at":")" + end + R"(","to":)" + at(to[i]) + "}"), "ok");
    ASSERT_EQ(bench.edit(R"("fit":"loose")"), "ok");
    const auto [least, most] = bench.gaps(19.05 - 3.175);
    EXPECT_NEAR(least, 0.254, 0.001);
    EXPECT_NEAR(most, 0.254, 0.001);
    EXPECT_LT(bench.measures("inlay-1").volume, 0.75 * before);
    ASSERT_EQ(bench.edit(R"("gap":0.1)"), "ok");
    EXPECT_NEAR(bench.gaps(19.05 - 3.175).second, 0.1, 0.001);
    ASSERT_EQ(bench.edit(R"("fit":"tight")"), "ok"); // takes the place of the number
    EXPECT_NEAR(bench.gaps(19.05 - 3.175).second, 0.0508, 0.001);
}

TEST(Inlay, says_why_it_cannot_be_made) {
    Bench bench;
    bench.draw(star(6 * INCH));
    EXPECT_EQ(bench.add(R"(,"depth":6)"), "Maple thin is thinner than the pocket is deep.");
    ASSERT_EQ(bench.add(R"(,"depth":19.05)", stock("Oak", 25.4)), "ok");
    EXPECT_EQ(bench.failure("inlay-1"), "This goes through the part.");
    ASSERT_EQ(bench.edit(R"("depth":3,"bit":60)"), "ok");
    EXPECT_EQ(bench.failure("inlay-1"), "A 2.362 in bit does not fit into this shape.");
}

TEST(Inlay, takes_its_shape_from_a_drawing) {
    Bench bench;
    const auto file = [](const std::string &path) {
        const auto read = core::artwork::read_drawing("a.svg", R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 96 96"><path fill="none" stroke="black" d=")" + path + R"("/></svg>)");
        return core::artwork::kept_text(std::get<core::artwork::Drawing>(read));
    };
    const auto add = [&](const std::string &path) {
        json::Object args{{"face", *json::parse(bench.face(bench.panel))}, {"source", {std::string("drawing")}}, {"file", {std::string("a.svg")}},
                          {"drawing", {file(path)}}, {"width", {50.0}}, {"stock", *json::parse(stock("Maple", 3.175))}};
        return bench.command("add_inlay", json::write(json::Value{args}));
    };
    ASSERT_EQ(add("M0,0H50V50H0Z"), "ok");
    const auto box = *kernel::bounding_box(bench.body("inlay-1").solid->shape);
    EXPECT_NEAR(box.high.x - box.low.x, 50 - 0.254, 1e-6);
    EXPECT_NEAR((box.high.x + box.low.x) / 2, 100, 1e-6);
    // Opened again, the panel gives everything but the outlines (R-HIST-013).
    json::Object again{{"face", *json::parse(bench.face(bench.panel))}, {"source", {std::string("drawing")}}, {"file", {std::string("a.svg")}}, {"width", {60.0}},
                       {"depth", {3.0}}, {"fit", {std::string("tight")}}, {"stock", *json::parse(stock("Maple", 3.175))}};
    ASSERT_EQ(bench.command("replace_step", json::write(json::Value{json::Object{{"feature", {std::string("inlay-1")}}, {"type", {std::string("inlay")}}, {"settings", {again}}}})), "ok");
    const auto wider = *kernel::bounding_box(bench.body("inlay-1").solid->shape);
    EXPECT_NEAR(wider.high.x - wider.low.x, 60 - 2 * 0.0508, 1e-6);
    ASSERT_EQ(add("M0,0H50V50H0V5"), "ok");
    EXPECT_EQ(bench.failure("inlay-2"), "The shape is not closed.");
}


// The insert is cut by a router, so that the cut list names it but does not count it, until a member says that it is sawn.
TEST(Inlay, the_cut_list_has_the_insert_only_when_it_is_sawn) {
    Bench bench;
    bench.draw(star(6 * INCH));
    ASSERT_EQ(bench.add(), "ok");
    ASSERT_EQ(bench.command("set_process", R"({"bodies":[")" + bench.panel + R"("],"process":"cut"})"), "ok");
    const auto before = stock::pieces_of(bench.model());
    EXPECT_EQ(before.all.size(), 1U); // the panel
    ASSERT_EQ(before.other.size(), 1U);
    ASSERT_EQ(bench.command("set_process", R"({"bodies":["inlay-1"],"process":"cut"})"), "ok");
    const auto after = stock::pieces_of(bench.model());
    EXPECT_TRUE(after.other.empty());
    ASSERT_EQ(after.all.size(), 2U);
    ASSERT_TRUE(after.all.back().stock);
    EXPECT_EQ(after.all.back().stock->name, "Maple thin");
    EXPECT_NEAR(after.all.back().size.thickness, 3.175, 1e-6);
}

} // namespace
