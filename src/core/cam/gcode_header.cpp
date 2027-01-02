#include "core/cam/gcode_header.h"

#include "core/cam/height_spot.h"
#include "core/cam/turn.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace core::cam {
namespace {

constexpr std::array<Word, 9> ZERO_PLACES{{{"front_left", "front-left corner"},
                                           {"front", "middle of the front edge"},
                                           {"front_right", "front-right corner"},
                                           {"left", "middle of the left edge"},
                                           {"center", "center"},
                                           {"right", "middle of the right edge"},
                                           {"back_left", "back-left corner"},
                                           {"back", "middle of the back edge"},
                                           {"back_right", "back-right corner"}}};

} // namespace

void say(std::vector<std::string> &lines, const std::string &text) {
    constexpr std::size_t ROOM = LONGEST_LINE - 4;
    std::string_view rest = text;
    while (!rest.empty()) {
        auto length = rest.size();
        if (length > ROOM) {
            const auto gap = rest.substr(0, ROOM + 1).rfind(' ');
            length = gap == std::string_view::npos || gap == 0 ? ROOM : gap;
        }
        lines.push_back("( " + std::string(rest.substr(0, length)) + " )");
        rest.remove_prefix(length);
        rest.remove_prefix(std::min(rest.find_first_not_of(' '), rest.size()));
    }
}

bool measures_bits(const Machine &machine) { return machine.file_mode == "setup" && machine.z_remeasure == "bitsetter"; }

std::string zero_text(const Zero &zero) {
    const std::string height = zero.top ? "top" : "bottom";
    return zero.at ? "a picked point on the blank" : height + ", " + word_for(ZERO_PLACES, zero.place);
}

std::string blank_text(const Program &program) {
    const auto size = program.blank.size();
    const bool metric = program.units == Units::mm;
    const auto number = [&](double mm) { return stock::decimals(metric ? mm : mm / 25.4); };
    return number(size.x) + " x " + number(size.y) + " x " + number(size.z) + (metric ? " mm" : " in");
}

std::string bit_text(const Planned &operation) { return "T" + std::to_string(operation.tool) + " " + operation.bit.name; }

std::vector<std::string> not_checked() {
    return {"HackCAD cannot see the machine: check where the blank lies, that it is held, and that clamps and screws are clear of the path.",
            "Stay at the machine for the whole run, with the stop within reach."};
}

// trace: R-CAM-025.C7, R-CAM-025.C8, R-CAM-025.C9, R-CAM-026.C13
std::vector<std::string> heading_of(const Course &course, const Job &job, const std::vector<FilePart> &parts, std::size_t place, const Written &written) {
    std::vector<std::string> lines;
    const auto line = [&](const std::string &text) { say(lines, plain(text)); };
    const auto &part = parts[place];
    const auto &setup = course.program.setups[part.setup];
    const bool inch = course.machine.units == "in";
    if (course.dry_run) {
        const double raise = raise_of(course, part.setup);
        line("DRY RUN: nothing is cut. Every move is " + stock::decimals(inch ? raise / 25.4 : raise) + (inch ? " in" : " mm") + " higher than in the job, and the spindle stays off. Do not switch it on by hand.");
    } else {
        line("CUTS FOR REAL: this is no dry run.");
    }
    line("Project " + written.project + ", job " + job.name);
    line("Setup " + setup.name + ", file " + std::to_string(place + 1) + " of " + std::to_string(parts.size()));
    line("Machine " + course.machine.name);
    if (const auto doubt = untested(course.machine))
        line(*doubt);
    line(std::string("Units ") + (inch ? "inches" : "millimeters"));
    line("Blank " + blank_text(course.program));
    line("Zero " + zero_text(job.zero));
    if (const auto turn = part.number == 1 ? turn_sentence(job, part.setup) : std::string(); !turn.empty())
        line("First: " + turn);
    for (std::size_t i = part.first; i < part.last; ++i) {
        const auto &operation = course.operation(course.steps[i]);
        const auto before = [&](std::size_t j) { return course.operation(course.steps[j]).bit.id == operation.bit.id; };
        bool said = i > part.first && before(i - 1);
        for (std::size_t j = part.first; j < i && !said; ++j)
            said = before(j);
        if (!said)
            line(bit_text(operation) + (operation.bit.drawer.empty() ? "" : ", drawer " + operation.bit.drawer) + ", " + stock::decimals(std::round(operation.path.numbers.speed)) + " rpm");
    }
    if (const auto *surface = followed_in(course, part.first, part.last)) {
        line("Height map: the isolation follows the heights measured on setup " + setup.name + ". Only for this board, as it lay when it was measured, with the same zero. For another board, or after it was moved, measure again.");
        line(span_text(*surface, inch));
    }
    // trace: R-CAM-037.C21
    // Also in a file that comes before the one with the isolation: Z is set for both.
    auto last = part.last;
    while (last < course.steps.size() && course.steps[last].setup == part.setup)
        ++last;
    if (followed_in(course, part.first, last)) {
        line(same_spot_text(job, setup.name, measures_bits(course.machine), course.program.units));
        line(spot_gone_text());
    }
    const auto &first = course.operation(course.steps[part.first]);
    line("Fit " + bit_text(first) + ". Then touch off Z at the zero.");
    if (bits_in(course, part).size() > 1)
        line(measures_bits(course.machine) ? "The machine stops for every other bit and measures it." : "The file stops for every other bit. Touch off Z again after each one, before you go on.");
    const double begin = part.first ? course.steps[part.first - 1].end : 0;
    line("About " + time_text(course.steps[part.last - 1].end - begin));
    line("Written " + written.date + " by HackCAD " + written.version);
    for (const auto &one : not_checked())
        line(one);
    return lines;
}

} // namespace core::cam
