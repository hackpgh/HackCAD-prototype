// Machines as references (R-LIB-012): the Shapeoko 3 XL of the built-in library, its travel box, and what reaches into it.
#include "core/json.h"
#include "core/library/insert_commands.h"
#include "core/library/parts_list.h"
#include "core/library/machines.h"

#include <algorithm>
#include <array>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "../command_work.h"
#include "../commands.h"
#include "library_work.h"

namespace {

using json::Array;
using json::Object;
using json::Value;
using library_work::at;
using library_work::builtin;
using library_work::changed;

const char *const ONLY_REFERENCE = "Shapeoko 3 XL is a machine: it can only be a Reference, which is not in the parts list and not exported.";
const std::string TOP = R"({"body":"extrude-1","face":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";

std::string insert(const std::string &file, const std::string &more = "") {
    return commands::make("insert_part", R"({"file":)" + json::write(Value{file}) + (more.empty() ? "" : "," + more) + "}");
}

std::string edit(const std::string &more) { return commands::make("edit_part", R"({"feature":"library_part-1",)" + more + "}"); }

std::string place(double x, double y, double z) {
    return R"("at":[1,0,0,0,1,0,0,0,1,)" + std::to_string(x) + "," + std::to_string(y) + "," + std::to_string(z) + "]";
}

const Array &list(const Value &of, const char *name) { return *of.member(name)->as<Array>(); }

double number(const Value &value) { return *value.as<double>(); }

Array machines(const commands::Work &work) { return list(core::library_commands::machine_travel(work.model()), "machines"); }

/** The lowest and highest corner of the travel box of the only machine. */
std::array<std::array<double, 3>, 2> travel(const commands::Work &work) {
    const auto all = machines(work);
    EXPECT_EQ(all.size(), 1U);
    std::array<std::array<double, 3>, 2> box{{{1e9, 1e9, 1e9}, {-1e9, -1e9, -1e9}}};
    for (const auto &corner : list(all.at(0), "corners"))
        for (std::size_t i = 0; i < 3; ++i) {
            const double value = number(corner.as<Array>()->at(i));
            box[0][i] = std::min(box[0][i], value);
            box[1][i] = std::max(box[1][i], value);
        }
    return box;
}

/** The names of the bodies in the travel box of the only machine. */
std::vector<std::string> inside(const commands::Work &work) {
    std::vector<std::string> names;
    const auto all = machines(work);
    for (const auto &one : list(all.at(0), "inside"))
        names.push_back(*one.member("name")->as<std::string>());
    return names;
}

/** A post 50 x 50 at (x, y) from the floor, a part of its own. */
void post(commands::Work &work, int number, double x, double y, double height) {
    const auto part = "part-" + std::to_string(number), sketch = "sketch-" + std::to_string(number);
    work.good(commands::make("create_part", R"({"name":"Post )" + std::to_string(number) + R"("})"));
    work.good(commands::make("add_sketch", R"({"part":")" + part + R"(","attachment":{"plane":"top","offset":0},"entities":[],"constraints":[]})"));
    const auto xy = [](double a, double b) { return "[" + std::to_string(a) + "," + std::to_string(b) + "]"; };
    work.good(commands::make("draw_shape", R"({"feature":")" + sketch + R"(","shape":"rectangle","points":[)" + xy(x, y) + "," + xy(x + 50, y + 50) + "]}"));
    work.good(commands::make("add_extrude", R"({"part":")" + part + R"(","sketch":")" + sketch +
                                                R"(","regions":["line-1+line-2+line-3+line-4"],"distance":)" + std::to_string(height) + "}"));
}

} // namespace

// TC-1: the Shapeoko goes in as a Reference whatever is asked for, and another mode is refused with the reason.
TEST(machines, a_machine_is_only_ever_a_reference) {
    commands::Work work;
    const auto &machine = builtin("shapeoko-3-xl");
    EXPECT_EQ(work.run(insert(machine.text, R"("as":"part")")), ONLY_REFERENCE);
    EXPECT_EQ(work.run(insert(machine.text, R"("as":"footprint")")), ONLY_REFERENCE);
    EXPECT_TRUE(work.model().parts.empty()) << "a refused one leaves nothing";
    work.good(insert(machine.text));
    const auto parts = core::library_commands::inserted_parts(work.model());
    const auto &row = list(parts, "parts").at(0);
    EXPECT_EQ(*row.member("as")->as<std::string>(), "reference");
    ASSERT_TRUE(row.member("machine"));
    EXPECT_TRUE(*row.member("machine")->as<bool>());
    EXPECT_EQ(work.run(edit(R"("as":"part")")), ONLY_REFERENCE);
    work.good(edit(R"("as":"reference")"));
    EXPECT_TRUE(list(core::library_commands::parts_list(work.model()), "rows").empty());
}

// TC-1: the travel box has the place and size that its data state, within 0.1 mm, and goes where the machine goes.
TEST(machines, the_travel_box_has_the_size_and_place_of_its_data) {
    commands::Work work;
    const auto &machine = builtin("shapeoko-3-xl");
    ASSERT_TRUE(machine.machine);
    const auto &data = *machine.machine;
    EXPECT_NEAR(data.to[0] - data.from[0], 812, 0.1);
    EXPECT_NEAR(data.to[1] - data.from[1], 406, 0.1);
    EXPECT_NEAR(data.to[2] - data.from[2], 76, 0.1);
    work.good(insert(machine.text));
    auto box = travel(work);
    for (std::size_t i = 0; i < 3; ++i) {
        EXPECT_NEAR(box[0][i], data.from[i], 0.1);
        EXPECT_NEAR(box[1][i], data.to[i], 0.1);
    }
    EXPECT_EQ(list(machines(work).at(0), "feet").size(), 4U);
    // a quarter turn about z, and moved
    work.good(edit(R"("at":[0,-1,0,1,0,0,0,0,1,1000,200,700])"));
    box = travel(work);
    EXPECT_NEAR(box[0][0], 1000 - data.to[1], 0.1);
    EXPECT_NEAR(box[1][0], 1000 - data.from[1], 0.1);
    EXPECT_NEAR(box[0][1], 200 + data.from[0], 0.1);
    EXPECT_NEAR(box[1][2], 700 + data.to[2], 0.1);
}

// A machine that stands on a body has its box where the machine is, not where it was dropped; the body moves both.
TEST(machines, the_travel_box_follows_a_joined_machine) {
    commands::Work work;
    work.good(commands::part("Bench"));
    work.good(commands::extrude("part-1", 1300, 700, 30));
    const auto &machine = builtin("shapeoko-3-xl");
    work.good(insert(machine.text, R"("joint":)" + TOP + "," + place(650, 350, 30)));
    EXPECT_NEAR(travel(work)[0][2], 30 + machine.machine->from[2], 0.1);
    work.good(commands::distance("extrude-1", 45));
    EXPECT_NEAR(travel(work)[0][2], 45 + machine.machine->from[2], 0.1);
}

// TC-2: of a stand with four posts under the machine, the one 50 mm too high is named, and nothing once it is shorter.
TEST(machines, only_the_post_that_is_too_high_is_reported) {
    commands::Work work;
    const auto &machine = builtin("shapeoko-3-xl");
    const double floor = 700 + machine.machine->from[2]; // of the travel box, with the machine 700 above the ground
    post(work, 1, -300, -150, floor - 10);
    post(work, 2, 250, -150, floor - 10);
    post(work, 3, 250, 100, floor + 40); // 50 more than the others
    post(work, 4, -300, 100, floor - 10);
    work.good(insert(machine.text, place(0, 0, 700)));
    EXPECT_EQ(inside(work), std::vector<std::string>{"Post 3"});
    work.good(commands::distance("extrude-3", floor - 10));
    EXPECT_TRUE(inside(work).empty());
    work.good(commands::distance("extrude-3", floor));
    EXPECT_TRUE(inside(work).empty()) << "one that only touches the box is not in it";
}

// The built-in machine: the outside its maker states, on its feet, and a source that says which numbers are whose.
TEST(machines, the_shapeoko_has_the_outside_size_its_maker_states) {
    const auto &machine = builtin("shapeoko-3-xl");
    const auto box = library_work::measures(library_work::solid(machine, ""));
    EXPECT_NEAR(box.high.x - box.low.x, 45 * 25.4, 0.1);
    EXPECT_NEAR(box.high.y - box.low.y, 24 * 25.4, 0.1);
    EXPECT_NEAR(box.high.z - box.low.z, 16 * 25.4, 0.1);
    EXPECT_NEAR(box.low.z, 0, 1e-6) << "it stands on its feet";
    EXPECT_NEAR(box.low.x + box.high.x, 0, 1e-6);
    EXPECT_EQ(box.solids, 1);
    EXPECT_NE(machine.source.find("Carbide 3D"), std::string::npos);
    EXPECT_EQ(machine.shelf, "machines");
    // the space in which it moves is free of the machine itself
    ASSERT_EQ(machine.machine->feet.size(), 4U);
    for (const auto &foot : machine.machine->feet) {
        EXPECT_GE(foot.x - foot.width / 2, box.low.x - 1e-6);
        EXPECT_LE(foot.y + foot.length / 2, box.high.y + 1e-6);
    }
}

// Faulty machine data are refused with the fault.
TEST(machines, faulty_machine_data_are_refused) {
    const auto with = [](const std::string &machine, const char *mode = "reference") {
        return library_work::refusal_of(changed(builtin("disc-magnet"), [&](Value &file) {
            at(file, "footprint") = Value{Array{}};
            at(file, "machine") = *json::parse(machine);
            at(at(file, "metadata"), "mode") = Value{std::string(mode)};
        }));
    };
    const std::string good = R"({"travel":{"from":[-1,-1,0],"to":[1,1,2]},"feet":[{"at":[0,0],"size":[2,2]}]})";
    EXPECT_EQ(with(good), "");
    EXPECT_EQ(with(R"({"travel":{"from":[0,0,0],"to":[1,1,1]}})"), "") << "feet may be missing";
    EXPECT_NE(with(R"({"feet":[]})"), "") << "no travel";
    EXPECT_NE(with(R"({"travel":{"from":[1,0,0],"to":[1,1,1]}})"), "") << "no width";
    EXPECT_NE(with(R"({"travel":{"from":[0,0],"to":[1,1,1]}})"), "");
    EXPECT_NE(with(R"({"travel":{"from":[0,0,0],"to":[1,1,1]},"feet":[{"at":[0,0],"size":[0,2]}]})"), "");
    EXPECT_NE(with(R"({"travel":{"from":[0,0,0],"to":[1,1,1]},"spindle":1})"), "");
    EXPECT_NE(with(R"([])"), "");
    EXPECT_NE(with(good, "part"), "") << "a machine is a reference";
    EXPECT_NE(library_work::refusal_of(changed(builtin("disc-magnet"), [&](Value &file) { at(file, "machine") = *json::parse(good); })), "")
        << "a machine cuts nothing";
}
