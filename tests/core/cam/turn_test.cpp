// How the blank is turned over: the words, the picture, the places and the paths have to mean the same turn (R-CAM-017 C1, R-CAM-018).
#include "core/cam/turn.h"
#include "core/cam/turn_view.h"
#include "random_shapes.h"
#include "one_cut.h"
#include "setups.h"
#include "table_job.h"
#include "turned_work.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using namespace cam_work;
using turned_work::Pose;
using turned_work::Vec;

namespace {

Vec vec(const json::Value &point) { return {*point.member("x")->as<double>(), *point.member("y")->as<double>(), *point.member("z")->as<double>()}; }

/** Half a turn of a point around a line, as the moving picture makes it. */
Vec spun(Vec point, Vec from, Vec to) {
    double length = 0, along = 0;
    for (std::size_t i = 0; i < 3; ++i) {
        length += (to[i] - from[i]) * (to[i] - from[i]);
        along += (point[i] - from[i]) * (to[i] - from[i]);
    }
    Vec result{};
    for (std::size_t i = 0; i < 3; ++i)
        result[i] = 2 * (from[i] + (to[i] - from[i]) * along / length) - point[i];
    return result;
}

} // namespace

// trace: R-CAM-017.C1, R-CAM-018.C1, R-CAM-018.C4, R-CAM-018.C5
TEST(turn, words_picture_places_and_cuts_describe_the_same_turn) {
    random_shapes::Source random(94);
    int turns = 0;
    const Mill nothing;
    for (int round = 0; round < 6; ++round)
        for (const auto &before : turned_work::FLIPS)
            for (const auto &after : turned_work::FLIPS)
                for (const auto &place : turned_work::PLACES)
                    for (const bool on_top : {true, false}) {
                        SCOPED_TRACE(before + " to " + after + ", zero " + place + (on_top ? " top" : " underside"));
                        cam::Box blank{{random.from(-50, 50), random.from(-50, 50), random.from(-20, 20)}, {}};
                        blank.high = {blank.low.x + random.from(30, 200), blank.low.y + random.from(30, 200), blank.low.z + random.from(5, 40)};
                        cam::Job job{.id = "job-1", .name = "Job", .machine = {}, .body = {}, .blank = {}, .zero = {}, .setups = {{.id = "setup-1", .name = "A", .flip = before}, {.id = "setup-2", .name = "B", .flip = after}}};
                        job.zero.top = on_top;
                        job.zero.place = place;
                        const auto was = turned_work::pose_of(before), is = turned_work::pose_of(after);
                        // The words, done with the blank as it lies in A, have to give how it lies in B.
                        const auto sentence = cam::turn_sentence(job, 1);
                        const char around = turned_work::told(sentence);
                        EXPECT_EQ(around ? turned_work::half_a_turn(was, around) : was, is) << sentence;
                        turns += around != 0;
                        // So do the coordinates that the paths are made in.
                        const auto zero = turned_work::zero_on_table(blank, place, on_top);
                        const auto frame = cam::frame_of(blank, job.zero, after);
                        const auto here = cam::footprint_of(blank, job.zero, after), there = cam::footprint_of(blank, job.zero, before);
                        for (int i = 0; i < 4; ++i) {
                            const Vec point{random.from(blank.low.x, blank.high.x), random.from(blank.low.y, blank.high.y), random.from(blank.low.z, blank.high.z)};
                            const auto lies = turned_work::on_table(blank, is, point), lay = turned_work::on_table(blank, was, point);
                            const auto cut = frame.in_machine({point[0], point[1], point[2]});
                            EXPECT_NEAR(cut.x, lies[0] - zero[0], 1e-9);
                            EXPECT_NEAR(cut.y, lies[1] - zero[1], 1e-9);
                            EXPECT_NEAR(cut.z, lies[2] - zero[2], 1e-9);
                            EXPECT_NEAR(here.low.x, -zero[0], 1e-9);
                            EXPECT_NEAR(here.low.y, -zero[1], 1e-9);
                            const auto now = cam::turned({lay[0], lay[1]}, cam::turn_between(before, after), there);
                            EXPECT_NEAR(now.x, lies[0], 1e-9);
                            EXPECT_NEAR(now.y, lies[1], 1e-9);
                        }
                        // And the picture: its blank turned around its line puts the marked edges where the words say.
                        const auto shown = cam::turn_json(*nothing.document().snapshot(), job, 1, {.part = blank, .blank = blank}, [] { return false; });
                        EXPECT_EQ(word(shown, "sentence"), sentence);
                        const auto &picture = *shown.member("picture");
                        const auto from = vec(*picture.member("axis")->member("from")), to = vec(*picture.member("axis")->member("to"));
                        for (const auto &mark : list(picture, "marks"))
                            for (const char *end : {"from", "to"}) {
                                const auto at = vec(*mark.member(end)), goes = spun(at, from, to);
                                const bool front = word(mark, "edge") == "front";
                                EXPECT_NEAR(front ? at[1] : at[0], front ? blank.low.y : blank.low.x, 1e-9);
                                EXPECT_NEAR(at[2], blank.high.z, 1e-9);
                                if (!around)
                                    continue;
                                const bool moves = front ? around != 'y' : around != 'x';
                                EXPECT_NEAR(front ? goes[1] : goes[0], front ? (moves ? blank.high.y : blank.low.y) : (moves ? blank.high.x : blank.low.x), 1e-9);
                                EXPECT_NEAR(goes[2], around == 'z' ? blank.high.z : blank.low.z, 1e-9);
                            }
                        for (const auto &corner : {from, to}) // the line goes through the middle, so the blank ends where it was
                            for (const std::size_t i : {0U, 1U})
                                if (std::abs(from[i] - to[i]) < 1e-9)
                                    EXPECT_NEAR(corner[i], i == 0 ? (blank.low.x + blank.high.x) / 2 : (blank.low.y + blank.high.y) / 2, 1e-9);
                    }
    EXPECT_EQ(turns, 6 * 6 * 18);
}

// trace: R-CAM-018.TC-2, C4
TEST(turn, over_the_left_edge_puts_a_point_from_the_left_to_the_right) {
    RouterTable table;
    ASSERT_EQ(table.add_job("extrude-1", shapeoko(), from_model()), "");
    table.good("add_setup", {{"job", text("job-1")}, {"flip", text("y")}, {"diameter", num(6.35)}});
    const auto turn = *list(table.shown({shapeoko()}), "setups")[1].member("turn");
    EXPECT_EQ(word(turn, "sentence"), "Turn the blank over so that the left edge goes to the right.");
    EXPECT_EQ(word(turn, "kind"), "over_y");
    const auto model = table.document().snapshot();
    const auto blank = cam::place(*model, table.job().body, table.job().blank).blank.value();
    const cam::Box part = cam::place(*model, table.job().body, table.job().blank).part.value();
    const kernel::Vec3 left{part.low.x, part.low.y + 40, part.high.z};
    const auto a = cam::frame_of(blank, table.job().zero, "none").in_machine(left), b = cam::frame_of(blank, table.job().zero, "y").in_machine(left);
    EXPECT_NEAR(a.x, 12.7, 1e-6);
    EXPECT_NEAR(b.x, 21 * INCH - 12.7, 1e-6);
    EXPECT_NEAR(a.y, b.y, 1e-6);
}

// trace: R-CAM-018.C4
TEST(turn, a_first_setup_from_below_and_one_that_stays_say_what_to_do) {
    cam::Job job{.id = "job-1", .name = "Job", .machine = {}, .body = {}, .blank = {}, .zero = {}, .setups = {{.id = "setup-1", .name = "A"}, {.id = "setup-2", .name = "B"}}};
    EXPECT_EQ(cam::turn_sentence(job, 0), "");
    EXPECT_EQ(cam::turn_sentence(job, 1), "Leave the blank as it lies.");
    job.setups[0].flip = "x";
    EXPECT_EQ(cam::turn_sentence(job, 0), "The first setup cuts the underside. Lay the blank as the drawing shows it, then turn it over so that the front edge goes to the back.");
    job.setups[1].flip = "y";
    EXPECT_EQ(cam::turn_sentence(job, 1), "Turn the blank half round on the table so that the front edge goes to the back. The same side stays up.");
}
