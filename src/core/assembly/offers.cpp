#include "core/assembly/offers.h"

#include "core/assembly/instances.h"
#include "core/assembly/mate_commands.h"
#include "core/assembly/mate_frames.h"
#include "core/assembly/mates.h"
#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/command_support.h"
#include "core/exchange/import_commands.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/kernel.h"
#include "core/kernel/measure.h"
#include "core/kernel/motion.h"
#include "core/library/insert_commands.h"
#include "core/library/matches.h"
#include "core/session.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using core::Applied;
using core::Model;
using core::Refusal;
using kernel::Motion;
using kernel::Vec3;

constexpr double NARROWER = 0.2, WIDER = 1.0; ///< mm: a bore goes on a shaft when it is this much narrower or wider at the most.

double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 along(const Vec3 &from, const Vec3 &way, double by) { return {from.x + way.x * by, from.y + way.y * by, from.z + way.z * by}; }
Vec3 less(const Vec3 &a, const Vec3 &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
double length(const Vec3 &a) { return std::sqrt(dot(a, a)); }
/** How far a point is from a line. */
double off_line(const Vec3 &point, const Vec3 &on, const Vec3 &way) {
    const auto to = less(point, on);
    return length(along(to, way, -dot(to, way)));
}

json::Value numbers(const At &at) {
    json::Array list;
    for (const double number : at)
        list.push_back({number});
    return {std::move(list)};
}

/** The step `library_part` of a part of the project; null for a part that was drawn here. */
std::shared_ptr<const core::Feature> library_part_of(const Model &model, const std::string &source) {
    for (const auto &part : model.parts)
        if (part->id == source)
            for (const auto &feature : part->features)
                if (feature->type == "library_part" && !feature->suppressed && !feature->params.contains("joint"))
                    return feature;
    return nullptr;
}

/** Where a library part stands in the part of the project that it is in. */
Motion own_place(const core::Feature &feature) {
    const auto found = feature.params.find("at");
    const auto *list = found == feature.params.end() ? nullptr : found->second.as<json::Array>();
    if (!list || list->size() != 12)
        return {};
    At at{};
    std::ranges::transform(*list, at.begin(), [](const json::Value &number) { return number.as<double>() ? *number.as<double>() : 0; });
    return motion_of(at);
}

std::vector<std::uint32_t> all_of(std::size_t count) {
    std::vector<std::uint32_t> list(count);
    std::iota(list.begin(), list.end(), 1U);
    return list;
}

/** Whether a shape looks the same however it is turned about a line, so that turning it offers nothing new (R-ASM-006 C3). */
bool round_about(const kernel::Shape &shape, const Vec3 &on, const Vec3 &way) {
    const auto looks = kernel::looks(shape, kernel::Part::face, all_of(kernel::face_count(shape)));
    return looks && std::ranges::all_of(*looks, [&](const kernel::Looks &face) {
        const bool turned = face.form == kernel::Form::sphere || (face.form != kernel::Form::surface && face.direction && std::abs(dot(*face.direction, way)) > 1 - 1e-9);
        return turned && off_line(face.centre, on, way) < 1e-3;
    });
}

/** The round edge where a hole meets a face, which stays with the hole and with the face when either moves. */
std::optional<core::attach::PartName> edge_at(const core::attach::Body &body, const std::string &feature, const Vec3 &point, double diameter) {
    const auto parts = kernel::anatomy(body.shape());
    if (!parts)
        return std::nullopt;
    const auto edges = all_of(parts->edges.size());
    const auto looks = kernel::looks(body.shape(), kernel::Part::edge, edges);
    if (!looks)
        return std::nullopt;
    for (std::size_t i = 0; i < looks->size(); ++i) {
        if ((*looks)[i].form != kernel::Form::circle || std::abs((*looks)[i].size - 3.14159265358979323846 * diameter) > 1e-3)
            continue;
        const auto size = kernel::size_of(body.shape(), kernel::Part::edge, edges[i]);
        if (size && size->centre && length(less(*size->centre, point)) < 1e-3)
            return body.name_of(kernel::Part::edge, edges[i], feature);
    }
    return std::nullopt;
}

/** What is dropped, and what it is dropped on. */
struct Dropped {
    std::string instance, place;
    core::Feature part; ///< The step `library_part`.
    std::shared_ptr<const core::attach::Body> shape, host;
    std::string body; ///< The body it is dropped on.
    Motion host_at;   ///< Where that stands in the sub-assembly.
    bool cuts = false;
};

json::Value offer(const Dropped &drop, const Motion &in_host, std::string words, const std::string &on, const core::attach::PartName &name, int degrees, json::Value cut = {}) {
    const auto at = kernel::then(back(own_place(drop.part)), kernel::then(in_host, drop.host_at));
    json::Object still{{"place", {drop.place}}, {"on", {on}}, {"name", json::Value{json::Object{{"feature", {name.feature}}, {"path", {name.path}}}}}};
    json::Object accept{{"instance", {drop.instance}}, {"at", numbers(at_of(at))}, {"still", {std::move(still)}}};
    if (cut.as<json::Object>())
        accept.emplace("cut", std::move(cut));
    return {json::Object{{"words", {std::move(words) + (degrees == 0 ? std::string() : ", turned by " + std::to_string(degrees) + "\xC2\xB0")}}, {"turn", {static_cast<double>(degrees)}}, {"accept", {std::move(accept)}}}};
}

/** On a flat face: its footprint in the holes there, else its seat on the face (C1, C2). */
std::variant<json::Array, std::string> on_face(const Model &model, const Dropped &drop, const core::library_commands::Drop &where) {
    const auto found = core::library_commands::matches_on(model, drop.part.id, where);
    if (const auto *why = std::get_if<std::string>(&found))
        return *why;
    const auto &matches = std::get<core::library_commands::Matches>(found);
    const auto place = own_place(drop.part);
    const bool alike = matches.pieces <= 1 && round_about(drop.shape->shape(), place.shift, kernel::turned_by(place, {0, 0, 1}));
    json::Array offers;
    for (const auto &one : matches.in_holes.empty() ? matches.seated : matches.in_holes) {
        if (alike && one.degrees != 0)
            continue;
        const bool seated = one.hole.empty(), all = one.matches == matches.pieces;
        const auto fitting = std::to_string(one.matches);
        std::string words = "On the face";
        if (!seated && all)
            words = one.matches == 1 ? "In the hole" : "All " + fitting + " holes fit";
        else if (!seated)
            words = fitting + " of " + std::to_string(matches.pieces) + (one.matches == 1 ? " holes fits" : " holes fit");
        // A cut that is wider than the hole would take the edge of the hole away.
        const auto edge = !seated && one.bore >= one.piece - 1e-6 ? edge_at(*drop.host, drop.body, one.point, one.bore) : std::nullopt;
        json::Value cut;
        if (drop.cuts)
            cut = {json::Object{{"body", {drop.body}}, {"at", core::library_commands::place_of(one)}, {"joint", core::library_commands::joint_of(one, drop.body, matches.face)}}};
        offers.push_back(offer(drop, one.place, std::move(words), edge ? "edge" : "face",
                               edge ? *edge : core::attach::PartName{.feature = drop.body, .path = matches.face, .seen = {}}, one.degrees, std::move(cut)));
    }
    return offers;
}

/** On a shaft: its bores of that diameter around it, either way round (C1, C2). */
std::variant<json::Array, std::string> on_shaft(const Model &model, const Dropped &drop, std::uint32_t face, const std::optional<Vec3> &at) {
    const auto size = kernel::size_of(drop.host->shape(), kernel::Part::face, face);
    const auto looks = kernel::looks(drop.host->shape(), kernel::Part::face, {face});
    const auto name = drop.host->name_of(kernel::Part::face, face, drop.body);
    const auto holes = kernel::bores(drop.host->shape()), bores = kernel::bores(drop.shape->shape());
    if (!size || !size->centre || !size->radius || !looks || looks->empty() || !looks->front().direction || !name || !holes || !bores)
        return std::string("A part sits on a flat face or on a shaft.");
    const auto way = *looks->front().direction, on = *size->centre;
    const double shaft = 2 * *size->radius;
    if (std::ranges::any_of(*holes, [&](const kernel::Bore &hole) { return std::abs(hole.diameter - shaft) < 1e-6 && off_line(on, hole.start, hole.direction) < 1e-6; }))
        return std::string("Drop it on the flat face around the hole.");
    auto fitting = *bores;
    std::erase_if(fitting, [&](const kernel::Bore &bore) { return bore.diameter < shaft - NARROWER || bore.diameter > shaft + WIDER; });
    if (fitting.empty())
        return "It has no hole for a shaft of " + stock::length_text(shaft, model.units) + ".";
    std::ranges::stable_sort(fitting, {}, [&](const kernel::Bore &bore) { return std::abs(bore.diameter - shaft); });
    const auto middle = along(on, way, dot(less(at.value_or(looks->front().centre), on), way));
    const auto onto = motion_of(frame_of(middle, way, kernel::level_axis(way)));
    json::Array offers;
    for (const auto &bore : fitting) {
        const auto from = motion_of(frame_of(along(bore.start, bore.direction, bore.length / 2), bore.direction, kernel::level_axis(bore.direction)));
        const bool alike = round_about(drop.shape->shape(), bore.start, bore.direction);
        for (const bool round : {false, true})
            for (const int degrees : {0, 90, 180, 270}) {
                if (alike && degrees != 0)
                    continue;
                const auto turn = kernel::then(kernel::turned({{0, 0, 0}, {0, 0, 1}}, degrees), kernel::turned({{0, 0, 0}, {1, 0, 0}}, round ? 180 : 0));
                offers.push_back(offer(drop, kernel::then(back(from), kernel::then(turn, onto)), (round ? "On the shaft, the other way round" : "On the shaft"),
                                       "face", *name, degrees));
            }
    }
    return offers;
}

json::Value offers(const Model &model, const json::Value &args, const std::function<bool()> & /*stop*/) {
    const auto none = [](std::string why) { return json::Value{json::Object{{"offers", {json::Array{}}}, {"problem", {std::move(why)}}}}; };
    const auto &instance = core::sketch_args::text(args, "instance"), &place = core::sketch_args::text(args, "place");
    const auto moving = find(model, instance);
    const auto host = moving ? reached(model, moving->parent, place) : std::nullopt;
    if (!host)
        return none("There is no such part here.");
    const auto first = place.substr(0, place.find('/'));
    if (first == instance)
        return none("A part cannot be joined to itself.");
    const auto part = library_part_of(model, moving->source);
    if (!part)
        return none("Only parts from the library know where they fit. Use Joint for this one.");
    const auto bodies = core::attach::bodies_of(model);
    const auto &body = core::sketch_args::text(args, "body");
    const auto on = core::attach::feature_of(model, body);
    const auto its = bodies(part->id), there = bodies(body);
    const auto *owner = core::attach::part_of(model, body);
    if (!its || !there || !on || !owner || owner->id != host->instance->source)
        return none("There is no shape to join.");
    const auto &as = part->params.find("as");
    const auto *mode = as == part->params.end() ? nullptr : as->second.as<std::string>();
    const Dropped drop{.instance = instance, .place = place, .part = *part, .shape = its, .host = there, .body = body,
                       .host_at = kernel::then(host->in_body, motion_of(find(model, first)->at)),
                       .cuts = mode && (*mode == "footprint" || *mode == "mount") && on->type != "library_part" &&
                               on->type != "board_component"};
    std::optional<Vec3> at;
    if (const auto given = core::attach::vector_from(args.member("at")))
        at = kernel::applied(back(drop.host_at), *given);
    const auto number = *args.member("face")->as<double>();
    const auto looks = kernel::looks(there->shape(), kernel::Part::face, {static_cast<std::uint32_t>(number)});
    const bool shaft = looks && !looks->empty() && looks->front().form == kernel::Form::cylinder;
    const auto *reach = args.member("reach");
    auto found = shaft ? on_shaft(model, drop, static_cast<std::uint32_t>(number), at)
                       : on_face(model, drop, {.body = body, .face = number, .at = at, .reach = reach ? std::optional(*reach->as<double>()) : std::nullopt});
    if (auto *why = std::get_if<std::string>(&found))
        return none(std::move(*why));
    return {json::Object{{"offers", {std::get<json::Array>(std::move(found))}}}};
}

/** Sets a part at the place of an offer and holds it there; what it needs is cut in the same step (C4, C5). */
core::command_support::Outcome accept_offer(const Model &before, const json::Value &args) {
    const auto &id = core::sketch_args::text(args, "instance");
    const auto instance = find(before, id);
    if (!instance)
        return core::project_commands::unknown("instance", id);
    const auto &at = *args.member("at");
    if (auto wrong = core::exchange::not_a_place(at))
        return std::move(*wrong);
    Model there = before;
    At place{};
    std::ranges::transform(*at.as<json::Array>(), place.begin(), [](const json::Value &number) { return *number.as<double>(); });
    put_body(there, id, motion_of(place));
    json::Object joint{{"type", {std::string(name_of(solver::Type::fastened))}}, {"still", *args.member("still")}, {"moving", {json::Object{{"place", {id}}}}}};
    if (!instance->parent.empty())
        joint.emplace("into", json::Value{instance->parent});
    auto tried = try_command(there, "add_mate", {std::move(joint)});
    if (auto *clash = std::get_if<Clash>(&tried))
        return Refusal{std::move(clash->reason)};
    auto &result = std::get<Applied>(tried);
    if (const auto *cut = args.member("cut"))
        if (const auto part = library_part_of(before, instance->source)) {
            const auto &body = core::sketch_args::text(*cut, "body");
            if (!core::attach::feature_of(before, body))
                return core::project_commands::unknown("cut.body", body);
            core::library_commands::cut_into(result, part->id, body, *cut->member("at"), *cut->member("joint"));
        }
    return std::move(result);
}

bool never() { return false; }

} // namespace

std::vector<core::Command> offer_commands() { return {{"accept_offer", &accept_offer, &core::always_needs_bodies}}; }

std::vector<core::NamedView> offer_views() {
    return {{"mate_offers", [](const core::Session &session, const json::Value &args) { return offers(*session.document().snapshot(), args, &never); }, true}};
}

std::vector<core::ApartView> offer_apart_views() { return {{"mate_offers", &offers}}; }

} // namespace assembly
