// Setting up a machine step by step (R-CAM-029): what a value may be, what a copy takes over, where it opens, and sharing it with the space.
#include "core/cam/machine_setup.h"

#include "../temporary.h"
#include "cam_work.h"
#include "core/cam/air_cut.h"
#include "core/cam/job_key.h"
#include "core/cam/machine_store.h"
#include "hackcad/hc_library.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

namespace {

using namespace cam_work;

constexpr const char *TODAY = "2026-12-31";

std::string set(cam::Machine &machine, std::string_view field, const std::string &value) { return cam::set_value(machine, field, value, TODAY).value_or(""); }

std::string shown(const cam::Machine &machine, const char *field, const char *what = "text") { return word(*cam::setup_json(machine).member("fields")->member(field), what); }

/** One that somebody typed all values of. */
cam::Machine filled(const std::string &name) {
    auto machine = cam::generic_machine();
    const std::vector<std::pair<const char *, std::string>> all{{"name", name}, {"units", "mm"}, {"travel.x", "300"}, {"travel.y", "180"}, {"travel.z", "75"}, {"feed.xy", "1000"}, {"feed.z", "500"},
                                                               {"spindle.lowest", "5000"}, {"spindle.highest", "12,000 rpm"}, {"spindle.control", "hand"}, {"fileMode", "bit"}};
    for (const auto &[field, value] : all)
        EXPECT_EQ(set(machine, field, value), "") << field;
    return machine;
}

void prove(cam::Machine &machine) {
    machine.air_cut_of = cam::air_cut_key(machine);
    machine.air_cut_test = "4711";
    EXPECT_EQ(cam::report_air_cut(machine, {.number = "4711", .right_way = {true, true, true}, .round = true, .width = 50, .depth = 50, .height = 20}).outcome, cam::AirResult::Outcome::confirmed);
}

json::Value ask(json::Object request) {
    const char *answer = nullptr;
    EXPECT_EQ(hc_set_up_machine(json::write({std::move(request)}).c_str(), &answer), HC_OK);
    auto value = *json::parse(answer);
    EXPECT_EQ(schema::check(value, *schema::definition("machine_setup")).value_or(""), "");
    return value;
}

} // namespace

// trace: R-CAM-029.TC-3, C5, C6
TEST(machine_setup, a_value_out_of_range_is_refused_with_the_range_and_an_inch_is_shown_in_both_units) {
    auto machine = cam::generic_machine();
    for (const auto *wrong : {"0", "5", "9999", "-300"})
        EXPECT_NE(set(machine, "travel.x", wrong).find("10 to 5000 mm (0.394 to 196.85 in)"), std::string::npos) << wrong << ": " << set(machine, "travel.x", wrong);
    EXPECT_FALSE(machine.travel[0]);
    EXPECT_NE(set(machine, "feed.xy", "0").find("1 to 50000 mm/min"), std::string::npos);
    EXPECT_NE(set(machine, "feed.xy", "fast"), "");
    EXPECT_FALSE(machine.feed_xy);
    EXPECT_EQ(set(machine, "units", "in"), "");
    EXPECT_EQ(set(machine, "travel.x", "11.8"), "");
    EXPECT_NEAR(*machine.travel[0], 299.72, 1e-9);
    EXPECT_EQ(shown(machine, "travel.x"), "11.800 in");
    EXPECT_EQ(shown(machine, "travel.x", "other"), "299.72 mm");
    EXPECT_EQ(set(machine, "travel.x", "9999 mm").empty(), false);
    EXPECT_NEAR(*machine.travel[0], 299.72, 1e-9); // what is wrong takes nothing away
    EXPECT_EQ(set(machine, "travel.x", ""), "");
    EXPECT_FALSE(machine.travel[0]);
    EXPECT_EQ(set(machine, "travel.x", "10 mm"), "");
    EXPECT_EQ(set(machine, "travel.x", "5000 mm"), "");
    EXPECT_NE(set(machine, "spindle.lowest", "12,00"), "");
    EXPECT_NE(set(machine, "units", "feet"), "");
    EXPECT_NE(set(machine, "nothing", "1"), "");
}

// trace: R-CAM-029.C2, C3, C7
TEST(machine_setup, a_new_machine_is_empty_and_opens_at_the_first_missing_value) {
    auto machine = cam::generic_machine();
    for (const auto *field : {"name", "units", "travel.x", "travel.y", "travel.z", "feed.xy", "feed.z", "spindle.lowest", "spindle.highest", "spindle.control", "fileMode", "zRemeasure"})
        EXPECT_EQ(shown(machine, field), "") << field;
    const auto first = [&machine] { return cam::open_values(machine).empty() ? std::string() : cam::open_values(machine).front().field; };
    EXPECT_EQ(first(), "name");
    for (const auto &[field, value] : std::vector<std::pair<std::string, std::string>>{{"name", "Mill"}, {"travel.x", "300"}, {"travel.y", "180"}, {"travel.z", "75"}, {"units", "mm"}, {"feed.xy", "1000"},
                                                                                       {"feed.z", "500"}, {"spindle.lowest", "5000"}, {"spindle.highest", "9000"}, {"spindle.control", "hand"},
                                                                                       {"fileMode", "setup"}, {"zRemeasure", "bitsetter"}, {"bitsetterStart", "controller"}}) {
        EXPECT_EQ(first(), field);
        EXPECT_EQ(set(machine, field, value), "");
    }
    EXPECT_TRUE(machine.bitsetter);
    const auto open = cam::open_values(machine);
    ASSERT_EQ(open.size(), 2U);
    EXPECT_EQ(open[0].field, "commands");
    EXPECT_FALSE(open[0].stops); // the test can be run before somebody writes them
    EXPECT_EQ(open[1].field, "airCut");
}

// trace: R-CAM-029.C4, C3
TEST(machine_setup, a_copy_takes_over_no_travel_no_direction_no_scale_and_no_air_cut) {
    auto old = shapeoko();
    old.axes[0] = {.direction = -1, .scale = 1.02};
    old.air_cut = "confirmed";
    old.air_cut_of = cam::air_cut_key(old);
    old.history.push_back({.version = 1, .who = "Ada", .date = TODAY});
    const auto copy = cam::copy_of(old);
    EXPECT_EQ(copy.travel, (std::array<cam::Value, 3>{}));
    EXPECT_EQ(copy.axes[0].scale, 1);
    EXPECT_EQ(copy.axes[0].direction, 1);
    EXPECT_EQ(copy.air_cut_test, "");
    EXPECT_EQ(copy.air_cut, "outstanding");
    EXPECT_EQ(copy.air_cut_of, "");
    EXPECT_TRUE(copy.history.empty());
    EXPECT_TRUE(copy.id.empty());
    EXPECT_EQ(copy.feed_xy, old.feed_xy);
    EXPECT_NE(shown(copy, "feed.xy", "note").find("not measured on this machine"), std::string::npos) << shown(copy, "feed.xy", "note");
}

// trace: R-CAM-030.C8
TEST(machine_setup, a_changed_value_needs_a_new_test_also_when_it_is_changed_back) {
    auto machine = filled("Mill");
    prove(machine);
    EXPECT_TRUE(cam::open_values(machine).empty());
    EXPECT_EQ(set(machine, "travel.x", "300 mm"), ""); // as it is shown: nobody changed it
    EXPECT_EQ(set(machine, "feed.xy", "900"), "");
    EXPECT_TRUE(cam::open_values(machine).empty());
    const auto key = cam::trial_key_of(machine);
    EXPECT_EQ(set(machine, "circuitBoards", "yes"), ""); // trace: R-CAM-038.C2
    EXPECT_TRUE(machine.circuit_boards);
    EXPECT_FALSE(cam::copy_of(machine).circuit_boards); // two marked ones would have to be asked about
    EXPECT_EQ(set(machine, "jumperHole", "1.1"), ""); // trace: R-ELEC-018.C1
    EXPECT_EQ(set(machine, "jumperPad", "2.4 mm"), "");
    EXPECT_EQ(set(machine, "jumperPad", "9"), "The holes and pads of a jumper are from 0.3 to 6 mm (0.012 to 0.236 in).");
    const auto saved = cam::machine_of(cam::to_json(machine));
    EXPECT_EQ(saved.jumper_hole, 1.1);
    EXPECT_EQ(saved.jumper_pad, 2.4);
    EXPECT_EQ(cam::trial_key_of(machine), key); // no file shows it
    EXPECT_TRUE(cam::open_values(machine).empty());
    EXPECT_EQ(set(machine, "travel.x", "310"), "");
    EXPECT_EQ(cam::open_values(machine).front().field, "airCut");
    EXPECT_EQ(set(machine, "travel.x", "300"), "");
    EXPECT_EQ(cam::open_values(machine).front().field, "airCut");
}

// trace: R-CAM-029.C8, C10
TEST(machine_setup, an_unfinished_machine_is_kept_and_never_takes_the_place_of_another) {
    const Temporary member;
    const cam::MachineFolders folders{.member = member.path("")};
    auto machine = cam::generic_machine();
    set(machine, "name", "Shapeoko 3 XL");
    EXPECT_FALSE(cam::keep_machine(folders, machine));
    EXPECT_EQ(machine.id, "shapeoko-3-xl-2"); // the built-in one has the other
    set(machine, "travel.x", "300");
    EXPECT_FALSE(cam::keep_machine(folders, machine));
    auto all = cam::load_machines("", member.path(""));
    ASSERT_EQ(all.machines.size(), 2U);
    EXPECT_EQ(all.machines[1].travel[0], cam::Value(300));
    EXPECT_EQ(cam::open_values(all.machines[1]).front().field, "travel.y");

    // Somebody writes the commands for a bit change while the wizard is open: they stay.
    auto edited = all.machines[1];
    edited.dialect.blocks["bit_change"] = "M5\nM0";
    EXPECT_FALSE(cam::keep_machine({.member = member.path("other")}, edited));
    std::filesystem::copy_file(member.path("other/machines/shapeoko-3-xl-2.json"), member.path("machines/shapeoko-3-xl-2.json"), std::filesystem::copy_options::overwrite_existing);
    EXPECT_FALSE(cam::keep_machine(folders, machine));
    EXPECT_EQ(machine.dialect.blocks.at("bit_change"), "M5\nM0");

    // A file that cannot be read is not written over.
    std::ofstream(member.folder() / "machines" / "shapeoko-3-xl-2.json") << "{";
    EXPECT_TRUE(cam::keep_machine(folders, machine));
    EXPECT_EQ(bytes_of(member.path("machines/shapeoko-3-xl-2.json")), "{");
}

// trace: R-CAM-029.TC-4, C9, C11, C12, V1
TEST(machine_setup, only_a_ready_machine_is_shared_and_what_was_changed_is_listed) {
    const Temporary space, member, second;
    const cam::MachineFolders folders{.member = member.path(""), .space = space.path("")};
    auto machine = filled("Desk mill (test)");
    EXPECT_FALSE(cam::keep_machine(folders, machine));
    auto shared = cam::share_machine(folders, machine, {.who = "Ada", .date = TODAY});
    ASSERT_TRUE(shared.refusal);
    EXPECT_NE(shared.refusal->reason.find("air cut"), std::string::npos) << shared.refusal->reason;
    EXPECT_FALSE(std::filesystem::exists(space.path("machines")));

    prove(machine);
    EXPECT_TRUE(cam::share_machine(folders, machine, {.who = "", .date = TODAY}).refusal);
    shared = cam::share_machine(folders, machine, {.who = "Ada", .date = TODAY});
    EXPECT_FALSE(shared.refusal) << shared.refusal->reason;
    EXPECT_FALSE(std::filesystem::exists(member.path("machines/desk-mill-test.json"))); // it would hide what others change
    const auto seen = [&] { return *cam::find(cam::load_machines(space.path(""), second.path("")).machines, "desk-mill-test"); };
    EXPECT_EQ(seen().version, 1);
    EXPECT_TRUE(cam::blockers(seen()).empty());

    const auto before = machine;
    EXPECT_EQ(set(machine, "travel.x", "320"), "");
    prove(machine);
    EXPECT_FALSE(cam::share_machine(folders, machine, {.who = "Grace", .date = "2027-01-02"}).refusal);
    const auto now = seen();
    EXPECT_EQ(now.version, 2);
    EXPECT_EQ(now.travel[0], cam::Value(320));
    ASSERT_EQ(now.history.size(), 2U);
    EXPECT_EQ(now.history[1].who, "Grace");
    EXPECT_EQ(now.history[1].date, "2027-01-02");
    ASSERT_EQ(now.history[1].values.size(), 1U);
    EXPECT_EQ(now.history[1].values[0], (std::array<std::string, 3>{"travel X", "300 mm", "320 mm"}));
    EXPECT_EQ(cam::machine_of(*json::parse(bytes_of(space.path("machines-earlier/desk-mill-test@1.json")))).travel[0], cam::Value(300));

    // Somebody who still has the first version is told of the second, and replaces it only when asked to.
    auto late = before;
    set(late, "travel.x", "290");
    prove(late);
    shared = cam::share_machine({.member = second.path(""), .space = space.path("")}, late, {.who = "Joan", .date = "2027-01-03"});
    ASSERT_TRUE(shared.newer);
    EXPECT_EQ(shared.newer->history.back().who, "Grace");
    EXPECT_EQ(seen().version, 2);
    shared = cam::share_machine({.member = second.path(""), .space = space.path("")}, late, {.who = "Joan", .date = "2027-01-03", .replaces = shared.newer->shared_as});
    EXPECT_FALSE(shared.newer);
    EXPECT_EQ(seen().version, 3);
    EXPECT_EQ(seen().history.size(), 3U);

    // The first version comes back by hand: whoever has the third is asked, and no earlier file is written over.
    auto third = seen();
    std::filesystem::copy_file(space.path("machines-earlier/desk-mill-test@1.json"), space.path("machines/desk-mill-test.json"), std::filesystem::copy_options::overwrite_existing);
    const auto first = bytes_of(space.path("machines-earlier/desk-mill-test@1.json"));
    set(third, "travel.x", "280");
    prove(third);
    const cam::MachineFolders third_folders{.member = second.path(""), .space = space.path("")};
    shared = cam::share_machine(third_folders, third, {.who = "Joan", .date = "2027-01-04"});
    ASSERT_TRUE(shared.newer);
    EXPECT_EQ(shared.newer->travel[0], cam::Value(300));
    EXPECT_EQ(seen().travel[0], cam::Value(300));
    shared = cam::share_machine(third_folders, third, {.who = "Joan", .date = "2027-01-04", .replaces = shared.newer->shared_as});
    EXPECT_FALSE(shared.newer);
    EXPECT_FALSE(shared.refusal);
    EXPECT_EQ(seen().version, 4);
    EXPECT_EQ(bytes_of(space.path("machines-earlier/desk-mill-test@1.json")), first);
}

// trace: R-CAM-029.C11, C12
TEST(machine_setup, two_people_who_share_at_the_same_moment_lose_no_version) {
    const Temporary space, member;
    auto start = filled("Mill");
    prove(start);
    ASSERT_FALSE(cam::share_machine({.member = member.path(""), .space = space.path("")}, start, {.who = "Ada", .date = TODAY}).refusal);
    constexpr int PEOPLE = 6;
    std::vector<cam::Machine> machines(PEOPLE, start);
    std::vector<cam::Shared> results(PEOPLE);
    for (int i = 0; i < PEOPLE; ++i) {
        set(machines[i], "travel.x", std::to_string(310 + i));
        prove(machines[i]);
    }
    {
        std::vector<std::jthread> all;
        for (int i = 0; i < PEOPLE; ++i)
            all.emplace_back([&, i] { results[i] = cam::share_machine({.member = {}, .space = space.path("")}, machines[i], {.who = "Grace", .date = TODAY}); });
    }
    const auto saved = std::ranges::count_if(results, [](const cam::Shared &one) { return !one.refusal && !one.newer; });
    EXPECT_EQ(saved, 1); // the others are told
    const auto now = *cam::find(cam::load_machines(space.path(""), member.path("")).machines, "mill");
    EXPECT_EQ(now.version, 2);
    EXPECT_EQ(cam::machine_of(*json::parse(bytes_of(space.path("machines-earlier/mill@1.json")))).travel[0], cam::Value(300));
}

namespace {

/** A member with a machine of the space library, tested once more. */
class Retest {
  public:
    explicit Retest(const Temporary &space, const std::string &who = "Grace") : space_(space.path("")), who_(who) {
        machine_ = *cam::find(cam::load_machines(space_, member_.path("")).machines, "mill");
        test();
    }
    /** What the wizard gets for a report in which X went the wrong way, or for a good one. */
    const json::Value &report(bool right) {
        answer_ = tell("report", {{"who", text(who_)}, {"report", {json::Object{{"test", text(machine_.air_cut_test)}, {"x", {right}}, {"y", {true}}, {"z", {true}}, {"round", {true}}, {"width", {50.0}}, {"depth", {50.0}}, {"height", {20.0}}}}}});
        return answer_;
    }
    std::string said() const {
        std::string all;
        for (const auto &one : list(answer_, "sentences"))
            all += *one.as<std::string>() + "\n";
        return all;
    }
    cam::Machine &machine() { return machine_; }
    const Temporary &member() const { return member_; }
    /** As HackCAD shows it when it is started the next time. */
    std::vector<cam::Blocker> again() {
        machine_ = *cam::find(cam::load_machines(space_, member_.path("")).machines, "mill");
        return cam::blockers(machine_);
    }
    void test() { answer_ = tell("test", {{"folder", text(files_.path(""))}, {"version", text("0.1")}}); }
    json::Value tell(const char *action, json::Object more) {
        more.emplace("action", text(action));
        more.emplace("machine", cam::to_json(machine_));
        more.emplace("member", text(member_.path("")));
        more.emplace("space", text(space_));
        more.emplace("date", text("2027-01-02"));
        auto answer = ask(std::move(more));
        machine_ = cam::machine_of(*answer.member("machine"));
        return answer;
    }

  private:
    Temporary member_, files_;
    std::string space_, who_;
    cam::Machine machine_;
    json::Value answer_;
};

cam::Machine in_space(const Temporary &space) { return *cam::find(cam::load_machines(space.path(""), "").machines, "mill"); }

void share_mill(const Temporary &space) {
    const Temporary member;
    auto machine = filled("Mill");
    prove(machine);
    ASSERT_FALSE(cam::share_machine({.member = member.path(""), .space = space.path("")}, machine, {.who = "Ada", .date = TODAY}).refusal);
}

} // namespace

// trace: R-CAM-030.TC-9, C13
TEST(machine_setup, a_bad_test_of_a_shared_machine_stops_it_for_everybody) {
    const Temporary space;
    share_mill(space);
    EXPECT_TRUE(cam::blockers(in_space(space)).empty());
    Retest grace(space);
    EXPECT_EQ(word(grace.report(false), "outcome"), "again");
    for (const auto *words : {"is not ready any more, and neither is a version of it that a member changed", "reads the library the next time", "Tell those who have HackCAD open now"})
        EXPECT_NE(grace.said().find(words), std::string::npos) << grace.said();

    const auto now = in_space(space);
    EXPECT_EQ(now.version, 2);
    EXPECT_EQ(now.axes[0].direction, 1) << "only what the test showed is shared, not what nobody tested yet";
    ASSERT_EQ(now.history.size(), 2U);
    EXPECT_EQ(now.history[1].who, "Grace");
    EXPECT_EQ(now.history[1].date, "2027-01-02");
    EXPECT_EQ(now.history[1].values.at(0), (std::array<std::string, 3>{"air-cut test", "confirmed", "failed: X went the wrong way"}));
    const auto blocking = cam::blockers(now);
    ASSERT_EQ(blocking.size(), 1U);
    EXPECT_EQ(blocking[0].reason, "failed: X went the wrong way (Grace, 2027-01-02)");
    EXPECT_FALSE(bytes_of(space.path("machines-earlier/mill@1.json")).empty());

    // Put right and tested again, it is shared as the next version, and nobody has to be asked.
    EXPECT_EQ(cam::short_text(cam::blockers(grace.machine())), "air cut not confirmed yet");
    prove(grace.machine());
    const auto answer = grace.tell("share", {{"who", text("Grace")}});
    EXPECT_FALSE(answer.member("newer"));
    EXPECT_FALSE(answer.member("refusal"));
    EXPECT_EQ(in_space(space).version, 3);
    EXPECT_TRUE(cam::blockers(in_space(space)).empty());
}

// trace: R-CAM-030.TC-9, C13
TEST(machine_setup, a_bad_test_never_replaces_what_somebody_else_shared_and_says_when_nobody_is_warned) {
    const Temporary space;
    share_mill(space);
    Retest grace(space), joan(space);
    auto &other = joan.machine();
    set(other, "travel.x", "320");
    prove(other);
    EXPECT_FALSE(joan.tell("share", {{"who", text("Joan")}}).member("refusal"));
    const auto bytes = bytes_of(space.path("machines/mill.json"));
    grace.report(false);
    EXPECT_NE(grace.said().find("The others are not warned"), std::string::npos) << grace.said();
    EXPECT_NE(grace.said().find("Joan"), std::string::npos) << grace.said();
    EXPECT_EQ(bytes_of(space.path("machines/mill.json")), bytes);

    // The same when the folder cannot be written to.
    const Temporary closed;
    share_mill(closed);
    Retest alone(closed);
    for (const auto *folder : {"machines", "machines-earlier"})
        std::filesystem::permissions(closed.path(folder), std::filesystem::perms::owner_write, std::filesystem::perm_options::remove);
    alone.report(false);
    EXPECT_NE(alone.said().find("The others are not warned"), std::string::npos) << alone.said();
    for (const auto *folder : {"machines", "machines-earlier"})
        std::filesystem::permissions(closed.path(folder), std::filesystem::perms::owner_write, std::filesystem::perm_options::add);
    EXPECT_TRUE(cam::blockers(in_space(closed)).empty());

    // A good test, or a machine that was never shared, says nothing of others.
    const Temporary again;
    share_mill(again);
    Retest good(again);
    good.report(true);
    EXPECT_EQ(good.said().find("others"), std::string::npos) << good.said();
    EXPECT_EQ(in_space(again).version, 1);
}

// trace: R-CAM-030.C13
TEST(machine_setup, a_bad_test_of_values_that_only_the_member_has_says_nothing_of_the_shared_ones) {
    const Temporary space;
    share_mill(space);
    Retest grace(space);
    set(grace.machine(), "travel.x", "310");
    const Temporary files;
    grace.tell("test", {{"folder", text(files.path(""))}, {"version", text("0.1")}});
    grace.report(false);
    EXPECT_NE(grace.said().find("The others are not warned"), std::string::npos) << grace.said();
    EXPECT_TRUE(cam::blockers(in_space(space)).empty());
}

// trace: R-CAM-030.TC-10, C14
TEST(machine_setup, a_bad_result_that_cannot_be_saved_still_stops_the_machine) {
    const Temporary space;
    share_mill(space);
    Retest grace(space);
    const auto stored = [&] { return *cam::find(cam::load_machines(space.path(""), grace.member().path("")).machines, "mill"); };
    EXPECT_TRUE(cam::blockers(stored()).empty());
    const auto folder = grace.member().path("machines");
    std::filesystem::permissions(folder, std::filesystem::perms::owner_write, std::filesystem::perm_options::remove);
    const auto refusal = word(grace.report(false), "refusal");
    EXPECT_NE(refusal.find("not ready"), std::string::npos) << refusal;
    EXPECT_NE(refusal.find("until HackCAD is closed"), std::string::npos) << refusal;
    EXPECT_FALSE(cam::blockers(stored()).empty()) << "the file still has it as ready";
    EXPECT_EQ(cam::load_machines(space.path(""), grace.member().path("")).machines.size(), 2U);
    std::filesystem::permissions(folder, std::filesystem::perms::owner_write, std::filesystem::perm_options::add);
    EXPECT_FALSE(grace.tell("keep", {}).member("refusal"));
    EXPECT_FALSE(cam::blockers(stored()).empty());
    prove(grace.machine());
    EXPECT_FALSE(grace.tell("keep", {}).member("refusal"));
    EXPECT_TRUE(cam::blockers(stored()).empty());
}

// trace: R-CAM-030.TC-9, C13
TEST(machine_setup, a_bad_test_of_somebody_else_stops_an_own_version_until_its_member_tests_it_anew) {
    const Temporary space;
    share_mill(space);
    Retest grace(space), joan(space), other(space); // each has an own version from now on, and a test file that is not reported
    set(other.machine(), "travel.x", "290");
    prove(other.machine());
    other.tell("keep", {});
    EXPECT_TRUE(joan.again().empty());
    EXPECT_TRUE(other.again().empty());
    const auto key = cam::trial_key_of(joan.machine()), content = cam::content_of(joan.machine());
    grace.report(false);

    const std::string why = "failed: X went the wrong way (Grace, 2027-01-02)";
    for (auto *one : {&joan, &other}) {
        const auto blocking = one->again();
        ASSERT_EQ(blocking.size(), 1U);
        EXPECT_EQ(blocking[0].name, "air cut");
        EXPECT_EQ(blocking[0].reason, why);
        EXPECT_EQ(one->machine().air_cut, "confirmed") << "what was seen on the machine stays";
    }
    EXPECT_EQ(cam::trial_key_of(joan.machine()), key);
    EXPECT_EQ(cam::content_of(joan.machine()), content);
    EXPECT_EQ(cam::short_text(grace.again()), "air cut not confirmed yet"); // her own test, not that of somebody else

    // A test file from before tells nothing of what the other one saw.
    EXPECT_EQ(word(joan.report(true), "outcome"), "confirmed");
    EXPECT_NE(joan.said().find("It is still not ready"), std::string::npos) << joan.said();
    ASSERT_EQ(joan.again().size(), 1U);
    EXPECT_EQ(bytes_of(joan.member().path("machines/mill.json")).find("spaceFailure"), std::string::npos);

    // Put right in the space, which says nothing of a version that somebody has beside it.
    prove(grace.machine());
    grace.tell("share", {{"who", text("Grace")}});
    EXPECT_TRUE(cam::blockers(in_space(space)).empty());
    ASSERT_EQ(joan.again().size(), 1U);
    EXPECT_EQ(joan.machine().axes[0].direction, 1);
    EXPECT_EQ(joan.again()[0].reason, why);

    // An own test from now on does.
    joan.test();
    EXPECT_EQ(cam::short_text(joan.again()), "air cut not confirmed yet");
    EXPECT_EQ(word(joan.report(true), "outcome"), "confirmed");
    EXPECT_EQ(joan.said().find("still not ready"), std::string::npos) << joan.said();
    EXPECT_TRUE(joan.again().empty());
    ASSERT_EQ(other.again().size(), 1U);
}

// trace: R-CAM-030.C13
TEST(machine_setup, a_second_bad_test_of_a_stopped_machine_does_not_say_that_the_others_can_still_use_it) {
    const Temporary space;
    share_mill(space);
    Retest grace(space), joan(space);
    grace.report(false);
    joan.report(false);
    EXPECT_EQ(joan.said().find("can still make files"), std::string::npos) << joan.said();
    EXPECT_NE(joan.said().find("is not ready any more"), std::string::npos) << joan.said();
    EXPECT_EQ(in_space(space).version, 2);
}

// trace: R-CAM-030.TC-8, C12
TEST(machine_setup, a_test_that_nobody_reported_is_said_of_a_ready_machine) {
    const Temporary space;
    share_mill(space);
    EXPECT_FALSE(cam::untested(in_space(space)));
    Retest grace(space);
    const auto doubt = cam::untested(grace.machine()).value_or("");
    EXPECT_NE(doubt.find("Air-cut test " + grace.machine().air_cut_test), std::string::npos) << doubt;
    EXPECT_NE(doubt.find("never reported"), std::string::npos) << doubt;
    EXPECT_TRUE(cam::blockers(grace.machine()).empty());
    grace.report(true);
    EXPECT_FALSE(cam::untested(grace.machine()));
}

// trace: R-CAM-029.V1, R-CAM-030.C1, C7
TEST(machine_setup, the_c_interface_takes_a_machine_from_nothing_to_ready) {
    const Temporary member, folder;
    auto answer = ask({{"action", text("new")}});
    for (const auto *field : {"units", "spindle.control", "fileMode", "zRemeasure", "probe", "circuitBoards"})
        EXPECT_GE(list(*answer.member("fields")->member(field), "choices").size(), 2U) << field; // a question without answers cannot be answered
    const auto on = [&](const char *action, json::Object more) {
        more.emplace("action", text(action));
        more.emplace("machine", *answer.member("machine"));
        more.emplace("member", text(member.path("")));
        more.emplace("date", text(TODAY));
        answer = ask(std::move(more));
    };
    on("set", {{"values", {json::Object{{"travel.x", text("11.8")}, {"units", text("in")}, {"name", text("Mill")}, {"travel.y", text("1")}}}}});
    EXPECT_EQ(word(*answer.member("fields")->member("travel.x"), "other"), "299.72 mm"); // the units that were chosen at the same time
    EXPECT_FALSE(answer.member("problems")->member("travel.y"));
    on("test", {{"folder", text(folder.path(""))}});
    EXPECT_TRUE(answer.member("refusal"));
    EXPECT_TRUE(folder.names().empty());
    on("set", {{"values", {json::Object{{"travel.y", text("8")}, {"travel.z", text("3")}, {"feed.xy", text("40")}, {"feed.z", text("20 in/min")}, {"spindle.lowest", text("5000")}, {"spindle.highest", text("9000")}, {"spindle.control", text("gcode")}, {"fileMode", text("bit")}}}}});
    EXPECT_EQ(json::write(*answer.member("problems")), "{}");
    on("test", {{"folder", text(folder.path(""))}, {"version", text("0.1")}});
    EXPECT_FALSE(answer.member("refusal"));
    ASSERT_EQ(folder.names().size(), 1U);
    const auto old = folder.names().front();
    EXPECT_FALSE(answer.member("earlier"));
    const auto number_of = [&] { return word(*answer.member("machine"), "airCutTest"); };
    const auto first = number_of();
    EXPECT_EQ(old, "mill-AIRCUT-" + first + ".nc");
    on("test", {{"folder", text(folder.path(""))}, {"version", text("0.1")}});
    EXPECT_EQ(json::write(*answer.member("earlier")), "[\"" + old + "\"]");
    EXPECT_EQ(folder.names().size(), 2U);
    EXPECT_NE(number_of(), first);
    const auto report = [&](const std::string &number, bool right) {
        on("report", {{"who", text("Ada")}, {"report", {json::Object{{"test", text(number)}, {"x", {right}}, {"y", {true}}, {"z", {true}}, {"round", {true}}, {"width", {50.2}}, {"depth", {49.9}}, {"height", {20.1}}}}}});
    };
    report(first, false);
    EXPECT_EQ(word(answer, "outcome"), "refused");
    report(number_of(), true);
    EXPECT_EQ(word(answer, "outcome"), "confirmed");
    EXPECT_TRUE(list(answer, "open").empty());
    EXPECT_TRUE(cam::blockers(*cam::find(cam::load_machines("", member.path("")).machines, "mill")).empty());
    // A later test can take that away again.
    on("test", {{"folder", text(folder.path(""))}, {"version", text("0.1")}});
    on("report", {{"report", {json::Object{{"test", text(number_of())}, {"tooFar", {true}}}}}});
    EXPECT_EQ(word(answer, "outcome"), "units");
    EXPECT_FALSE(cam::blockers(*cam::find(cam::load_machines("", member.path("")).machines, "mill")).empty());
    const char *none = nullptr;
    EXPECT_EQ(hc_set_up_machine(R"({"action":"fly"})", &none), HC_BAD_ARGUMENT);
}
