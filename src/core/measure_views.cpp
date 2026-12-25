/**
 * @file
 * The view `measure` (R-VIEW-011): it reads the bodies as they are and changes nothing.
 */
#include "core/measure_views.h"

#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/attach/corner.h"
#include "core/bodies.h"
#include "core/kernel/measure.h"
#include "core/naming/reference.h"
#include "core/sketch/args.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::measure_views {
namespace {

using attach::to_json;
using sketch_args::problem;

/** One pick as it is now: its body, the part's number and the name by which it is found again, if it has one. */
struct Found {
    std::string body;
    kernel::Pick pick;
    std::optional<attach::PartName> name;
};

/** Why a pick cannot be measured; `gone` when its part no longer exists, so that the panel clears it (R-VIEW-012 C7). */
struct Missing {
    std::string reason;
    bool gone = false;
};

kernel::Part part_named(const std::string &kind) {
    return kind == "face" ? kernel::Part::face : kind == "edge" ? kernel::Part::edge : kernel::Part::corner;
}

/** "edge", "face" or "point", as the panel says it is gone. */
std::string gone_word(kernel::Part part) { return part == kernel::Part::corner ? "point" : naming::name(part); }

std::variant<Found, Missing> found(const attach::Bodies &bodies, const json::Value &pick) {
    const auto &body_id = sketch_args::text(pick, "body");
    const auto part = part_named(sketch_args::text(pick, "kind"));
    const std::string gone = "The picked " + gone_word(part) + " is gone.";
    const auto body = bodies(body_id);
    if (!body)
        return Missing{gone, true};
    Found result{body_id, {body->shape(), part, 0}, {}};
    if (part == kernel::Part::corner) {
        const auto at = attach::vector_from(pick.member("at"));
        if (!at)
            return Missing{"A picked corner needs `at`, where it is."};
        const auto anatomy = kernel::anatomy(body->shape());
        if (!anatomy)
            return Missing{anatomy.failure().reason};
        // It is found again as the end of a named edge through it that is nearest where it was.
        const auto name = attach::part_name_from(pick.member("name"));
        const auto edge = name ? attach::found_one(*body, kernel::Part::edge, *name) : std::nullopt;
        if (name && !edge)
            return Missing{gone, true};
        const auto corner = edge ? attach::end_of(body->shape(), *anatomy, *edge, *at) : attach::corner_at(body->shape(), *anatomy, *at);
        if (!corner)
            return edge ? Missing{gone, true} : Missing{"There is no corner of " + body_id + " there."};
        result.pick.number = *corner;
        if (auto names = attach::edges_at(*body, *anatomy, *corner, body_id, 1); !names.empty())
            result.name = std::move(names.front());
        return result;
    }
    if (const auto name = attach::part_name_from(pick.member("name"))) {
        const auto number = attach::found_one(*body, part, *name);
        if (!number)
            return Missing{gone, true};
        result.pick.number = *number;
        result.name = *name;
        return result;
    }
    const auto *number = pick.member("number");
    if (!number)
        return Missing{"A picked " + std::string(naming::name(part)) + " needs its `number` or its `name`."};
    const double n = *number->as<double>();
    if (n != std::floor(n) || n < 1 || n > std::numeric_limits<std::uint32_t>::max())
        return Missing{"The body has no " + std::string(naming::name(part)) + " " + json::write(*number) + "."};
    result.pick.number = static_cast<std::uint32_t>(n);
    result.name = body->name_of(part, result.pick.number, body_id);
    return result;
}

const char *contact_word(kernel::Contact contact) {
    return contact == kernel::Contact::overlapping ? "overlapping" : contact == kernel::Contact::touching ? "touching" : "apart";
}

json::Object size_json(const Found &one, const kernel::Size &size) {
    json::Object out{{"body", {one.body}},
                     {"kind", {std::string(naming::name(one.pick.part))}},
                     {"number", {static_cast<double>(one.pick.number)}},
                     {"form", {std::string(kernel::name(size.form))}},
                     {"at", to_json(size.at)}};
    if (one.name)
        out.emplace("name", to_json(*one.name));
    if (one.pick.part == kernel::Part::edge)
        out.emplace("length", json::Value{size.length});
    if (one.pick.part == kernel::Part::face)
        out.emplace("area", json::Value{size.area});
    if (size.radius) {
        out.emplace("radius", json::Value{*size.radius});
        out.emplace("diameter", json::Value{2 * *size.radius});
    }
    if (size.centre)
        out.emplace("centre", to_json(*size.centre));
    return out;
}

json::Object between_json(const kernel::Between &between) {
    json::Object out{{"distance", {between.distance}},
                     {"from", to_json(between.from)},
                     {"to", to_json(between.to)},
                     {"along", to_json(kernel::Vec3{between.to.x - between.from.x, between.to.y - between.from.y, between.to.z - between.from.z})},
                     {"contact", {std::string(contact_word(between.contact))}}};
    if (between.centres)
        out.emplace("centres", json::Value{*between.centres});
    if (between.angle) {
        out.emplace("angle", json::Value{*between.angle});
        out.emplace("other", json::Value{180 - *between.angle});
    }
    return out;
}

} // namespace

json::Value read_measure(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &picks = *args.member("picks")->as<json::Array>();
    if (picks.empty() || picks.size() > 2)
        return problem("Measure takes one pick or two.");
    const auto bodies = attach::bodies_of(*model);
    std::vector<Found> all;
    json::Array sizes;
    for (std::size_t i = 0; i < picks.size(); ++i) {
        const auto made = shape(*model, sketch_args::text(picks[i], "body"));
        if (made && !*made && made->failure().reason == NO_EXACT_FACES)
            return problem(NO_EXACT_FACES);
        auto one = found(bodies, picks[i]);
        if (const auto *missing = std::get_if<Missing>(&one)) {
            json::Object out{{"problem", {missing->reason}}};
            if (missing->gone)
                out.emplace("gone", json::Value{json::Object{{"pick", {static_cast<double>(i + 1)}}, {"kind", picks[i].member("kind") ? *picks[i].member("kind") : json::Value{}}}});
            return {std::move(out)};
        }
        auto &pick = std::get<Found>(one);
        const auto size = kernel::size_of(pick.pick.shape, pick.pick.part, pick.pick.number);
        if (!size)
            return problem(size.failure().reason);
        sizes.push_back({size_json(pick, *size)});
        all.push_back(std::move(pick));
    }
    json::Object result{{"picks", {std::move(sizes)}}};
    if (all.size() == 2) {
        const auto between = kernel::between(all[0].pick, all[1].pick);
        if (!between)
            return problem(between.failure().reason);
        result.emplace("between", json::Value{between_json(*between)});
    }
    return {std::move(result)};
}

std::vector<NamedView> views() { return {{"measure", &read_measure, true}}; }

} // namespace core::measure_views
