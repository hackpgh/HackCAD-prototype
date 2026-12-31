// The check for interference (R-ASM-009): what is a clash, what is meant to be, what only touches, and what could not be looked at.
#include "core/assembly/assembly.h"
#include "core/assembly/interference.h"
#include "core/model.h"
#include "core/schema.h"

#include "library/insert_work.h"
#include "link_work.h"
#include "mate_work.h"

#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

using namespace mate_work;
using library_work::builtin;

constexpr double PI = std::numbers::pi;
const std::string INSERT = "heat-set-insert";

/** What the view answers beside the window, checked against its schema. */
json::Value check(const core::Model &model, const std::string &args = "{}") {
    EXPECT_EQ(schema::check(*json::parse(args), *schema::definition("query:interference")).value_or(""), "");
    for (const auto &one : assembly::apart_views())
        if (std::string_view(one.name) == "interference") {
            const auto result = one.read(model, *json::parse(args), [] { return false; });
            EXPECT_EQ(schema::check(result, *schema::definition("view:interference")).value_or(""), "") << json::write(result);
            return result;
        }
    throw std::runtime_error("no view interference");
}
json::Array list(const json::Value &found, const char *name) { return *found.member(name)->as<json::Array>(); }
double volume(const json::Value &one) { return assembly_work::number_of(one, "volume"); }
std::string pair(const json::Value &one) { return assembly_work::text_of(one, "firstName") + " and " + assembly_work::text_of(one, "secondName"); }
std::string why(const json::Value &one) { return assembly_work::text_of(one, "why"); }
double nearest(const json::Value &found) { return found.member("nearest") ? assembly_work::number_of(*found.member("nearest"), "mm") : -1; }
std::string key(const core::Session &session) { return assembly_work::text_of(assembly_work::look(session, "interference_key"), "key"); }

std::string round_at(double x, double y, double radius) {
    return R"({"part":"part-1","attachment":{"plane":"top","offset":0},"entities":[{"id":"circle-1","kind":"circle","center":[)" + std::to_string(x) + "," +
           std::to_string(y) + R"(],"radius":)" + std::to_string(radius) + R"(}],"constraints":[]})";
}

/** A block of 80 x 40 x 10 in Model with round bodies in it. */
struct Block : insert_work::Work {
    Block() {
        good(commands::part("Block"));
        good(commands::extrude("part-1", 80, 40, 10));
    }
    std::string cylinder(double x, double y, double diameter, double height) {
        good(commands::make("add_sketch", round_at(x, y, diameter / 2)));
        good(commands::make("add_extrude", R"({"part":"part-1","sketch":)" + in_quotes(model().parts.front()->features.back()->id) + R"(,"regions":["circle-1"],"distance":)" + std::to_string(height) + "}"));
        return model().parts.front()->features.back()->id;
    }
    void hole(const std::string &settings) {
        good(commands::make("add_hole", R"({"part":"part-1","face":{"feature":"extrude-1","path":")" + insert_work::REGION + R"(/end"},)" + settings + "}"));
    }
};

/** A side and three drawers of 560 mm on sliders that go to 22 in, a post in their way in front, and a pod 1.4 in from how far they come. */
struct Drawers : Bench {
    std::string drawer, pod, post;
    explicit Drawers(bool with_post) {
        const auto side = place(box("Side", 18, 600, 400)), tray = box("Drawer", 300, 560, 80);
        for (int i = 0; i < 3; ++i) {
            drawer = place(tray, shifted(20, 0, 10 + 100.0 * i));
            join("slider", edge(side, "line-2", "start"), whole(drawer), R"(,"limits":{"travel":{"lowest":0,"highest":"22 in"}})");
        }
        const auto before = origin(drawer).y;
        drag(drawer, 0, 2000, 0);
        const double front = origin(drawer).y > before + 1 ? 1 : -1; // which way they open
        if (front < 0)
            drag(drawer, 0, -3000, 0);
        const double most = std::abs(origin(drawer).y - before);
        EXPECT_NEAR(most, 22 * 25.4, 1e-3) << "a joint stops at its limit";
        drag(drawer, 0, -front * 3000, 0);
        const double way = most + 1.4 * 25.4, deep = 40;
        pod = place(box("Pod", 300, deep, 400), shifted(20, front > 0 ? 560 + way : -way - deep, 0));
        act("set_instance", R"({"instance":)" + in_quotes(pod) + R"(,"mode":"reference"})");
        if (with_post)
            post = place(box("Post", 30, 30, 400), shifted(100, front > 0 ? 700 : -100 - 30, 0));
    }
};

} // namespace

// R-ASM-009 TC-1 (C1, C2, C4): cubes that share 1 mm, that share a face, and that are apart.
TEST(interference, cubes_that_overlap_touch_and_stand_apart) {
    for (const auto &[x, shared, gap] : std::vector<std::array<double, 3>>{{19, 400, -1}, {20, 0, -1}, {20.2, 0, 0.2}}) {
        Bench bench;
        const auto cube = bench.box("Cube", 20, 20, 20);
        bench.place(cube);
        bench.place(cube, shifted(x, 0, 0));
        const auto found = check(bench.model());
        const auto overlaps = list(found, "overlaps");
        ASSERT_EQ(overlaps.size(), shared > 0 ? 1U : 0U) << x;
        EXPECT_TRUE(list(found, "meant").empty());
        EXPECT_NEAR(nearest(found), gap, 1e-6) << x;
        if (shared > 0) {
            EXPECT_NEAR(volume(overlaps[0]), shared, 0.1);
            EXPECT_EQ(pair(overlaps[0]), "Cube and Cube 2");
            EXPECT_EQ(list(overlaps[0], "triangles").size(), 12U * 9);
            EXPECT_NEAR(*list(overlaps[0], "low")[0].as<double>(), 19, 1e-6) << "where it is in the project";
            EXPECT_NEAR(*list(overlaps[0], "at")[0].as<double>(), 19.5, 1e-6);
        }
    }
}

// One body wholly in another shares all of its volume, also where no faces meet, and turned parts are compared as they stand.
TEST(interference, a_body_inside_another_and_turned_ones) {
    Bench bench;
    const auto large = bench.box("Large", 50, 50, 50), little = bench.box("Little", 10, 10, 10);
    bench.place(large);
    bench.place(little, turned(30, 20, 20, 20));
    auto found = check(bench.model());
    ASSERT_EQ(list(found, "overlaps").size(), 1U);
    EXPECT_NEAR(volume(list(found, "overlaps")[0]), 1000, 1e-3);
    EXPECT_NEAR(nearest(found), -1, 0);
    // A corner to an edge: the boxes meet, the shapes do not.
    Bench other;
    const auto cube = other.box("Cube", 10, 10, 10);
    other.place(cube);
    other.place(cube, turned(45, 18, 5 - 5 * std::sqrt(2.0), 0));
    found = check(other.model());
    EXPECT_TRUE(list(found, "overlaps").empty());
    EXPECT_NEAR(nearest(found), 18 - 5 * std::sqrt(2.0) - 10, 1e-6);
}

// R-ASM-009 TC-2 (C3): a bearing pressed into the bore of its fit is meant to share 0.05 mm; one in a bore that is too small is not.
TEST(interference, a_press_fit_is_meant_only_as_deep_as_the_fit) {
    Block work;
    const auto bearing = work.cylinder(15, 20, 22, 7);
    work.hole(R"("kind":"simple","size":"custom","through":true,"fit":"press","holds":")" + bearing + R"(","positions":[{"x":15,"y":20}])");
    auto found = check(work.model());
    EXPECT_TRUE(list(found, "overlaps").empty()) << json::write(found);
    ASSERT_EQ(list(found, "meant").size(), 1U);
    EXPECT_NEAR(volume(list(found, "meant")[0]), PI * (11 * 11 - 10.975 * 10.975) * 7, 1e-3);
    EXPECT_EQ(why(list(found, "meant")[0]).substr(0, 13), "Press fit of ");
    EXPECT_FALSE(*found.member("placed")->as<bool>()) << "nothing is placed, so it looks at the parts as they stand in Model";

    // The bearing 0.25 mm beside its bore is a clash, though it is the part the fit is for.
    Block beside;
    const auto off = beside.cylinder(15.25, 20, 22, 7);
    beside.hole(R"("kind":"simple","size":"custom","through":true,"fit":"press","holds":")" + off + R"(","positions":[{"x":15,"y":20}])");
    found = check(beside.model());
    EXPECT_EQ(list(found, "overlaps").size(), 1U);
    EXPECT_TRUE(list(found, "meant").empty());

    // A bore of 21.5 with the press fit of a pin of 21.55, and the bearing in it.
    Block tight;
    const auto pin = tight.cylinder(200, 20, 21.55, 7);
    tight.cylinder(15, 20, 22, 7);
    tight.hole(R"("kind":"simple","size":"custom","through":true,"fit":"press","holds":")" + pin + R"(","positions":[{"x":15,"y":20}])");
    found = check(tight.model());
    ASSERT_EQ(list(found, "overlaps").size(), 1U);
    EXPECT_NEAR(volume(list(found, "overlaps")[0]), PI * (11 * 11 - 10.75 * 10.75) * 7, 1e-2);
}

// C3: the screw of a tapped hole, which the model draws without its thread, is no clash; the same screw in a plain hole of that size is.
TEST(interference, a_screw_in_the_thread_of_its_hole_is_meant) {
    for (const bool tapped : {true, false}) {
        Block work;
        work.hole(tapped ? R"("kind":"tapped","size":"M5","through":true,"positions":[{"x":40,"y":20}])"
                         : R"("kind":"simple","size":"custom","diameter":4.134,"through":true,"positions":[{"x":40,"y":20}])");
        // Its head on the top, its shank down.
        ASSERT_EQ(work.insert(builtin("socket-head-cap-screw-metric").text, R"("into":"part-1","size":"M5 × 16","as":"part",)" + insert_work::place(40, 20, 10)), "ok");
        const auto found = check(work.model());
        EXPECT_EQ(list(found, "meant").size(), tapped ? 1U : 0U) << json::write(found);
        EXPECT_EQ(list(found, "overlaps").size(), tapped ? 0U : 1U);
        if (tapped && !list(found, "meant").empty())
            EXPECT_EQ(why(list(found, "meant")[0]).substr(0, 23), "Screw in the thread of ");
    }
}

// C3: a magnet pressed into the opening of its own footprint, and an insert melted into one, are meant; a magnet somewhere else is not.
TEST(interference, a_library_part_in_its_own_opening_is_meant) {
    for (const auto &[part, said] : std::vector<std::array<std::string, 2>>{{"disc-magnet", "Press fit in Block"}, {INSERT, "Insert melted into Block"}}) {
        Block work;
        work.good(commands::make("set_printer", R"({"printer":{"id":"P1","name":"MK4","values":{"press":0.05}}})"));
        const std::string bottom = R"({"body":"extrude-1","face":")" + insert_work::REGION + R"(/start"})";
        ASSERT_EQ(work.insert(builtin(part).text, R"("joint":)" + bottom + "," + insert_work::place(20, 20, 0)), "ok");
        auto found = check(work.model());
        EXPECT_TRUE(list(found, "overlaps").empty()) << json::write(found);
        ASSERT_EQ(list(found, "meant").size(), 1U) << json::write(found);
        EXPECT_EQ(why(list(found, "meant")[0]), said);
        ASSERT_EQ(work.insert(builtin(part).text, R"("as":"part",)" + insert_work::place(50, 20, 4)), "ok");
        found = check(work.model());
        EXPECT_EQ(list(found, "overlaps").size(), 1U) << part;
        EXPECT_EQ(list(found, "meant").size(), 1U) << part;
    }
}

// R-ASM-009 TC-3 (C5, C6): drawers that hit a post only when they are open, and a reference body 1.4 in from how far they come.
TEST(interference, drawers_all_open_and_all_closed) {
    const Drawers free(false);
    const auto before = json::write(core::to_json(free.model()));
    auto found = check(free.model(), R"({"positions":"open"})");
    EXPECT_TRUE(list(found, "overlaps").empty()) << json::write(found);
    EXPECT_TRUE(list(found, "notReached").empty());
    EXPECT_NEAR(nearest(found), 2, 1e-3) << "a drawer beside the side is nearer than the pod";
    EXPECT_EQ(json::write(core::to_json(free.model())), before) << "nothing in the project moves";

    const Drawers posted(true);
    EXPECT_TRUE(list(check(posted.model(), R"({"positions":"closed"})"), "overlaps").empty());
    found = check(posted.model(), R"({"positions":"open"})");
    ASSERT_EQ(list(found, "overlaps").size(), 3U);
    EXPECT_NEAR(volume(list(found, "overlaps")[0]), 30 * 30 * 80, 1e-2);
    EXPECT_EQ(list(found, "stand").size(), 3U) << "the drawers, and nothing else";
    EXPECT_TRUE(list(check(posted.model()), "overlaps").empty()) << "as shown they are closed";
    EXPECT_TRUE(list(check(posted.model()), "stand").empty());
}

// C6 with R-MOT-001: carriages on belts of one motor are not opened one by one, as that would tear them off their belts.
TEST(interference, linked_joints_open_together) {
    link_work::Machine machine;
    const auto wheel = machine.wheel(500, 500);
    const auto left = machine.slide(machine.limits("travel", 0, 300)), right = machine.slide(machine.limits("travel", -300, 300));
    const auto carriage = [&](const std::string &joint) { return machine.mate(joint).moving.place; };
    const auto went = [&](const json::Value &found, const std::string &joint) {
        for (const auto &one : list(found, "stand"))
            if (assembly_work::text_of(one, "instance") == carriage(joint))
                return *(*one.member("at")->as<json::Array>())[9].as<double>() - machine.origin(carriage(joint)).x;
        return 0.0;
    };
    const std::string open = R"({"positions":"open"})";
    auto found = check(machine.model(), open);
    EXPECT_NEAR(std::abs(went(found, left)), 300, 1e-6);
    EXPECT_NEAR(went(found, right), went(found, left), 1e-6) << "without a link each goes to its own end";
    EXPECT_TRUE(list(found, "notReached").empty());

    const auto unlinked = key(machine);
    machine.link("belt", wheel, left, R"(,"sizes":{"pitch":2,"teeth":20})");
    const auto second = machine.link("belt", wheel, right, R"(,"sizes":{"pitch":2,"teeth":20},"reverse":true)");
    EXPECT_NE(key(machine), unlinked) << "what was found with all open is out of date";
    found = check(machine.model(), open);
    EXPECT_NEAR(std::abs(went(found, left)), 300, 1e-6);
    EXPECT_NEAR(went(found, right), -went(found, left), 1e-6) << "the belt pulls it the other way";
    ASSERT_EQ(list(found, "notReached").size(), 1U) << json::write(found);
    EXPECT_EQ(*list(found, "notReached")[0].as<std::string>(), "Carriage 3") << "it is at its other end";

    const auto same = key(machine);
    machine.act("edit_link", R"({"link":)" + in_quotes(second) + R"(,"sizes":{"teeth":40}})"); // twice as fast: at its end first
    EXPECT_NE(key(machine), same);
    found = check(machine.model(), open);
    EXPECT_NEAR(std::abs(went(found, left)), 150, 1e-6) << "the other one stops it";
    EXPECT_NEAR(std::abs(went(found, right)), 300, 1e-6);
    EXPECT_EQ(list(found, "notReached").size(), 2U);
}

// C5: the pod is nearest with references on, and is left out without them.
TEST(interference, reference_bodies_can_be_left_out) {
    Bench bench;
    const auto cube = bench.box("Cube", 20, 20, 20);
    bench.place(cube);
    const auto pod = bench.place(cube, shifted(20 + 1.4 * 25.4, 0, 0));
    bench.act("set_instance", R"({"instance":)" + in_quotes(pod) + R"(,"mode":"reference"})");
    EXPECT_NEAR(nearest(check(bench.model())), 1.4 * 25.4, 1e-6);
    const auto without = check(bench.model(), R"({"references":false})");
    EXPECT_EQ(nearest(without), -1);
    EXPECT_EQ(assembly_work::number_of(without, "checked"), 1);
}

// A cover that is hidden to look inside is still there: "0 overlaps" must not be said without it (C8).
TEST(interference, hidden_parts_are_checked_too) {
    Bench bench;
    const auto cube = bench.box("Cube", 20, 20, 20);
    bench.place(cube);
    const auto cover = bench.place(cube, shifted(19, 0, 0));
    const auto key_before = key(bench);
    bench.act("set_instance", R"({"instance":)" + in_quotes(cover) + R"(,"hidden":true})");
    const auto found = check(bench.model());
    EXPECT_EQ(assembly_work::number_of(found, "checked"), 2);
    EXPECT_EQ(list(found, "overlaps").size(), 1U);
    EXPECT_EQ(key(bench), key_before) << "hiding only changes the view";
}

// Two bodies of one part that nobody named are told apart.
TEST(interference, bodies_of_one_part_have_different_names) {
    Block block;
    block.cylinder(20, 20, 10, 30);
    block.good(commands::make("insert_instance", R"({"part":"part-1"})"));
    const auto found = check(block.model());
    const auto pairs = list(found, "overlaps");
    ASSERT_EQ(pairs.size(), 1U);
    EXPECT_EQ(pair(pairs[0]), "Block: body 1 and Block: body 2");
}

// R-ASM-009 TC-4 (C7, C8): one of five that cannot be made is named, the others are checked, and a move makes the result out of date.
TEST(interference, a_broken_body_is_named_and_a_move_is_noticed) {
    Bench bench;
    const auto cube = bench.box("Cube", 20, 20, 20), broken = bench.box("Broken", 20, 20, 20);
    for (int i = 0; i < 4; ++i)
        bench.place(cube, shifted(30.0 * i, 0, 0));
    bench.place(broken, shifted(0, 100, 0));
    const auto feature = bench.model().parts.back()->features.front()->id;
    bench.act("add_fillet", R"({"part":)" + in_quotes(broken) + R"(,"groups":[{"letter":"A","edges":[{"feature":)" + in_quotes(feature) + R"(,"path":")" + feature + "/line-1/side+" + feature +
                                R"(/region(line-1,line-2,line-3,line-4)/end"}]}],"sizeA":50})");
    const auto found = check(bench.model());
    EXPECT_EQ(assembly_work::number_of(found, "checked"), 4);
    ASSERT_EQ(list(found, "unchecked").size(), 1U);
    EXPECT_EQ(assembly_work::text_of(list(found, "unchecked")[0], "name"), "Broken");
    EXPECT_NE(assembly_work::text_of(list(found, "unchecked")[0], "reason"), "");
    EXPECT_EQ(assembly_work::text_of(found, "key"), key(bench));
    const auto moved = bench.model().instances.front()->id;
    bench.drag(moved, 0, 1, 0);
    EXPECT_NE(assembly_work::text_of(found, "key"), key(bench));
    bench.drag(moved, 0, -1, 0);
    EXPECT_EQ(assembly_work::text_of(found, "key"), key(bench)) << "back where it was, the result is right again";
    bench.act("set_instance", R"({"instance":)" + in_quotes(moved) + R"(,"name":"Renamed"})");
    EXPECT_EQ(assembly_work::text_of(found, "key"), key(bench)) << "a name changes nothing";
}

// R-ASM-009 TC-5 (C9): 500 placed parts of twenty kinds, with holes, that lie against each other in threes; and it stops when told to.
TEST(interference, five_hundred_parts_in_time) {
    Bench bench;
    std::vector<std::string> kinds;
    for (int i = 0; i < 20; ++i) {
        kinds.push_back(bench.box("Kind " + std::to_string(i), 40 + i, 30, 10));
        const auto feature = bench.model().parts.back()->features.front()->id;
        bench.act("add_hole", R"({"part":)" + in_quotes(kinds.back()) + R"(,"kind":"simple","size":"custom","diameter":6,"through":true,"face":{"feature":)" + in_quotes(feature) +
                                  R"(,"path":")" + feature + R"(/region(line-1,line-2,line-3,line-4)/end"},"positions":[{"x":10,"y":10},{"x":30,"y":10},{"x":10,"y":20},{"x":30,"y":20}]})");
    }
    for (int i = 0; i < 500; ++i)
        bench.place(kinds[static_cast<std::size_t>(i * 7 % 20)], shifted(80.0 * (i % 10), 40.0 * (i / 30), 10.0 * (i / 10 % 3) - (i == 499 ? 1 : 0)));
    const auto model = bench.model();
    const auto start = std::chrono::steady_clock::now();
    const auto found = assembly::interference(model, {}, [] { return false; });
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    RecordProperty("seconds", std::to_string(seconds));
    std::printf("500 placed parts were checked in %.2f s\n", seconds);
    ASSERT_TRUE(found);
    EXPECT_EQ(found->checked, 500U);
    EXPECT_EQ(found->overlaps.size(), 1U) << "only the last one, which stands 1 mm too low";
    EXPECT_LT(seconds, 30);
    int asked = 0;
    EXPECT_FALSE(assembly::interference(model, {}, [&] { return ++asked > 20; }));
    EXPECT_LT(asked, 30);
}
