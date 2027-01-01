#include "core/cam/gcode_course.h"

#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

namespace core::cam {

bool same_bit(const Course &course, const Step &one, const Step &other) { return course.operation(one).bit.id == course.operation(other).bit.id; }

// trace: R-CAM-026.C1
std::vector<FilePart> parts_of(const Course &course) {
    std::vector<FilePart> result;
    const auto &steps = course.steps;
    for (std::size_t i = 0; i < steps.size(); ++i) {
        const bool turned = i == 0 || steps[i].setup != steps[i - 1].setup;
        const bool changed = !turned && course.machine.file_mode == "bit" && !same_bit(course, steps[i], steps[i - 1]);
        if (turned || changed)
            result.push_back({.setup = steps[i].setup, .first = i, .last = i, .number = turned ? 1 : result.back().number + 1});
        result.back().last = i + 1;
    }
    return result;
}

std::vector<int> bits_in(const Course &course, const FilePart &part) {
    std::vector<int> result;
    for (std::size_t i = part.first; i < part.last; ++i)
        if (i == part.first || !same_bit(course, course.steps[i], course.steps[i - 1]))
            result.push_back(course.operation(course.steps[i]).tool);
    return result;
}

double lowest_in(const Course &course, std::size_t setup) {
    double lowest = safe_height(course.program, setup);
    for (const auto &step : course.steps)
        if (step.setup == setup)
            lowest = std::min(lowest, step.move.z);
    return lowest;
}

double raise_of(const Course &course, std::size_t setup) { return course.dry_run && !course.air_cut ? safe_height(course.program, setup) - lowest_in(course, setup) : 0; }

// trace: R-CAM-024.C5, R-CAM-027.C10
double height_needed(const Course &course, std::size_t setup) {
    const double raise = raise_of(course, setup);
    return safe_height(course.program, setup) + raise - std::min(0.0, lowest_in(course, setup) + raise);
}

std::string on_by_hand(double speed) { return "M0 (Switch the spindle on at " + stock::decimals(std::round(speed)) + " rpm)"; }
std::string off_by_hand() { return "M0 (Switch the spindle off)"; }
std::string left_off() { return "M0 (Dry run: leave the spindle off)"; }

// trace: R-CAM-030.C1
std::string air_stop(int stop) {
    constexpr std::array<const char *, 3> NEXT{"next 4 mm up, right, back", "next 20 mm up", "next to the front left"};
    return "M0 (Stop " + std::to_string(stop) + " of 3: hands clear, then resume, " + NEXT.at(static_cast<std::size_t>(stop) - 1) + ")";
}

Places places_for(const Course &course, const Planned &operation, const std::string &height) {
    return {.tool_number = std::to_string(operation.tool),
            .tool_name = plain(operation.bit.name),
            .spindle_speed = stock::decimals(std::round(operation.path.numbers.speed)),
            .safe_height = height,
            .program_name = course.name,
            .units = course.machine.units == "in" ? "in" : "mm",
            .wait_time = stock::decimals(SPINDLE_WAIT)};
}

} // namespace core::cam
