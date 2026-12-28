#include "core/tolerance/iso286.h"

#include "core/json.h"
#include "core/units.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::tolerance {
namespace {

constexpr char BYTES[] = {
#include "fits.inc" // made by CMake: data/fits/iso-286.json with a zero at the end
};

/** Micrometres in a millimetre: the table is in the first. */
constexpr double MICRO = 1000;
/** Sizes that differ by less are the same (mm), so that a size that came through inches is still at the end of its range. */
constexpr double SAME = 1e-7;

std::string text(const json::Value &from, const char *name) { return *from.member(name)->as<std::string>(); }

std::vector<double> numbers(const json::Value &from, const char *name) {
    std::vector<double> result;
    for (const auto &one : *from.member(name)->as<json::Array>())
        result.push_back(*one.as<double>());
    return result;
}

FitTable read_table() {
    const auto file = json::parse(BYTES);
    if (!file)
        throw std::logic_error("The built-in table of fits cannot be read.");
    FitTable table{.standard = text(*file, "standard"),
                   .edition = text(*file, "edition"),
                   .link = text(*file, "link"),
                   .checked = text(*file, "checked"),
                   .over = numbers(*file, "over"),
                   .up_to = numbers(*file, "upTo"),
                   .zones = {},
                   .pairs = {}};
    for (const char *list : {"holes", "shafts"})
        for (const auto &one : *file->member(list)->as<json::Array>()) {
            const auto upper = numbers(one, "upper"), lower = numbers(one, "lower");
            Zone zone{.code = text(one, "code"), .hole = std::string_view(list) == "holes", .ranges = {}};
            for (std::size_t i = 0; i < table.over.size(); ++i)
                zone.ranges.push_back({upper.at(i) / MICRO, lower.at(i) / MICRO});
            table.zones.push_back(std::move(zone));
        }
    for (const auto &one : *file->member("pairs")->as<json::Array>())
        table.pairs.push_back({text(one, "id"), text(one, "name"), text(one, "hole"), text(one, "shaft"), text(one, "use")});
    return table;
}

/** Such as `H7, H8, H9 and H11`. */
std::string codes(bool holes) {
    std::vector<std::string> all;
    for (const auto &zone : fit_table().zones)
        if (zone.hole == holes)
            all.push_back(zone.code);
    std::string result;
    for (std::size_t i = 0; i < all.size(); ++i)
        result += (i == 0 ? "" : i + 1 == all.size() ? " and " : ", ") + all[i];
    return result;
}

} // namespace

const FitTable &fit_table() {
    static const FitTable table = read_table();
    return table;
}

const Zone *zone_of(std::string_view code) {
    const auto &zones = fit_table().zones;
    const auto found = std::find_if(zones.begin(), zones.end(), [&](const auto &zone) { return zone.code == code; });
    return found == zones.end() ? nullptr : &*found;
}

bool covered(double size) { return size > fit_table().over.front() + SAME && size <= fit_table().up_to.back() + SAME; }

std::string coverage() {
    const auto whole = [](double size) { return std::to_string(std::lround(size)); };
    return "Fits cover sizes above " + whole(fit_table().over.front()) + " and up to " + whole(fit_table().up_to.back()) + " mm";
}

std::variant<Deviations, std::string> deviations_of(std::string_view code, double size) {
    const auto *zone = zone_of(code);
    if (!zone)
        return "There is no table for " + std::string(code) + ". Holes have " + codes(true) + ", shafts " + codes(false);
    if (!covered(size))
        return coverage();
    const auto &up_to = fit_table().up_to;
    const auto range = std::find_if(up_to.begin(), up_to.end(), [&](double end) { return size <= end + SAME; });
    return zone->ranges[static_cast<std::size_t>(range - up_to.begin())];
}

Gap gap_of(const Deviations &hole, const Deviations &shaft) { return {hole.lower - shaft.upper, hole.upper - shaft.lower}; }

} // namespace core::tolerance
