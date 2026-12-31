// Everything that keeps the files of a job away, each on its own and all at once (R-CAM-023).
#include "post_work.h"

#include "core/cam/turn.h"
#include "round_bits.h"
#include "shaped_parts.h"
#include "strips.h"

#include <functional>
#include <limits>
#include <set>
#include <string>
#include <utility>
#include <vector>

using namespace cam_work;

namespace {

/** One pocket, simulated and confirmed, so that nothing is in the way of it. */
struct Good : Post {
    explicit Good(Lies lies = {.margin = 10}) : Post(shaped(60, 40, 12, {{box(10, 10, 50, 30), -4}}), lies) { add("pocket", floors(), flat(6, 20)).name = "Pocket"; }
    cam::Operation &first() { return work.setups[0].operations[0]; }
};

/** A sentence for a member: it starts like one, ends like one, and has nothing of the program in it. */
void expect_plain(const cam::Reason &reason) {
    EXPECT_FALSE(reason.code.empty());
    EXPECT_TRUE(!reason.text.empty() && std::string(".?").find(reason.text.back()) != std::string::npos) << reason.text;
    for (const std::string word : {"operation-", "setup-", "_", "nan", "inf", ".."})
        EXPECT_EQ(reason.text.find(word), std::string::npos) << reason.text;
}

void expect_free(const cam::Posting &posting) {
    EXPECT_EQ(reasons_of(posting), "");
    EXPECT_FALSE(posting.files.empty());
}

/** Refused for this and for nothing else. */
void expect_only(const cam::Posting &posting, const std::string &code, const std::string &words) {
    expect_refused(posting, code, words);
    for (const auto &one : posting.reasons) {
        expect_plain(one);
        EXPECT_EQ(one.code, code) << one.text;
    }
}

} // namespace

// trace: R-CAM-023/TC-1, R-CAM-023.C1
TEST(refused, a_job_without_a_simulation_of_what_it_is_now) {
    Good job;
    job.work.machine = {job.machine.id, job.machine.name};
    job.hold();
    expect_only(job.post(), "no_simulation", "Simulate it first");
    EXPECT_FALSE(cam::post(*job.document().snapshot(), job.work, {job.machine}, nullptr, {}).reasons.empty());

    job.ready();
    expect_free(job.post());
    // Stopped at 90 %.
    double done = 0;
    const auto good = job.proof;
    const auto stopped = cam::simulate(job.program(job.machine), {.cell = 0.5, .progress = [&](double part) { done = part; }, .stop = [&] { return done >= 0.9; }});
    job.proof.outcome = stopped.outcome;
    job.proof.findings = stopped.findings;
    expect_only(job.post(), "no_simulation", "to its end");

    // The stock is 1 mm thicker than in the simulation.
    Good thicker({.margin = 10, .above = 1});
    thicker.ready();
    expect_free(thicker.post());
    thicker.proof = good;
    expect_only(thicker.post(), "old_simulation", "Simulate again");
    job.proof = good;
    expect_free(job.post());
}

/** Whatever is changed after the simulation: no file comes out until it was simulated again. */
// trace: R-CAM-023/TC-1, R-CAM-023.C1
TEST(refused, whatever_was_changed_after_the_simulation) {
    const std::vector<std::pair<std::string, std::function<void(Good &)>>> changes{
        {"the depth", [](Good &job) { job.first().settings.insert_or_assign("depth", num(3)); }},
        {"the feed", [](Good &job) { job.first().settings.insert_or_assign("feed", num(900)); }},
        {"the speed", [](Good &job) { job.first().settings.insert_or_assign("spindleSpeed", num(15000)); }},
        {"the bit", [](Good &job) { job.work.tools[0].bit->diameter = 5; }},
        {"how far the bit sticks out", [](Good &job) { job.work.tools[0].bit->reach = 21; }},
        {"the place of the zero", [](Good &job) { job.work.zero.place = "center"; }},
        {"the side of the zero", [](Good &job) { job.work.zero.top = false; }},
        {"a clamp", [](Good &job) { job.work.setups[0].holding = {.kind = "clamps", .clamps = {{.x = -40, .y = 5, .width = 38, .depth = 20, .height = 30}}}; }},
        {"which side is up", [](Good &job) { job.work.setups[0].flip = "z"; }},
        {"another cut", [](Good &job) { job.add("contour", job.walls(), flat(6, 20), cutting({{"tabs", tabs(4, 6, 2)}})); }},
        {"the travel", [](Good &job) { job.machine.travel[0] = 700; }},
        {"the way an axis counts", [](Good &job) { job.machine.axes[1].direction = -job.machine.axes[1].direction; }},
        {"the scale of an axis", [](Good &job) { job.machine.axes[0].scale = 1.01; }},
        {"how fast the machine cuts", [](Good &job) { job.machine.feed_xy = 800; }},
        {"another machine of the same name", [](Good &job) { job.machine.travel = {500, 500, 90}; }},
    };
    for (const auto &[name, change] : changes) {
        SCOPED_TRACE(name);
        Good job;
        job.ready(1);
        expect_free(job.post());
        change(job);
        job.hold(); // only the simulation is old
        const auto posting = job.post();
        expect_refused(posting, "old_simulation", "changed after it was simulated");
        job.ready(1);
        EXPECT_FALSE(has(job.post(), "old_simulation"));
    }
}

/** The proof of another job, or one that somebody made to look like a passed one, is none. */
TEST(refused, a_proof_that_is_not_of_these_moves) {
    Good job, other;
    other.first().settings.insert_or_assign("depth", num(2));
    other.ready();
    job.ready();
    const auto good = job.proof;
    job.proof = other.proof;
    expect_refused(job.post(), "old_simulation");
    job.proof = good;
    job.proof.fingerprint = other.proof.fingerprint; // the same job, planned to other moves
    expect_refused(job.post(), "old_simulation");
    job.proof = good;
    job.proof.outcome = cam::Simulation::Outcome::findings; // and nothing in the list
    expect_refused(job.post(), "old_simulation");
    job.proof = good;
    job.proof.playback.reset(); // nothing to look for the zero in
    expect_refused(job.post(), "old_simulation");
}

// trace: R-CAM-023/TC-2, R-CAM-023.C2
TEST(refused, a_finding_in_any_setup_keeps_all_files_away) {
    Post job(shaped(60, 40, 12, {{box(10, 10, 50, 30), -4}}), {.margin = 14, .above = 1, .under = 1});
    job.add("pocket", job.floors(), flat(6, 20)).name = "Pocket";
    job.turn("x");
    job.add("face", {}, flat(12, 20)).name = "Skim";
    job.work.setups[1].pins = cam::new_pins(*job.document().snapshot(), job.work, 1, 3).pins;
    job.ready();
    expect_free(job.post());
    const auto good = job.proof;
    using enum cam::Trouble;
    for (const auto kind : {gouge, uncut, rapid, too_short, clamp, travel})
        for (const std::size_t setup : {0U, 1U}) {
            job.proof = good;
            job.proof.outcome = cam::Simulation::Outcome::findings;
            job.proof.findings = {{.kind = kind, .setup = setup, .operation = 0, .moment = 12.5, .text = "The bit goes 1 mm too deep"}};
            const auto posting = job.post();
            const std::string where = setup == 0 ? "Pocket in setup A" : "Skim in setup B";
            expect_only(posting, "finding", where + ": The bit goes 1 mm too deep.");
            ASSERT_EQ(posting.reasons.size(), 1U);
            EXPECT_EQ(posting.reasons[0].setup, job.work.setups[setup].id);
            EXPECT_EQ(posting.reasons[0].operation, job.work.setups[setup].operations[0].id);
            EXPECT_EQ(posting.reasons[0].moment, 12.5);
        }
}

/** A clamp that the bit runs into, found by the simulation itself. */
// trace: R-CAM-023/TC-2
TEST(refused, a_clamp_in_the_way) {
    Good job;
    job.add("contour", job.walls(), flat(6, 20), cutting({{"tabs", tabs(4, 6, 2)}})).name = "Outline";
    job.ready();
    expect_free(job.post());
    job.work.setups[0].holding = {.kind = "clamps", .clamps = {{.x = 1, .y = 10, .width = 8, .depth = 20, .height = 30}}};
    job.ready();
    expect_refused(job.post(), "finding", "Outline in setup A");
}

// trace: R-CAM-023/TC-3, R-CAM-023.C3, R-CAM-023.C4
TEST(refused, a_machine_that_is_not_set_up_names_every_value) {
    Good job;
    job.ready();
    const auto good = job.machine;
    job.machine.travel = {};
    job.machine.feed_xy.reset();
    job.machine.feed_z.reset();
    job.machine.lowest.reset();
    job.machine.highest.reset();
    job.machine.dialect.blocks.erase("bit_change");
    job.ready();
    auto posting = job.post();
    std::set<std::string> named;
    for (const auto &one : posting.reasons)
        if (one.code == "machine_not_ready") {
            expect_plain(one);
            named.insert(one.value);
        }
    for (const std::string value : {"travel X", "travel Y", "travel Z", "bit-change block"})
        EXPECT_TRUE(named.contains(value)) << value;
    EXPECT_GE(named.size(), 7U) << reasons_of(posting);
    EXPECT_TRUE(posting.files.empty());

    job.machine = good;
    job.machine.dialect.blocks.erase("bit_change");
    job.ready();
    expect_only(job.post(), "machine_not_ready", "have not been set up");
}

/** Each value that a machine can lack, on its own. */
// trace: R-CAM-023.C3
TEST(refused, one_unknown_value_of_the_machine_is_enough) {
    const std::vector<std::pair<std::string, std::function<void(cam::Machine &)>>> gaps{
        {"travel X", [](cam::Machine &machine) { machine.travel[0].reset(); }},
        {"travel Y", [](cam::Machine &machine) { machine.travel[1].reset(); }},
        {"travel Z", [](cam::Machine &machine) { machine.travel[2].reset(); }},
        {"travel not a number", [](cam::Machine &machine) { machine.travel[2] = std::numeric_limits<double>::quiet_NaN(); }},
        {"travel 0", [](cam::Machine &machine) { machine.travel[2] = 0; }},
        {"feed", [](cam::Machine &machine) { machine.feed_xy.reset(); }},
        {"plunge feed", [](cam::Machine &machine) { machine.feed_z.reset(); }},
        {"lowest speed", [](cam::Machine &machine) { machine.lowest.reset(); }},
        {"highest speed", [](cam::Machine &machine) { machine.highest.reset(); }},
        {"scale 0", [](cam::Machine &machine) { machine.axes[2].scale = 0; }},
        {"direction 0", [](cam::Machine &machine) { machine.axes[2].direction = 0; }},
        {"bit change", [](cam::Machine &machine) { machine.dialect.blocks.erase("bit_change"); }},
    };
    for (const auto &[name, gap] : gaps) {
        SCOPED_TRACE(name);
        Good job;
        job.ready(1);
        const auto good = job.proof;
        gap(job.machine);
        for (const bool again : {false, true}) {
            if (again)
                job.ready(1);
            expect_refused(job.post(), "machine_not_ready");
            expect_refused(job.post(true), "machine_not_ready");
        }
    }
    Good job;
    job.ready(1);
    EXPECT_TRUE(has(cam::post(*job.document().snapshot(), job.work, {}, &job.proof, {}), "machine_missing", "not in the list of machines"));
}

// trace: R-CAM-023/TC-4, R-CAM-023.C5, R-CAM-023.C6
TEST(refused, an_operation_that_cannot_be_cut_is_named) {
    const std::vector<std::pair<std::string, std::function<void(Good &)>>> gaps{
        {"no bit", [](Good &job) { job.first().tool.clear(); }},
        {"a bit that is not in the job", [](Good &job) { job.first().tool = "gone"; }},
        {"a bit without its size", [](Good &job) { job.work.tools[0].bit.reset(); }},
        {"a bit that is too wide", [](Good &job) { job.work.tools[0].bit->diameter = 25; }},
        {"a bit that is too short", [](Good &job) { job.work.tools[0].bit->reach = job.work.tools[0].bit->cutting_length = 1; }},
        {"no face", [](Good &job) { job.first().geometry.clear(); }},
        {"a feed of 0", [](Good &job) { job.first().settings.insert_or_assign("feed", num(0)); }},
        {"a feed that is no number", [](Good &job) { job.first().settings.insert_or_assign("feed", num(std::numeric_limits<double>::quiet_NaN())); }},
        {"a plunge feed under 0", [](Good &job) { job.first().settings.insert_or_assign("plungeFeed", num(-100)); }},
        {"a speed without an end", [](Good &job) { job.first().settings.insert_or_assign("spindleSpeed", num(std::numeric_limits<double>::infinity())); }},
    };
    for (const auto &[name, gap] : gaps) {
        SCOPED_TRACE(name);
        Good job;
        job.ready(1);
        gap(job);
        for (const bool again : {false, true}) {
            if (again)
                job.ready(1);
            const auto posting = job.post();
            EXPECT_TRUE(posting.files.empty());
            EXPECT_TRUE(has(posting, "operation", "Pocket") || has(posting, "number", "Pocket in setup A")) << reasons_of(posting);
            for (const auto &one : posting.reasons)
                expect_plain(one);
        }
    }
}

/** The machine was made slower after the job was simulated. */
// trace: R-CAM-023/TC-4, R-CAM-023.C6
TEST(refused, a_machine_that_became_slower) {
    Good job;
    job.ready();
    job.machine.feed_xy = 500;
    expect_refused(job.post(), "old_simulation");
    job.ready();
    const auto posting = job.post();
    expect_free(posting);
    // The path was planned anew with what the machine can do.
    for (const auto &motion : run_file(posting.files[0], job.program(job.machine), job.machine, 0, false).motions)
        EXPECT_LE(motion.feed, 500);
}

// trace: R-CAM-023/TC-5, R-CAM-023.C7
TEST(refused, pins_and_grip_are_two_reasons) {
    Post job(shaped(60, 40, 12, {{box(10, 10, 50, 30), -4}}), {.margin = 14, .above = 1, .under = 1});
    job.add("pocket", job.floors(), flat(6, 20)).name = "Pocket";
    job.turn("x");
    job.add("face", {}, flat(12, 20)).name = "Skim";
    job.work.setups[1].pins = cam::new_pins(*job.document().snapshot(), job.work, 1, 3).pins;
    job.ready();
    expect_free(job.post());

    auto held = job.work;
    job.work.setups[0].holding.confirmed.clear();
    expect_only(job.post(), "grip", "Nobody has confirmed what holds the blank in setup A");
    job.work = held;
    // Another way to hold it: the confirmation was for the one before.
    job.work.setups[0].holding.kind = held.setups[0].holding.kind == "tape" ? "vacuum" : "tape";
    EXPECT_TRUE(has(job.post(), "grip", "setup A"));

    job.work = held;
    job.work.setups[1].pins[0].x -= 25.4;
    job.work.setups[0].holding.confirmed.clear();
    const auto both = job.post();
    EXPECT_TRUE(has(both, "pins")) << reasons_of(both);
    EXPECT_TRUE(has(both, "grip")) << reasons_of(both);
    EXPECT_TRUE(both.files.empty());

    job.work.setups[1].pins.clear();
    job.ready();
    EXPECT_FALSE(job.post().reasons.empty()) << "nothing keeps the blank in its place when it is turned over";
}

/** A setup in which nothing is cut would be a step that the sheet names and no file has. */
TEST(refused, a_setup_that_is_skipped) {
    Post job(shaped(60, 40, 12, {{box(10, 10, 50, 30), -4}}), {.margin = 14, .above = 1, .under = 1});
    job.add("face", {}, flat(12, 20)).name = "Skim";
    job.turn("x");
    job.add("contour", job.walls(), flat(6, 20), cutting({{"tabs", tabs(4, 6, 2)}})).name = "Outline";
    job.work.setups[1].pins = cam::new_pins(*job.document().snapshot(), job.work, 1, 3).pins;
    job.ready();
    expect_free(job.post());
    job.work.setups[0].operations[0].on = false;
    job.ready();
    expect_refused(job.post(), "empty_setup", "Setup A has nothing to cut");
    job.work.setups[0].operations.clear();
    job.ready();
    expect_refused(job.post(), "empty_setup", "Setup A has nothing to cut");
}

// trace: R-CAM-040/TC-16
TEST(refused, a_blank_of_a_thickness_that_is_not_certain) {
    Strips mill(3, {.margin = 14, .above = 3, .under = 2});
    mill.clear(0, "Left");
    mill.clear(1, "Middle");
    mill.turn("x");
    mill.add("face", {}, flat(12)).name = "Skim";
    if (!mill.left().doubt) { // on a wide margin the blank lies on its frame
        mill.work.setups[0].operations.push_back(mill.work.setups[0].operations[0]);
        mill.go(0);
        auto &outline = mill.add("contour", mill.walls(), flat(6), cutting({{"tabs", tabs(0, 6, 2)}}));
        outline.name = "Outline";
        mill.work.setups[0].operations.erase(mill.work.setups[0].operations.end() - 2);
        mill.go(1);
    }
    ASSERT_TRUE(mill.left().doubt);
    const auto machine = known_machine();
    mill.work.machine = {machine.id, machine.name};
    auto proof = prove(*mill.document().snapshot(), mill.work, machine);
    for (const bool dry_run : {true, false})
        expect_refused(cam::post(*mill.document().snapshot(), mill.work, {machine}, &proof, {.dry_run = dry_run}), "thickness", "Measure the blank before setup B");
}

/** Nothing that somebody asks for makes a reason go away, and every reason comes at once. */
// trace: R-CAM-023.C8, R-CAM-023.C10
TEST(refused, all_reasons_come_at_once_and_every_time) {
    Good job;
    job.work.machine = {job.machine.id, job.machine.name};
    job.machine.travel[2].reset();
    job.first().settings.insert_or_assign("feed", num(-1));
    const auto first = job.post();
    for (const std::string code : {"grip", "number", "no_simulation", "machine_not_ready"})
        EXPECT_TRUE(has(first, code)) << code << "\n" << reasons_of(first);
    for (const bool dry_run : {true, false}) {
        const auto again = job.post(dry_run);
        EXPECT_EQ(reasons_of(again), reasons_of(first));
        EXPECT_TRUE(again.files.empty());
    }
    int asked = 0;
    const auto stopped = cam::post(*job.document().snapshot(), job.work, {job.machine}, &job.proof, {}, [&] { return ++asked > 0; });
    EXPECT_TRUE(stopped.stopped || !stopped.reasons.empty());
    EXPECT_TRUE(stopped.files.empty());
}

// trace: R-CAM-026/TC-2
TEST(refused, without_the_commands_for_a_change_nothing_is_written_for_one_bit_or_three) {
    for (const int bits : {1, 3}) {
        Post job(shaped(90, 40, 12, {{box(5, 5, 25, 35), -4}, {box(35, 5, 55, 35), -5}, {box(65, 5, 85, 35), -6}}), {.margin = 10});
        const auto all = job.floors();
        for (int i = 0; i < bits; ++i)
            job.add("pocket", {all[static_cast<std::size_t>(i)]}, flat(6 - i, 20));
        job.machine.dialect.blocks.erase("bit_change");
        job.ready(1);
        const auto posting = job.post();
        expect_only(posting, "machine_not_ready", "The bit-change commands of");
        EXPECT_EQ(reasons_of(posting).find("M6"), std::string::npos);
        job.machine.dialect.blocks["bit_change"] = "   ";
        job.ready(1);
        EXPECT_TRUE(job.post().files.empty());
        EXPECT_FALSE(job.post().reasons.empty());
    }
}

/** One job with every kind of cut there is; the file has only what the plainest controller knows. */
// trace: R-CAM-025/TC-2, R-CAM-025.C5, R-CAM-025.C6, R-CAM-025.C11
TEST(refused, no_command_that_the_template_does_not_know) {
    auto steps = shaped(100, 60, 12, {{box(60, 10, 90, 30), -4}});
    steps.push_back(drawings::hole("countersink", R"("M5")", drawings::THROUGH, {{20, 20}, {40, 20}}));
    Post job(steps, {.margin = 10, .above = 1, .zero_on_top = false});
    const auto v_bit = round_bit("v_bit", 12, 20, 90);
    job.add("face", {}, flat(12, 30));
    job.add("spot", job.round(), v_bit);
    job.add("peck_drill", job.round(), drill(5.5, 30));
    job.add("bore", job.round(), flat(3, 30));
    job.add("countersink", job.round(kernel::Form::cone), round_bit("countersink", 20, 30, 90));
    job.add("pocket", job.floors(), flat(6, 30));
    job.add("engrave", job.floors(), v_bit, cutting(), {{"line", num(1)}});
    job.add("contour", job.walls(), flat(6, 30), cutting({{"tabs", tabs(4, 6, 2)}}));
    for (const auto &[controller, dry_run] : {std::pair("grbl", false), std::pair("grbl", true), std::pair("", false), std::pair("", true)}) {
        job.machine.dialect.controller = controller;
        job.ready();
        if (job.proof.outcome == cam::Simulation::Outcome::findings) { // only the words of the file count here
            RecordProperty("findings", static_cast<int>(job.proof.findings.size()));
            job.proof.outcome = cam::Simulation::Outcome::passed;
            job.proof.findings.clear();
        }
        const auto posting = job.post(dry_run);
        ASSERT_EQ(posting.files.size(), 1U) << reasons_of(posting);
        std::set<std::string> known{"G0", "G1", "G2", "G3", "G4", "G17", "G20", "G21", "G54", "G90", "G94", "M0", "M3", "M5", "M2"};
        if (job.machine.dialect.controller == "grbl")
            known.insert("G91.1");
        std::string text = posting.files[0].text, bare;
        int deep = 0;
        for (const char sign : text) {
            deep += sign == '(';
            if (deep == 0)
                bare += sign;
            deep -= sign == ')';
        }
        std::set<std::string> found;
        for (std::size_t i = 0; i < bare.size(); ++i)
            if (bare[i] == 'G' || bare[i] == 'M') {
                const auto end = bare.find_first_not_of("0123456789.", i + 1);
                found.insert(bare.substr(i, end - i));
            } else {
                EXPECT_NE(std::string("XYZIJFSP0123456789.- \n").find(bare[i]), std::string::npos) << bare[i];
            }
        for (const auto &word : found)
            EXPECT_TRUE(known.contains(word)) << word;
        EXPECT_TRUE(found.contains("G3") || found.contains("G2"));
        expect_same_moves(posting, job.program(job.machine), job.machine, dry_run);
    }
}
