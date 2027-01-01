#include "core/cam/air_cut.h"

#include "core/cam/gcode_course.h"
#include "core/cam/gcode_header.h"
#include "core/cam/gcode_reader.h"
#include "core/cam/gcode_writer.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;

constexpr std::array<const char *, 3> AXIS_NAMES{"X", "Y", "Z"};
/** Whether something keeps a job from the machine and not this test: what it only needs for a bit change, and the test itself. */
bool is_only_for_jobs(const Blocker &one) { return one.name == "air cut" || one.name == "bit-change block"; }

/** One operation around the zero of a blank as high as it takes for the test to go sideways at AIR_HIGH, so that everything else is as in a job. */
Program program_of(const Machine &machine) {
    constexpr double HALF = AIR_SIDE / 2;
    Planned test{.id = "air-cut", .name = "Air-cut test", .type = "contour", .bit = {}, .path = {}};
    test.bit.name = "no bit";
    PlannedSetup setup{.id = "air-cut", .name = "A", .frame = {}};
    setup.operations.push_back(std::move(test));
    Program program{.blank = {{-HALF, -HALF, 0}, {HALF, HALF, AIR_HIGH - SAFE_ABOVE}}, .part = {}, .setups = {}, .limits = {}, .machine = machine.name};
    program.setups.push_back(std::move(setup));
    program.travel = machine.travel;
    return program;
}

// trace: R-CAM-030.C1
/** Down over a corner, round the square, along its left side to the circle in it, round that, and up. */
std::vector<Step> steps_for(const Machine &machine, double high) {
    constexpr double HALF = AIR_SIDE / 2;
    const double feed = std::min({AIR_FEED, *machine.feed_xy, *machine.feed_z});
    std::vector<Step> steps;
    Point at{-HALF, -HALF};
    double z = high;
    const auto go = [&](Motion motion, Point to, double down_to, double sweep = 0) {
        steps.push_back({.number = static_cast<int>(steps.size()) + 1, .from = at, .from_z = z, .move = {.motion = motion, .to = to, .z = down_to, .sweep = sweep}, .speed = feed / 60});
        at = to;
        z = down_to;
    };
    go(Motion::plunge, at, AIR_LOWEST);
    for (const auto corner : {Point{HALF, -HALF}, Point{HALF, HALF}, Point{-HALF, HALF}, Point{-HALF, -HALF}, Point{-HALF, 0}})
        go(Motion::cut, corner, AIR_LOWEST);
    go(Motion::cut, at, AIR_LOWEST, 2 * std::numbers::pi);
    go(Motion::plunge, at, high);
    return steps;
}

/** What the file of a machine has to do. */
struct Test {
    explicit Test(const Machine &machine) : program(program_of(machine)), steps(steps_for(machine, safe_height(program, 0))), course{.program = program, .steps = steps, .machine = machine, .dry_run = true, .name = plain(machine.name), .air_cut = true}, whole{.setup = 0, .first = 0, .last = steps.size()} {}
    Test(const Test &) = delete;
    Test &operator=(const Test &) = delete;

    Program program;
    std::vector<Step> steps;
    Course course; ///< Refers to the two.
    FilePart whole;
};

// trace: R-CAM-030.C1
std::vector<std::string> heading_for(const Machine &machine, const std::string &number, const std::string &date, const std::string &version) {
    std::vector<std::string> lines;
    const auto whole = [](double value) { return stock::decimals(std::round(value)); };
    const std::string seconds = whole(AIR_FIRST / std::min({AIR_FIRST_FEED, *machine.feed_xy, *machine.feed_z}) * 60), wait = whole(AIR_FIRST_WAIT);
    for (const auto &one : {"AIR-CUT TEST " + number + " of the machine " + machine.name + ". This is not a job.",
                            std::string("The spindle stays OFF and no bit is fitted. A pen in its place draws the square."),
                            std::string("Units: ") + (machine.units == "in" ? "inches, G20. Lengths in these lines are in mm." : "millimeters, G21."),
                            std::string("Move X, Y and Z to about the middle of their travel first and set the zero there."),
                            std::string("Then measure the free room with a ruler from its tip, whatever HackCAD has as the travel: 60 mm each way along X and Y, 45 mm up and 30 mm down."),
                            std::string("Do not run it with less than 30 mm in any direction. Between the two, be ready to stop."),
                            std::string("Keep a hand on the emergency stop."),
                            "1. Z goes up 1 mm in about " + seconds + " seconds, X goes right 1 mm and Y goes back 1 mm. After each it stands still for " + wait + " seconds. Then it holds at stop 1.",
                            std::string("STOP AT ONCE if one goes the wrong way, goes much farther than 1 mm, or does not stand still after the first millimeter."),
                            std::string("2. Z goes up 4 mm, X goes right 4 mm and Y goes back 4 mm. It holds at stop 2. Measure: each is now 5 mm from the zero. End the test if one is more than 6 mm. Read the height of Z."),
                            std::string("3. Z goes up 20 mm. It holds at stop 3. Read the height of Z again. If it is 20 mm higher, lay a board with paper under the pen, 15 mm below its tip."),
                            std::string("4. It goes to the front-left corner. Z goes down 15 mm. It draws a 50 mm square and a 50 mm circle in it, 10 mm above the zero. Z goes up 15 mm. Nothing stops in between: measure the square only after the end of the file."),
                            std::string("At a stop it stands still until you press resume. Take your hands away first. If it moves on by itself at a stop, stop it."),
                            "Written " + date + " by HackCAD " + version})
        say(lines, plain(one));
    return lines;
}

/** Whether the test was stopped, so that there may be nothing to measure. */
bool is_stopped(const AirReport &report) { return report.too_far || std::ranges::any_of(report.right_way, [](const auto &one) { return one == false; }); }

/** What a report lacks, in a sentence. */
std::optional<std::string> lacking(const AirReport &report) {
    const bool stopped = is_stopped(report);
    if (!stopped && !std::ranges::all_of(report.right_way, [](const auto &one) { return one.has_value(); }))
        return "Say for X, Y and Z which way they moved.";
    const auto is_wrong = [&](double length) { return !std::isfinite(length) || length < 0 || (length == 0 && !stopped); };
    if (is_wrong(report.width) || is_wrong(report.depth))
        return "Type the width and the depth of the square as you measured them.";
    if (is_wrong(report.height))
        return "Type how far Z went up between stop 2 and stop 3, as you measured it.";
    if (!stopped && !report.round)
        return "Say whether the circle was round.";
    return std::nullopt;
}

/** The usual cause of lengths that are far off. The file says itself which units it is in. */
constexpr const char *STEPS_ADVICE = "The usual cause is the steps per millimeter in the settings of the controller: put those right there. The file states its units itself, so other units in HackCAD only help with a controller that ignores that.";

std::string mm(double length) { return stock::decimals(length) + " mm"; }

} // namespace

// trace: R-CAM-030.C2, R-CAM-030.C3
std::optional<std::string> refuse_air_cut(const Machine &machine) {
    std::vector<Blocker> missing;
    for (auto &one : blockers(machine))
        if (!is_only_for_jobs(one))
            missing.push_back(std::move(one));
    if (!missing.empty())
        return "There is no test file yet: " + short_text(missing) + ".";
    for (std::size_t i = 0; i < AIR_TRAVEL.size(); ++i)
        if (*machine.travel[i] < AIR_TRAVEL[i])
            return std::string("The test needs ") + mm(AIR_TRAVEL[i]) + " of travel along " + AXIS_NAMES[i] + ", and this machine has " + mm(*machine.travel[i]) + ".";
    return std::nullopt;
}

std::string air_cut_stem(const Machine &machine) { return file_slug(machine.name) + "-AIRCUT"; }

std::variant<NamedText, std::string> air_cut_file(const Machine &machine, const std::string &number, const std::string &date, const std::string &version) {
    if (auto refusal = refuse_air_cut(machine))
        return *std::move(refusal);
    const Test test(machine);
    NamedText file{.name = air_cut_stem(machine) + "-" + number + "." + machine.dialect.extension, .text = write_gcode(test.course, test.whole, heading_for(machine, number, date, version))};
    if (const auto fault = read_back(test.course, test.whole, file.text))
        return "The test file was not made. Its line " + std::to_string(fault->line) + " is not right: " + fault->text + ".";
    return file;
}

std::optional<Fault> read_air_cut(const Machine &machine, std::string_view text) {
    const Test test(machine);
    return read_back(test.course, test.whole, text);
}

AirResult report_air_cut(Machine &machine, const AirReport &report) {
    using Outcome = AirResult::Outcome;
    if (machine.air_cut_test.empty())
        return {Outcome::refused, {"Save the test file and run it first."}};
    if (machine.air_cut_of != air_cut_key(machine))
        return {Outcome::refused, {"The machine was changed after this test. Save a new test file and run that."}};
    // trace: R-CAM-030.C7
    if (report.number != machine.air_cut_test)
        return {Outcome::refused, {"That is not the number of the test file saved last for this machine. What an older file showed would correct the machine twice: run the last one, or save a new one."}};
    if (auto missing = lacking(report))
        return {Outcome::refused, {*std::move(missing)}};
    AirResult result{Outcome::confirmed};
    const auto failed = [&result](const std::string &what) { result.failure += (result.failure.empty() ? "" : ", ") + what; };
    // trace: R-CAM-030.C4
    for (std::size_t i = 0; i < machine.axes.size(); ++i)
        if (report.right_way[i] == false) {
            machine.axes[i].direction = -machine.axes[i].direction;
            result.outcome = Outcome::again;
            failed(std::string(AXIS_NAMES[i]) + " went the wrong way");
            result.sentences.push_back(std::string(AXIS_NAMES[i]) + " has been flipped. Run the test again before using this machine.");
        }
    struct Length {
        double measured, right;
        std::string begins; ///< Such as `The square was 49 mm along X`.
    };
    const std::array<Length, 3> lengths{{{report.width, AIR_SIDE, "The square was " + mm(report.width) + " along X"},
                                         {report.depth, AIR_SIDE, "The square was " + mm(report.depth) + " along Y"},
                                         {report.height, AIR_HIGH - AIR_SECOND, "Z went " + mm(report.height)}}};
    const auto off = [](const Length &one) { return one.measured == 0 ? 0 : std::abs(one.measured - one.right); }; // nothing for one that nobody could measure
    const auto part = [&](const Length &one) { return off(one) / one.right; };
    const auto worst = *std::ranges::max_element(lengths, {}, part);
    if (report.too_far || part(worst) > AIR_SCALED + 1e-9) {
        // trace: R-CAM-030.C6
        result.outcome = Outcome::units;
        failed("lengths were far off");
        if (part(worst) <= AIR_SCALED + 1e-9)
            result.sentences.emplace_back("The machine went much too far. The units are probably wrong.");
        else if (worst.right == AIR_SIDE)
            result.sentences.push_back("The square is " + mm(worst.measured) + " instead of 50 mm. The units are probably wrong.");
        else
            result.sentences.push_back("Z went " + mm(worst.measured) + " instead of 20 mm. The units are probably wrong.");
        result.sentences.emplace_back(STEPS_ADVICE);
    } else {
        // trace: R-CAM-030.C5
        for (std::size_t i = 0; i < lengths.size(); ++i)
            if (const auto &one = lengths[i]; off(one) > AIR_EXACT + 1e-9) {
                machine.axes[i].scale *= one.right / one.measured;
                failed(std::string(AXIS_NAMES[i]) + " went " + mm(one.measured) + " instead of " + mm(one.right));
                result.outcome = Outcome::again;
                result.sentences.push_back(one.begins + " instead of " + mm(one.right) + ". HackCAD corrects that from now on. Run the test again before using this machine.");
            }
    }
    if (report.round == false) {
        if (result.outcome == Outcome::confirmed)
            result.outcome = Outcome::again;
        failed("the circle was not round");
        result.sentences.emplace_back("The circle was not round. Look for a loose belt, screw or pulley, and run the test again.");
    }
    // trace: R-CAM-030.C7
    machine.air_cut_test.clear(); // everything has to be right in one test, so this one is used up
    machine.air_cut = result.outcome == Outcome::confirmed ? "confirmed" : "outstanding";
    if (result.outcome != Outcome::confirmed)
        machine.air_cut_of.clear();
    if (result.outcome == Outcome::confirmed)
        result.sentences.emplace_back("The machine moves the right way. X and Y are right to 0.5 mm in 50 mm, and Z to 0.5 mm in 20 mm, as you measured them. A cut 20 mm deep can still be 0.5 mm too deep or too shallow, and more if a reading was off: measure the first cut that has to be exact.");
    return result;
}

} // namespace core::cam
