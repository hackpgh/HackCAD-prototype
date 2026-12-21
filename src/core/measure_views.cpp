/**
 * @file
 * The view `measure` (R-VIEW-011): it reads the bodies as they are and changes nothing.
 */
#include "core/measure_views.h"

#include "core/attach/attachment.h"
#include "core/attach/body.h"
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

/** A corner further than this from where it was asked for is not that corner, in mm. */
constexpr double CORNER_REACH = 0.01;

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

double distance(const kernel::Vec3 &a, const kernel::Vec3 &b) { return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z); }

/** The one part a name stands for now; nothing when it is gone or could be more than one. */
std::optional<std::uint32_t> refound(const attach::Body &body, kernel::Part part, const attach::PartName &name) {
    const auto outcome = body.find(part, name);
    if (outcome.state != naming::Outcome::State::found || outcome.numbers.size() != 1)
        return {};
    return outcome.numbers.front();
}

/** Of some corners, the one nearest a place, when it is within reach. */
std::optional<std::uint32_t> corner_at(const kernel::Shape &shape, const std::vector<std::uint32_t> &corners, const kernel::Vec3 &at) {
    const auto places = kernel::looks(shape, kernel::Part::corner, corners);
    if (!places)
        return {};
    std::optional<std::uint32_t> best;
    double closest = CORNER_REACH;
    for (std::size_t i = 0; i < corners.size(); ++i)
        if (const double d = distance((*places)[i].centre, at); d <= closest) {
            closest = d;
            best = corners[i];
        }
    return best;
}

/**
 * A corner has no name of its own: it is found again as the end of a named edge through it that is nearest where it was. The
 * edge is one that has a name.
 */
std::optional<attach::PartName> corner_name(const attach::Body &body, const kernel::Anatomy &anatomy, std::uint32_t corner,
                                            const std::string &feature) {
    for (std::size_t e = 0; e < anatomy.edges.size(); ++e) {
        const auto &edge = anatomy.edges[e];
        if (edge.tip || (edge.from != corner && edge.to != corner))
            continue;
        if (auto name = body.name_of(kernel::Part::edge, static_cast<std::uint32_t>(e + 1), feature))
            return name;
    }
    return {};
}

std::optional<std::uint32_t> find_corner(const attach::Body &body, const kernel::Anatomy &anatomy, const json::Value &pick,
                                         const kernel::Vec3 &at, bool &named) {
    const auto &shape = body.shape();
    if (const auto name = attach::part_name_from(pick.member("name"))) {
        named = true;
        const auto edge = refound(body, kernel::Part::edge, *name);
        if (!edge || *edge > anatomy.edges.size())
            return {};
        const auto &ends = anatomy.edges[*edge - 1];
        const auto places = kernel::looks(shape, kernel::Part::corner, {ends.from, ends.to});
        if (!places)
            return {};
        return distance((*places)[0].centre, at) <= distance((*places)[1].centre, at) ? ends.from : ends.to;
    }
    std::vector<std::uint32_t> all(anatomy.corners.size());
    for (std::size_t i = 0; i < all.size(); ++i)
        all[i] = static_cast<std::uint32_t>(i + 1);
    return corner_at(shape, all, at);
}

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
        bool named = false;
        const auto corner = find_corner(*body, *anatomy, pick, *at, named);
        if (!corner)
            return named ? Missing{gone, true} : Missing{"There is no corner of " + body_id + " there."};
        result.pick.number = *corner;
        result.name = corner_name(*body, *anatomy, *corner, body_id);
        return result;
    }
    if (const auto name = attach::part_name_from(pick.member("name"))) {
        const auto number = refound(*body, part, *name);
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
