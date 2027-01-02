#include "core/cam/height_spot.h"

#include "core/cam/gcode_header.h"
#include "core/cam/isolate.h"
#include "core/cam/run_time.h"
#include "core/cam/touch_off.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>

namespace core::cam {
namespace {

/** What rises less than this over the blank is in nobody's way when Z is set, in mm: the jaws of a vise are as high as the blank at the most. */
constexpr double RISES = 0.05;

std::string spot_text(const Job &job) { return zero_text(job.zero) + ", at X0 Y0"; }

/** With its sign, as it is read at the machine. */
std::string height_text(double height, bool inches) {
    const double even = std::round(height * 1000) / 1000;
    return stock::decimals(even == 0 ? 0 : even) + " mm" + (inches && even != 0 ? " or " + fine_length(height, Units::inch_decimals) : "");
}

} // namespace

std::string same_spot_text(const Job &job, const std::string &setup, bool by_itself, Units units) {
    return "The heights of setup " + setup + " count from one spot, its Z zero: " + spot_text(job) + " or within " + stock::length_text(TOUCHED, units) + " of it on the blank. Mark it. Set Z only there and always in the same way: before you measure" +
           (by_itself ? " and" : ", after every bit change and") + " before the cut. Z set at another spot makes the isolation too deep or too shallow.";
}

std::string spot_gone_text() {
    return "If you cannot touch that spot, because a clamp, a hole or dirt is there, do not take another one. Clear it, or choose another zero for the job and measure again. It has to be bare copper only if you set Z with the probe.";
}

std::string spot_again_text(const Job &job) { return "Height map: set Z again only at the spot where it was set for measuring, " + spot_text(job) + ", and in the same way. Another spot makes the isolation too deep or too shallow."; }

std::string span_text(const Surface &surface, bool inches) { return "Lowest height " + height_text(surface.lowest(), inches) + ", highest " + height_text(surface.highest(), inches) + "."; }

std::string spot_fault(const Program &program, std::size_t setup, double radius) {
    const double top = blank_top(program, setup);
    for (const auto &one : program.setups[setup].obstacles) {
        const auto &box = one.box;
        if (box.high.z > top + RISES && std::hypot(std::max({box.low.x, 0.0, -box.high.x}), std::max({box.low.y, 0.0, -box.high.y})) < radius)
            return "Z cannot be set at the zero, because " + one.name + " is there. Move it, or choose another zero for the job and measure again.";
    }
    return {};
}

const Surface *followed_in(const Course &course, std::size_t first, std::size_t last) {
    for (std::size_t i = first; i < last; ++i)
        if (const auto &level = course.operation(course.steps[i]).path.level)
            return level.get();
    return nullptr;
}

} // namespace core::cam
