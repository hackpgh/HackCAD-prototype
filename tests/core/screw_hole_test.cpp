// The screw sizes of the Hole tool: threads with their tap drills (R-MACH-004), clearance holes and heads (R-MACH-005).
#include "core/features/hole_sizes.h"
#include "core/json.h"
#include "core/kernel/thread.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "drawing_parts.h"
#include "drawing_work.h"
#include "hole_parts.h"
#include "hole_work.h"
#include "sheet_work.h"

using namespace holes;
using commands::make;
using features::hole_size;

namespace {

constexpr double INCH = 25.4;
constexpr const char *MIDDLE = R"("positions":[{"x":40,"y":20}])";

/** What a step of the block has as one of its values. */
double value_of(const Work &work, const std::string &step, const char *name) {
    for (const auto &body : eval::plan_of(work.model()).bodies)
        for (const auto &one : body.steps)
            if (one.id == step)
                return one.values.contains(name) ? one.values.at(name) : -1;
    return -1;
}

std::string edit(Work &work, const std::string &settings, const std::string &feature = "hole-1") {
    return work.run(make("edit_hole", R"({"feature":")" + feature + "\"," + settings + "}"));
}

/** The angle of a countersink at (40, 20) in degrees and how wide it is at the face, from two points on its cone. */
struct Cone {
    double angle = 0, wide = 0;
};
Cone sink_of(const Work &work, double height, double inner, double outer) {
    const double at_inner = *work.material(40 + inner, 20, height), at_outer = *work.material(40 + outer, 20, height);
    const double slope = (outer - inner) / (at_inner - at_outer);
    return {2 * std::atan(slope) * 180 / PI, 2 * (outer + at_outer * slope)};
}

} // namespace

// R-MACH-004 C1, TC-1: the table has the pitch and the tap drill of the standards.
TEST(screw_hole, threads_and_tap_drills) {
    struct Row {
        const char *id;
        double pitch, drill;
    };
    for (const auto &[id, pitch, drill] : {Row{"M3", 0.5, 2.5}, Row{"M4", 0.7, 3.3}, Row{"M5", 0.8, 4.2}, Row{"M6", 1, 5}, Row{"M8", 1.25, 6.8}}) {
        ASSERT_TRUE(hole_size(id)) << id;
        EXPECT_DOUBLE_EQ(hole_size(id)->pitch, pitch) << id;
        EXPECT_DOUBLE_EQ(hole_size(id)->tap_drill, drill) << id;
    }
    struct InchRow {
        const char *id;
        double threads, drill;
        const char *name;
    };
    for (const auto &[id, threads, drill, name] :
         {InchRow{"#10", 24, 0.1495, "#25"}, InchRow{"1/4", 20, 0.201, "#7"}, InchRow{"1/4-28", 28, 0.213, "#3"}, InchRow{"3/8", 16, 0.3125, "5/16"}}) {
        ASSERT_TRUE(hole_size(id)) << id;
        EXPECT_NEAR(INCH / hole_size(id)->pitch, threads, 1e-9) << id;
        EXPECT_NEAR(hole_size(id)->tap_drill, drill * INCH, 1e-9) << id;
        EXPECT_EQ(hole_size(id)->tap.name, name) << id;
    }
    std::map<std::string, int> count;
    for (const auto &size : features::hole_sizes())
        ++count[size.insert ? "insert" : size.series];
    EXPECT_EQ(count["metric"], 9);
    EXPECT_EQ(count["unc"], 8);
    EXPECT_EQ(count["unf"], 8);
    EXPECT_EQ(hole_size("#10-32")->label, "#10-32");
    EXPECT_EQ(hole_size("#10")->label, "#10-24");
    EXPECT_EQ(hole_size("M5")->label, "M5 \u00D7 0.8");
    EXPECT_EQ(features::thread_name(*hole_size("1/4-28")), "1/4-28 UNF");
    EXPECT_EQ(features::thread_name(*hole_size("1/4")), "1/4-20 UNC");
    for (const auto &size : features::hole_sizes()) // 20 threads per inch keep their zero
        if (size.inch && !size.insert)
            EXPECT_EQ(size.label + (size.series == "unc" ? " UNC" : " UNF"), features::thread_name(size));
}

// R-MACH-004 C1, R-MACH-005 C1, C2: every row hangs together, whichever table it is from, and names its sources.
TEST(screw_hole, every_size_hangs_together) {
    const std::map<std::string, double> drills{{"#43", 0.089}, {"#42", 0.0935}, {"#36", 0.1065}, {"#33", 0.113}, {"#29", 0.136}, {"#25", 0.1495}, {"#21", 0.159},
                                               {"#7", 0.201}, {"#3", 0.213}, {"F", 0.257}, {"I", 0.272}, {"Q", 0.332}, {"#31", 0.12}, {"#30", 0.1285}, {"#27", 0.144},
                                               {"#23", 0.154}, {"#18", 0.1695}, {"#13", 0.185}, {"#15", 0.18}, {"#9", 0.196}, {"#5", 0.2055}, {"#2", 0.221}, {"B", 0.238}};
    const auto named = [&](const features::Drill &drill) { // a number, a letter or a fraction
        const auto slash = drill.name.find('/');
        const double size = slash == std::string::npos ? drills.at(drill.name) : std::stod(drill.name.substr(0, slash)) / std::stod(drill.name.substr(slash + 1));
        EXPECT_NEAR(drill.diameter, size * INCH, 1e-9) << drill.name;
    };
    for (const auto &size : features::hole_sizes()) {
        if (size.insert)
            continue;
        SCOPED_TRACE(size.id);
        EXPECT_FALSE(features::refused_drill(size, size.tap_drill)) << "the tap drill is between the minor and the major diameter";
        const double left = features::thread_percent(size, size.tap_drill);
        EXPECT_GT(left, 65);
        EXPECT_LT(left, 82);
        EXPECT_GT(size.close.diameter, size.nominal);
        EXPECT_GT(size.normal.diameter, size.close.diameter);
        EXPECT_GT(size.loose.diameter, size.normal.diameter);
        EXPECT_GT(size.socket_head, size.normal.diameter);
        EXPECT_GT(size.head, size.socket_head) << "the head goes into its counterbore";
        EXPECT_NEAR(size.head_depth, size.nominal, 1e-9) << "a socket head is as high as its screw is thick";
        EXPECT_GT(size.flat_head, size.loose.diameter);
        EXPECT_EQ(size.sink_angle, size.inch ? 82 : 90);
        for (const auto &from : {size.sources.thread, size.sources.tap_drill, size.sources.clearance, size.sources.head, size.sources.flat_head})
            EXPECT_FALSE(from.empty());
        if (size.inch)
            for (const auto &drill : {size.tap, size.close, size.normal, size.loose})
                named(drill);
    }
}

// R-MACH-004 C2, TC-1: the drill for a thread goes three pitches deeper in a blind hole.
TEST(screw_hole, drilled_three_pitches_deeper) {
    struct Row {
        const char *size;
        double thread, drilled;
    };
    for (const auto &[size, thread, drilled] : {Row{"M3", 10, 11.5}, Row{"M5", 10, 12.4}, Row{"1/4", 12.7, 0.65 * INCH}}) {
        SCOPED_TRACE(size);
        Work work(80, 40, 30);
        ASSERT_EQ(work.hole(R"("kind":"tapped","size":")" + std::string(size) + R"(","depth":)" + std::to_string(thread) + "," + MIDDLE), "ok");
        const double radius = hole_size(size)->tap_drill / 2;
        EXPECT_NEAR(*work.material(40, 20, 30) - cone(radius, 118), drilled, 1e-6);
        EXPECT_NEAR(value_of(work, "hole-1", "depth"), thread, 1e-9) << "the thread keeps its own depth";
    }
}

// R-MACH-004 C4, C5, TC-2: a new thread resizes every hole of the feature; a drill of the member's own stays only when the thread takes it.
TEST(screw_hole, another_thread) {
    Work work(80, 40, 20);
    ASSERT_EQ(work.hole(R"("kind":"tapped","size":"M5","depth":8,"positions":[{"x":10,"y":10},{"x":30,"y":10},{"x":50,"y":10},{"x":70,"y":10}])"), "ok");
    ASSERT_EQ(work.hole(R"("kind":"tapped","size":"M5","depth":8,"diameter":4.3,"positions":[{"x":40,"y":30}])"), "ok");
    EXPECT_NEAR(value_of(work, "hole-2", "diameter"), 4.3, 1e-9);
    EXPECT_FALSE(work.material(42.1, 30, 20) == 0) << "drilled 4.3 across";
    ASSERT_EQ(edit(work, R"("size":"M6")"), "ok");
    for (int i = 1; i <= 4; ++i)
        EXPECT_NEAR(*work.face("hole-1/point-" + std::to_string(i) + "/bore")->radius, 2.5, 1e-6);
    EXPECT_EQ(edit(work, R"("size":"M6")", "hole-2"), "The drill for M6\u00D71 is between 4.917 and 6 mm, not 4.3.");
    EXPECT_NEAR(value_of(work, "hole-2", "diameter"), 4.3, 1e-9) << "still M5 with its own drill";
    EXPECT_NEAR(value_of(work, "hole-2", "drilled"), 10.4, 1e-9);
    ASSERT_EQ(edit(work, R"("size":"#10")", "hole-2"), "ok") << "#10-24 takes a drill of 4.3 mm";
    EXPECT_NEAR(value_of(work, "hole-2", "diameter"), 4.3, 1e-9);
    ASSERT_EQ(edit(work, R"("kind":"simple","size":"M5")", "hole-2"), "ok");
    EXPECT_NEAR(value_of(work, "hole-2", "diameter"), 5.5, 1e-9) << "a drill for a thread is no clearance hole";
}

// R-MACH-004 C4: a drill of the member's own is refused when the thread cannot be cut, also when a parameter moves it later.
TEST(screw_hole, own_drill) {
    Work work(80, 40, 20);
    work.good(make("add_parameter", R"({"name":"drill","kind":"length","formula":"4.4 mm"})"));
    const auto own = [&](const std::string &drill) { return work.hole(R"("kind":"tapped","size":"M5","depth":8,"diameter":)" + drill + "," + MIDDLE); };
    EXPECT_EQ(own("4.0"), "The drill for M5\u00D70.8 is between 4.134 and 5 mm, not 4.");
    EXPECT_EQ(own("5"), "The drill for M5\u00D70.8 is between 4.134 and 5 mm, not 5.");
    ASSERT_EQ(own("\"drill\""), "ok");
    EXPECT_NEAR(value_of(work, "hole-1", "diameter"), 4.4, 1e-9);
    const auto &drill = work.model().parameters.front();
    ASSERT_EQ(work.run(make("edit_parameter", R"({"parameter":")" + drill->id + R"(","formula":"5.2 mm"})")), "ok");
    const auto made = work.body();
    ASSERT_TRUE(made.steps.back().failure);
    EXPECT_EQ(made.steps.back().failure->reason, "The drill for M5\u00D70.8 is between 4.134 and 5 mm, not 5.2.");
}

// R-MACH-004 C6: a drill that comes out, or almost does, is marked although the thread itself would fit.
TEST(screw_hole, drill_comes_out) {
    const auto check = [](double height, const char *settings) {
        Work work(80, 40, height);
        EXPECT_EQ(work.hole(std::string(settings) + "," + MIDDLE), "ok");
        return work.body().steps.back().check;
    };
    const char *const M5 = R"("kind":"tapped","size":"M5","depth":10)"; // 12.4 and a point of 1.26
    EXPECT_EQ(check(12, M5), "The drill comes out the other side.");
    EXPECT_EQ(check(13.5, M5), "The drill comes out the other side.") << "with its point";
    EXPECT_EQ(check(14.5, M5), "The drill leaves less than 1 mm below it.");
    EXPECT_EQ(check(14.7, M5), "");
    EXPECT_EQ(check(12, R"("kind":"tapped","size":"M5","through":true)"), "");
}

// R-MACH-005 C1, C5, TC-1: how close a clearance hole is.
TEST(screw_hole, clearance) {
    struct Row {
        const char *id;
        double close, normal, loose;
    };
    for (const auto &[id, close, normal, loose] :
         {Row{"M3", 3.2, 3.4, 3.6}, Row{"M4", 4.3, 4.5, 4.8}, Row{"M5", 5.3, 5.5, 5.8}, Row{"M6", 6.4, 6.6, 7}, Row{"M8", 8.4, 9, 10}}) {
        EXPECT_DOUBLE_EQ(features::clearance_of(*hole_size(id), "close"), close) << id;
        EXPECT_DOUBLE_EQ(features::clearance_of(*hole_size(id), "normal"), normal) << id;
        EXPECT_DOUBLE_EQ(features::clearance_of(*hole_size(id), "loose"), loose) << id;
    }
    Work work(80, 40, 20);
    ASSERT_EQ(work.hole(R"("kind":"simple","size":"M5","through":true,)" + std::string(MIDDLE)), "ok");
    EXPECT_NEAR(*work.face("hole-1/point-1/bore")->radius, 2.75, 1e-6) << "normal when nothing is chosen";
    ASSERT_EQ(edit(work, R"("size":"M6")"), "ok");
    EXPECT_NEAR(*work.face("hole-1/point-1/bore")->radius, 3.3, 1e-6);
    ASSERT_EQ(edit(work, R"("closeness":"loose")"), "ok");
    EXPECT_NEAR(*work.face("hole-1/point-1/bore")->radius, 3.5, 1e-6);
    ASSERT_EQ(edit(work, R"("kind":"tapped")"), "ok");
    EXPECT_NEAR(*work.face("hole-1/point-1/bore")->radius, 2.5, 1e-6) << "a thread knows no closeness";
}

// R-MACH-005 C4, TC-2: the cones of flat heads, inch and metric.
TEST(screw_hole, flat_heads) {
    Work inch(80, 40, 0.75 * INCH), metric(80, 40, 0.75 * INCH);
    ASSERT_EQ(inch.hole(R"("kind":"countersink","size":"#10","through":true,)" + std::string(MIDDLE)), "ok");
    ASSERT_EQ(metric.hole(R"("kind":"countersink","size":"M5","through":true,)" + std::string(MIDDLE)), "ok");
    const auto of_inch = sink_of(inch, 0.75 * INCH, 3.5, 4.5), of_metric = sink_of(metric, 0.75 * INCH, 3.5, 4.5);
    EXPECT_NEAR(of_inch.angle, 82, 0.01);
    EXPECT_NEAR(of_inch.wide, hole_size("#10")->flat_head, 1e-3);
    EXPECT_NEAR(of_metric.angle, 90, 0.01);
    EXPECT_NEAR(of_metric.wide, hole_size("M5")->flat_head, 1e-3);
}

// R-MACH-005 C3, C6, C7, TC-3: a counterbore as deep as the head is high, a width of the member's own, and too little material.
TEST(screw_hole, counterbore) {
    const std::string settings = R"("kind":"counterbore","size":"M6","through":true,)" + std::string(MIDDLE);
    Work work(80, 40, 20);
    ASSERT_EQ(work.hole(settings), "ok");
    EXPECT_NEAR(*work.material(45.4, 20, 20), 6, 1e-6);
    EXPECT_NEAR(*work.material(45.6, 20, 20), 0, 1e-6) << "11 across";
    ASSERT_EQ(edit(work, R"("head":12)"), "ok");
    EXPECT_NEAR(*work.material(45.9, 20, 20), 6, 1e-6) << "12 across";
    ASSERT_EQ(edit(work, R"("size":"M5")"), "ok");
    EXPECT_NEAR(value_of(work, "hole-1", "head"), 10, 1e-9) << "another screw brings its own sizes";

    Work thin(80, 40, 6.5);
    ASSERT_EQ(thin.hole(settings), "ok");
    const auto made = thin.body();
    ASSERT_TRUE(made.steps.back().failure);
    EXPECT_EQ(made.steps.back().failure->reason,
              "The recess for the head goes 6.0 mm deep and the part is 6.5 mm thick here: at least 1 mm must stay below the head.");
    ASSERT_EQ(edit(thin, R"("headDepth":5.5)"), "ok");
    EXPECT_TRUE(thin.body().up_to_date) << "1 mm is left";
}

// R-MACH-004 C8, TC-4: the hole table and the callout name the thread and its own depth, not that of the drill.
TEST(screw_hole, on_a_drawing) {
    using namespace drawings;
    Sheet work(plate({hole("tapped", R"("M5")", R"("depth":10)", {{20, 20}}), hole("tapped", R"("1/4")", THROUGH, {{60, 20}})}, 100, 60, 20), 1,
               view_at("top", 100, 120), "A3");
    ASSERT_EQ(work.run(make("add_hole_table", R"({"sheet":"sheet-1","view":"top"})")), "ok");
    std::vector<std::string> rows;
    const auto read = sheet(work.model(), "sheet-1");
    const auto tables = array(read, "holeTables");
    for (const auto &row : array(tables.front(), "rows"))
        rows.push_back(text(row, "size") + " " + text(row, "depth"));
    EXPECT_EQ(rows, (std::vector<std::string>{"M5\u00D70.8 10", "1/4-20 UNC THRU"}));
}
