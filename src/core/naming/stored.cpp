/**
 * @file
 * Fingerprints in files.
 */
#include "core/naming/stored.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>

namespace naming {
namespace {

json::Value list(const kernel::Vec3 &v) { return {json::Array{{v.x}, {v.y}, {v.z}}}; }

const double *number(const json::Value &value, const char *name) {
    const auto *member = value.member(name);
    const auto *is = member ? member->as<double>() : nullptr;
    return is && std::isfinite(*is) ? is : nullptr;
}

std::optional<kernel::Vec3> vector(const json::Value &value, const char *name) {
    const auto *member = value.member(name);
    const auto *all = member ? member->as<json::Array>() : nullptr;
    if (!all || all->size() != 3)
        return {};
    const auto *x = (*all)[0].as<double>(), *y = (*all)[1].as<double>(), *z = (*all)[2].as<double>();
    return x && y && z ? std::optional(kernel::Vec3{*x, *y, *z}) : std::nullopt;
}

/** How many, at least 1; a file leaves out 1. */
std::optional<std::uint32_t> count(const json::Value &value, const char *name) {
    if (!value.member(name))
        return 1;
    const auto *is = number(value, name);
    return is && *is >= 1 && *is <= 1e6 && *is == std::floor(*is) ? std::optional(static_cast<std::uint32_t>(*is)) : std::nullopt;
}

} // namespace

json::Value to_json(const Fingerprint &seen) {
    json::Array neighbours;
    for (const auto &name : seen.neighbours)
        neighbours.push_back({name});
    json::Object all{{"form", {std::string(kernel::name(seen.looks.form))}},
                     {"centre", list(seen.looks.centre)},
                     {"size", {seen.looks.size}},
                     {"neighbours", {std::move(neighbours)}},
                     {"diagonal", {seen.diagonal}}};
    if (seen.looks.direction)
        all.emplace("direction", list(*seen.looks.direction));
    if (seen.pieces != 1)
        all.emplace("pieces", static_cast<double>(seen.pieces));
    if (seen.twins != 1)
        all.emplace("twins", static_cast<double>(seen.twins));
    return {std::move(all)};
}

std::optional<Fingerprint> fingerprint_from(const json::Value &value) {
    const auto *form = value.member("form");
    const auto *called = form ? form->as<std::string>() : nullptr;
    const auto is = called ? kernel::form_named(*called) : std::nullopt;
    const auto centre = vector(value, "centre");
    const auto *size = number(value, "size"), *diagonal = number(value, "diagonal");
    const auto *around = value.member("neighbours");
    const auto *names = around ? around->as<json::Array>() : nullptr;
    const auto pieces = count(value, "pieces"), twins = count(value, "twins");
    if (!is || !centre || !size || !diagonal || !names || !pieces || !twins)
        return {};
    Fingerprint seen;
    seen.looks.form = *is;
    seen.looks.centre = *centre;
    seen.looks.size = *size;
    seen.looks.one_way = *is == kernel::Form::flat;
    if (value.member("direction")) {
        seen.looks.direction = vector(value, "direction");
        if (!seen.looks.direction)
            return {};
    }
    for (const auto &one : *names) {
        const auto *name = one.as<std::string>();
        if (!name)
            return {};
        seen.neighbours.push_back(*name);
    }
    // Comparing needs them sorted, and a file may be written by hand.
    std::sort(seen.neighbours.begin(), seen.neighbours.end());
    seen.diagonal = *diagonal;
    seen.pieces = *pieces;
    seen.twins = *twins;
    return seen;
}

} // namespace naming
