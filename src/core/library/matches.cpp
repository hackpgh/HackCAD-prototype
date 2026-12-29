/**
 * @file
 * The view `part_matches` (R-LIB-005 C1, C2, C4): the joints that a library part may make with the flat face it is dropped on,
 * best first. Each round piece of its footprint is tried in each round hole of the face near the drop, turned by 0, 90, 180 and
 * 270 degrees about the face's normal; a joint counts the pieces that then sit in a hole of their size. The last proposal seats
 * the part on the face where it was dropped, in no hole.
 */
#include "core/library/matches.h"

#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/eval/model_library.h"
#include "core/eval/plan.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/motion.h"
#include "core/library/build.h"
#include "core/library/insert_commands.h"
#include "core/library/part.h"
#include "core/session.h"
#include "core/sketch/args.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::library_commands {
namespace {

using kernel::Vec3;

constexpr double SAME_PLACE = 0.05; ///< mm: a piece is in a hole when their axes are this close on the face.
constexpr double NARROWER = 0.2;    ///< mm: a hole may be this much narrower than the piece,
constexpr double WIDER = 1.0;       ///< and this much wider.
constexpr std::string_view SETTING = "set.";

Vec3 minus(const Vec3 &a, const Vec3 &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 plus(const Vec3 &a, const Vec3 &b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 times(const Vec3 &a, double k) { return {a.x * k, a.y * k, a.z * k}; }
double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

/** How far apart two points are, seen along a normal. */
double apart_on(const Vec3 &a, const Vec3 &b, const Vec3 &normal) {
    const auto off = minus(a, b);
    const auto aside = minus(off, times(normal, dot(off, normal)));
    return std::sqrt(dot(aside, aside));
}

/** A round hole of the host that crosses the face: where its axis meets the face, its diameter and the name of its face. */
struct Hole {
    Vec3 point;
    double diameter = 0;
    std::string path;
};

/** A joint that may be made. */
struct Proposal {
    std::size_t matches = 0;
    double misfit = 0;   ///< The sum of how much each hole's diameter differs from its piece's.
    double distance = 0; ///< From the drop to the hole of the piece that is joined.
    int degrees = 0;     ///< About the face's normal.
    std::size_t cut = 0; ///< 1 for the first piece of the footprint.
    std::string hole;    ///< Its name.
    Vec3 point;          ///< Where it meets the face.
    double piece = 0, bore = 0; ///< The two diameters.
    std::array<double, 9> full{};
    Vec3 shift;
};

/** Whether `a` is a better joint than `b` (C2): more pieces in holes, then holes of their size, then near the drop. */
bool better(const Proposal &a, const Proposal &b) {
    if (a.matches != b.matches)
        return a.matches > b.matches;
    if (std::abs(a.misfit - b.misfit) > 1e-6)
        return a.misfit < b.misfit;
    if (std::abs(a.distance - b.distance) > 1e-6)
        return a.distance < b.distance;
    return a.degrees < b.degrees;
}

/** Whether two proposals put the part at the same place. */
bool same_place(const Proposal &a, const Proposal &b) {
    for (std::size_t i = 0; i < a.full.size(); ++i)
        if (std::abs(a.full[i] - b.full[i]) > 1e-6)
            return false;
    return std::sqrt(dot(minus(a.shift, b.shift), minus(a.shift, b.shift))) < 1e-4;
}

/** A turn about z, by rows. */
std::array<double, 9> about_z(int degrees) {
    const auto angle = degrees * std::numbers::pi / 180;
    const auto c = std::round(std::cos(angle) * 1e12) / 1e12;
    const auto s = std::round(std::sin(angle) * 1e12) / 1e12;
    return {c, -s, 0, s, c, 0, 0, 0, 1};
}

/** The round holes of a body that cross a flat face with a normal through `centre`. */
std::vector<Hole> holes_of(const attach::Body &body, const std::string &feature, const Vec3 &centre, const Vec3 &normal) {
    const auto &shape = body.shape();
    const auto bores = kernel::bores(shape);
    std::vector<std::uint32_t> numbers(kernel::face_count(shape));
    for (std::uint32_t i = 0; i < numbers.size(); ++i)
        numbers[i] = i + 1;
    const auto looks = kernel::looks(shape, kernel::Part::face, numbers);
    std::vector<Hole> holes;
    if (!bores || !looks)
        return holes;
    for (std::size_t i = 0; i < looks->size(); ++i) {
        const auto &face = (*looks)[i];
        if (face.form != kernel::Form::cylinder || !face.direction || std::abs(dot(*face.direction, normal)) < 0.999)
            continue;
        const auto axis = *face.direction;
        const auto point = plus(face.centre, times(axis, dot(minus(centre, face.centre), normal) / dot(axis, normal)));
        const auto bore = std::find_if(bores->begin(), bores->end(), [&](const kernel::Bore &one) {
            const auto along = dot(minus(point, one.start), one.direction);
            return std::abs(dot(one.direction, normal)) > 0.999 && apart_on(point, one.start, one.direction) < 1e-3 &&
                   along > -1e-3 && along < one.length + 1e-3;
        });
        if (bore == bores->end())
            continue;
        if (std::any_of(holes.begin(), holes.end(), [&](const Hole &hole) { return apart_on(hole.point, point, normal) < 1e-3; }))
            continue; // another face of the same hole
        if (const auto name = body.name_of(kernel::Part::face, numbers[i], feature))
            holes.push_back({.point = point, .diameter = bore->diameter, .path = name->path});
    }
    return holes;
}

/** The library part of a feature and its settings as the plan works them out. */
std::optional<std::pair<library::Part, library::Settings>> part_and_settings(const Model &model, const std::string &feature) {
    const auto plan = eval::plan_of(model, feature);
    const auto *body = eval::body_in(plan, feature);
    if (!body || body->steps.empty() || !body->steps.front().data)
        return std::nullopt;
    const auto &step = body->steps.front();
    auto read = library::read_part(*step.data, library::Origin::project);
    auto *part = std::get_if<library::Part>(&read);
    if (!part)
        return std::nullopt;
    library::Settings settings;
    for (const auto &[name, text] : step.references)
        if (name.starts_with(SETTING))
            settings.emplace(name.substr(SETTING.size()), text);
    return std::pair{std::move(*part), std::move(settings)};
}

/** The size that a feature names. */
std::string size_of(const Model &model, const std::string &feature) {
    const auto found = attach::feature_of(model, feature);
    if (!found)
        return {};
    const auto size = found->params.find("size");
    const auto *text = size != found->params.end() ? size->second.as<std::string>() : nullptr;
    return text ? *text : std::string();
}

/** A number of a list argument; `otherwise` when it is not there. */
double number_at(const json::Value *list, std::size_t i, double otherwise) {
    const auto *items = list ? list->as<json::Array>() : nullptr;
    const auto *value = items && i < items->size() ? (*items)[i].as<double>() : nullptr;
    return value ? *value : otherwise;
}

/** Tries each round piece in each hole near the drop at each quarter turn; joints that put the part at one place once (C1). */
std::vector<Proposal> proposals(const std::vector<library::PlacedCut> &pieces, const std::vector<bool> &round,
                                const std::vector<Hole> &holes, const Vec3 &normal, const Vec3 &drop, double reach) {
    const auto fits = [](double piece, double hole) { return hole >= piece - NARROWER && hole <= piece + WIDER; };
    std::vector<Proposal> found;
    for (const auto &anchor : holes) {
        const auto distance = apart_on(anchor.point, drop, normal);
        if (distance - anchor.diameter / 2 > reach)
            continue;
        for (std::size_t k = 0; k < pieces.size(); ++k) {
            if (!round[k] || !fits(pieces[k].diameter, anchor.diameter))
                continue;
            for (const int degrees : {0, 90, 180, 270}) {
                Proposal proposal{.matches = 0,
                                  .misfit = 0,
                                  .distance = distance,
                                  .degrees = degrees,
                                  .cut = k + 1,
                                  .hole = anchor.path,
                                  .point = anchor.point,
                                  .piece = pieces[k].diameter,
                                  .bore = anchor.diameter,
                                  .full = eval::model_library::onto_face(about_z(degrees), normal),
                                  .shift = {}};
                proposal.shift = minus(anchor.point, kernel::applied({proposal.full, {}}, pieces[k].at));
                for (std::size_t j = 0; j < pieces.size(); ++j) {
                    if (!round[j])
                        continue;
                    const auto at = kernel::applied({proposal.full, proposal.shift}, pieces[j].at);
                    const auto hole = std::find_if(holes.begin(), holes.end(), [&](const Hole &one) {
                        return apart_on(one.point, at, normal) < SAME_PLACE && fits(pieces[j].diameter, one.diameter);
                    });
                    if (hole == holes.end())
                        continue;
                    ++proposal.matches;
                    proposal.misfit += std::abs(hole->diameter - pieces[j].diameter);
                }
                found.push_back(std::move(proposal));
            }
        }
    }
    std::stable_sort(found.begin(), found.end(), better);
    std::vector<Proposal> kept;
    for (auto &one : found)
        if (std::none_of(kept.begin(), kept.end(), [&](const Proposal &other) { return same_place(one, other); }))
            kept.push_back(std::move(one));
    return kept;
}

/** Three numbers of the arguments; nothing when they are not there. */
std::optional<Vec3> point_in(const json::Value *list) {
    if (!list || !list->as<json::Array>() || list->as<json::Array>()->size() < 3)
        return std::nullopt;
    return Vec3{number_at(list, 0, 0), number_at(list, 1, 0), number_at(list, 2, 0)};
}

} // namespace

json::Value place_of(const Match &match) {
    json::Array numbers;
    for (const double number : about_z(match.degrees))
        numbers.push_back({number});
    const auto shift = match.hole.empty() ? match.point : Vec3{};
    for (const double number : {shift.x, shift.y, shift.z})
        numbers.push_back({number});
    return json::Value{std::move(numbers)};
}

json::Value joint_of(const Match &match, const std::string &body, const std::string &face) {
    json::Object joint{{"body", {body}}, {"face", {face}}};
    if (!match.hole.empty()) {
        joint.emplace("hole", json::Value{match.hole});
        joint.emplace("cut", json::Value{static_cast<double>(match.cut)});
    }
    return {std::move(joint)};
}

std::variant<Matches, std::string> matches_on(const Model &model, const std::string &feature, const Drop &drop) {
    const auto clicked = attach::clicked_face(model, drop.body, drop.face);
    if (const auto *why = std::get_if<std::string>(&clicked))
        return *why;
    const auto &[shape, face, name] = std::get<attach::ClickedFace>(clicked);
    const auto looks = kernel::looks(shape, kernel::Part::face, {face});
    if (!looks || looks->empty() || looks->front().form != kernel::Form::flat || !looks->front().direction)
        return std::string("A part sits on a flat face.");
    const auto normal = *looks->front().direction;
    const auto centre = looks->front().centre;
    const auto found = part_and_settings(model, feature);
    if (!found)
        return "There is no library part " + feature + ".";
    const auto &[part, settings] = *found;
    const auto size = size_of(model, feature);
    const auto made = library::cuts_of(part, size, settings, {});
    const auto *pieces = std::get_if<std::vector<library::PlacedCut>>(&made);
    if (!pieces)
        return std::get<Refusal>(made).reason;
    std::vector<bool> round;
    for (const auto &cut : part.footprint)
        round.push_back(cut.shape != "slot");
    const auto host = attach::bodies_of(model)(drop.body);
    const auto holes = host ? holes_of(*host, drop.body, centre, normal) : std::vector<Hole>{};
    const auto at = drop.at.value_or(centre);
    Matches all{.face = name.path, .pieces = static_cast<std::size_t>(std::count(round.begin(), round.end(), true)), .in_holes = {}, .seated = {}};
    for (auto &one : proposals(*pieces, round, holes, normal, at, drop.reach.value_or(std::numeric_limits<double>::infinity())))
        if (one.matches > 0)
            all.in_holes.push_back({.matches = one.matches, .degrees = one.degrees, .cut = one.cut, .hole = std::move(one.hole), .point = one.point,
                                    .piece = one.piece, .bore = one.bore, .place = {one.full, one.shift}});
    Vec3 seat;
    if (const auto *connector = library::connector_of(part))
        if (const auto place = library::place_of(*connector, part, size, settings); std::holds_alternative<Vec3>(place))
            seat = std::get<Vec3>(place);
    for (const int degrees : {0, 90, 180, 270}) { // its seat comes down on the face, as eval::model_library::placement() has it
        const auto turn = eval::model_library::onto_face(about_z(degrees), normal);
        const auto high = dot(minus(plus(at, kernel::turned_by({turn, {}}, seat)), centre), normal);
        all.seated.push_back({.matches = 0, .degrees = degrees, .cut = 0, .hole = {}, .point = at, .piece = 0, .bore = 0,
                              .place = {turn, minus(at, times(normal, high))}});
    }
    return all;
}

json::Value read_part_matches(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto *reach = args.member("reach");
    const auto &body = sketch_args::text(args, "body");
    auto found = matches_on(*model, sketch_args::text(args, "feature"),
                            {.body = body, .face = *args.member("face")->as<double>(), .at = point_in(args.member("at")),
                             .reach = reach ? std::optional(*reach->as<double>()) : std::nullopt});
    if (const auto *why = std::get_if<std::string>(&found))
        return sketch_args::problem(*why);
    auto &matches = std::get<Matches>(found);
    matches.in_holes.push_back(matches.seated.front()); // seated where it was dropped, in no hole (C4): always the last one
    json::Array list;
    for (const auto &one : matches.in_holes)
        list.push_back({json::Object{{"matches", {static_cast<double>(one.matches)}},
                                     {"of", {static_cast<double>(matches.pieces)}},
                                     {"turn", {static_cast<double>(one.degrees)}},
                                     {"at", place_of(one)},
                                     {"joint", joint_of(one, body, matches.face)}}});
    return {json::Object{{"proposals", {std::move(list)}}}};
}

} // namespace core::library_commands
