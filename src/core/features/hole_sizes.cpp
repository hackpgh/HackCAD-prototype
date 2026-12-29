/**
 * @file
 * The table of screw and insert sizes (R-FEAT-016 C2, R-MACH-004 C1, R-MACH-005 C1, C2). The screws come from published tables, the
 * inserts are typical ones, because no standard has them.
 */
#include "core/features/hole_sizes.h"

#include "core/json.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace features {
namespace {

constexpr double INCH = 25.4;

constexpr char BYTES[] = {
#include "screw_holes.inc" // made by CMake: data/holes/screw-holes.json with a zero at the end
};

const char *const INSERTS = "Typical heat-set inserts for printed parts: hole and length (assumed)";

const json::Value &member(const json::Value &from, const char *name) {
    const auto *found = from.member(name);
    if (!found)
        throw std::logic_error(std::string("The built-in table of screws has no ") + name + ".");
    return *found;
}

std::string text(const json::Value &from, const char *name) { return *member(from, name).as<std::string>(); }
double number(const json::Value &from, const char *name) { return *member(from, name).as<double>(); }
const json::Array &list(const json::Value &from, const char *name) { return *member(from, name).as<json::Array>(); }

/** A length in mm, or in inches as few digits as it needs. */
std::string digits(double value, int most) {
    std::array<char, 32> made{};
    std::snprintf(made.data(), made.size(), "%.*f", most, value);
    std::string result(made.data());
    result.erase(result.find_last_not_of('0') + 1);
    if (result.back() == '.')
        result.pop_back();
    return result;
}

Drill drill(const json::Value &from, const char *name, double unit) {
    const auto &given = member(from, name);
    const auto *called = given.member("name");
    return {number(given, "size") * unit, called ? *called->as<std::string>() : std::string()};
}

/** The sizes of one list of threads of a family, such as the fine inch ones. */
void add_threads(std::vector<HoleSize> &all, const json::Value &file, const json::Value &family, const char *threads, const char *series) {
    const bool inch = text(family, "unit") == "in";
    const double unit = inch ? INCH : 1;
    const auto &from = member(family, "sources");
    const auto standard = [&](const std::string &id) { return text(member(member(file, "sources"), id.c_str()), "name"); };
    for (const auto &thread : list(family, threads)) {
        const auto &screws = list(family, "screws");
        const auto found = std::find_if(screws.begin(), screws.end(), [&](const auto &one) { return text(one, "id") == text(thread, "screw"); });
        if (found == screws.end())
            throw std::logic_error("A thread of the built-in table of screws has no screw.");
        const auto &screw = *found;
        const double pitch = inch ? INCH / number(thread, "perInch") : number(thread, "pitch");
        const auto *own_flat = screw.member("flatHeadSource");
        const HoleSources sources{.thread = standard(text(from, "thread")),
                                  .tap_drill = standard(text(from, "tapDrill")),
                                  .clearance = standard(text(from, "clearance")),
                                  .head = standard(text(from, "head")) + ", counterbore " + standard(text(from, "counterbore")),
                                  .flat_head = standard(own_flat ? *own_flat->as<std::string>() : text(from, "flatHead"))};
        const auto normal = drill(screw, "normal", unit), tap = drill(thread, "tapDrill", unit);
        all.push_back({.id = text(thread, "id"),
                       .label = inch ? text(screw, "id") + "-" + std::to_string(std::lround(number(thread, "perInch")))
                                     : text(screw, "id") + " \u00D7 " + digits(pitch, 3),
                       .series = series,
                       .insert = false,
                       .inch = inch,
                       .nominal = number(screw, "nominal") * unit,
                       .pitch = pitch,
                       .clearance = normal.diameter,
                       .close = drill(screw, "close", unit),
                       .normal = normal,
                       .loose = drill(screw, "loose", unit),
                       .socket_head = number(screw, "head") * unit,
                       .head = number(screw, "counterbore") * unit,
                       .head_depth = number(screw, "height") * unit,
                       .flat_head = number(screw, "flatHead") * unit,
                       .sink_angle = number(family, "sinkAngle"),
                       .tap = tap,
                       .tap_drill = tap.diameter,
                       .source = "Thread " + sources.thread + "; tap drill " + sources.tap_drill + "; clearance " + sources.clearance + "; socket head " +
                                 sources.head + "; flat head " + sources.flat_head,
                       .sources = sources});
    }
}

HoleSize insert(const char *screw, const char *label, double nominal, double pitch, double hole, double length, bool inch) {
    HoleSize size;
    size.id = std::string("insert-") + screw;
    size.label = label;
    size.series = inch ? "unc" : "metric";
    size.insert = true;
    size.inch = inch;
    size.nominal = nominal;
    size.pitch = pitch;
    size.clearance = hole;
    size.head = length;
    size.tap_drill = nominal - pitch;
    size.source = INSERTS;
    return size;
}

std::vector<HoleSize> read_sizes() {
    const auto file = json::parse(BYTES);
    if (!file)
        throw std::logic_error("The built-in table of screws cannot be read.");
    std::vector<HoleSize> all;
    for (const auto &family : list(*file, "families")) {
        const bool inch = text(family, "unit") == "in";
        add_threads(all, *file, family, "coarse", inch ? "unc" : "metric");
        if (inch)
            add_threads(all, *file, family, "fine", "unf");
    }
    all.push_back(insert("M2", "M2 insert", 2, 0.4, 3.2, 4, false));
    all.push_back(insert("M2.5", "M2.5 insert", 2.5, 0.45, 3.6, 4, false));
    all.push_back(insert("M3", "M3 insert", 3, 0.5, 4, 5.7, false));
    all.push_back(insert("M4", "M4 insert", 4, 0.7, 5.6, 8.1, false));
    all.push_back(insert("M5", "M5 insert", 5, 0.8, 6.4, 9.5, false));
    all.push_back(insert("1/4", "1/4-20 insert", 0.25 * INCH, INCH / 20, 8, 12.7, true));
    return all;
}

} // namespace

const std::vector<HoleSize> &hole_sizes() {
    static const std::vector<HoleSize> all = read_sizes();
    return all;
}

std::string drill_named(double diameter) {
    constexpr double SAME = 0.00005 * 25.4; // the tables give inches with four decimals; 5.1 mm is not a #7
    for (const auto &size : hole_sizes())
        for (const auto *drill : {&size.tap, &size.close, &size.normal, &size.loose})
            if (!drill->name.empty() && std::abs(drill->diameter - diameter) <= SAME)
                return drill->name;
    return {};
}

const HoleSize *hole_size(std::string_view id) {
    const auto &all = hole_sizes();
    const auto found = std::find_if(all.begin(), all.end(), [&](const HoleSize &size) { return size.id == id; });
    return found == all.end() ? nullptr : &*found;
}

const HoleSize *matching_size(std::string_view id, bool insert) {
    const std::string_view screw = id.starts_with("insert-") ? id.substr(7) : id;
    return hole_size(insert ? "insert-" + std::string(screw) : std::string(screw));
}

std::string thread_name(const HoleSize &size) {
    if (!size.inch)
        return "M" + size.id.substr(size.id.find('M') + 1) + "\u00D7" + digits(size.pitch, 3);
    const long per_inch = std::lround(INCH / size.pitch);
    // The library names a fine thread by its number of threads too, such as `1/4-28`.
    const auto dash = size.id.find('-');
    return size.id.substr(0, dash) + "-" + std::to_string(per_inch) + (dash == std::string::npos ? " UNC" : " UNF");
}

// trace: R-MACH-004.C4
double minor_diameter(const HoleSize &size) { return size.nominal - 1.082532 * size.pitch; }

double thread_percent(const HoleSize &size, double drill) { return 100 * (size.nominal - drill) / (1.299038 * size.pitch); }

// trace: R-MACH-004.C2
double drilled_depth(const HoleSize &size, double thread_depth) { return thread_depth + 3 * size.pitch; }

// trace: R-MACH-005.C1 R-MACH-005.C5
double clearance_of(const HoleSize &size, std::string_view closeness) {
    if (!size.insert && closeness == "close")
        return size.close.diameter;
    return !size.insert && closeness == "loose" ? size.loose.diameter : size.clearance;
}

// trace: R-MACH-004.C4 R-MACH-004.C5
std::optional<std::string> refused_drill(const HoleSize &size, double drill) {
    constexpr double SAME = 1e-6;
    const double minor = minor_diameter(size);
    if (drill >= minor - SAME && drill < size.nominal - SAME)
        return std::nullopt;
    const auto shown = [&](double value) { return size.inch ? digits(value / INCH, 4) : digits(value, 3); };
    return "The drill for " + thread_name(size) + " is between " + shown(minor) + " and " + shown(size.nominal) + (size.inch ? " in" : " mm") + ", not " +
           shown(drill) + ".";
}

} // namespace features
