#include "core/assembly/placing_ends.h"

#include "core/assembly/instances.h"
#include "core/assembly/lists.h"
#include "core/assembly/mate_commands.h"
#include "core/assembly/mate_frames.h"
#include "core/assembly/mate_picks.h"
#include "core/assembly/scene.h"
#include "core/assembly/shelf_parts.h"
#include "core/attach/body.h"
#include "core/kernel/face.h"
#include "core/kernel/measure.h"
#include "core/naming/names.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using core::Model;
using kernel::Form;
using kernel::Part;
using State = naming::Outcome::State;

/** What there is at a face, an edge or a corner. */
struct There {
    Sort sort = Sort::point;
    At frame = HERE;
    std::string words;
    bool opening = false;
    std::optional<Vec3> faces;
};

At at_point(const Vec3 &point) { return at_of(kernel::shifted(point)); }
Vec3 point_of(const At &at) { return {at[9], at[10], at[11]}; }

/** The box around all solids of an instance, along the axes of the last part of the place. */
std::optional<Box> fills(const Model &model, const core::attach::Bodies &bodies, const std::string &parent, const std::string &place, const kernel::Motion &into) {
    const auto there = reached(model, parent, place);
    if (!there)
        return std::nullopt;
    if (there->instance->kind != "assembly")
        return box_in(model, bodies, parent, place, into);
    std::optional<Box> all;
    for (const auto &one : model.instances)
        if (one->parent == there->instance->source)
            if (const auto box = fills(model, bodies, parent, place + "/" + one->id, into))
                all = all ? around(*all, *box) : *box;
    return all;
}

/** The name of the step that cut an opening: the latest one among the names of an edge. */
std::string cut_by(const Model &model, const std::string &path) {
    std::string name;
    const auto ids = naming::ids_in(path);
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (std::ranges::find(ids, feature->id) != ids.end())
                name = feature->name;
    return name.empty() ? "opening" : name;
}

std::optional<There> there_is(const Model &model, const core::attach::Body &body, Part kind, std::uint32_t number, const std::string &path, bool opening) {
    if (opening && kind == Part::edge)
        if (const auto its = kernel::opening_of(body.shape(), number))
            return There{.sort = Sort::plane,
                         .frame = frame_of(its->centre, its->normal, kernel::level_axis(its->normal)),
                         .words = cut_by(model, path),
                         .opening = true,
                         .faces = its->normal};
    const auto found = found_on(body, kind, number);
    const auto looks = kernel::looks(body.shape(), kind, {number});
    if (!found || !looks || looks->empty())
        return std::nullopt;
    const auto &its = looks->front();
    There there{.sort = found->sort, .frame = found->frame, .words = found->words, .opening = false, .faces = {}};
    if (found->sort == Sort::point)
        return there;
    const Vec3 way = column(motion_of(found->frame), 2);
    auto point = its.centre;
    if (its.form == Form::circle || its.form == Form::cylinder) { // the middle of the axis, not of the arc that is left of it
        const auto on_axis = point_of(found->frame);
        point = its.form == Form::circle ? on_axis : add(on_axis, way, dot(add(its.centre, on_axis, -1), way));
    }
    there.frame = frame_of(point, way, column(motion_of(found->frame), 0));
    if (its.form == Form::circle || its.form == Form::flat)
        there.faces = way;
    return there;
}

/** The middles of whole parts by their source, so that ten equal parts are measured once. */
using Middles = std::map<std::string, std::optional<Vec3>>;

void read_again(const Model &model, const core::attach::Bodies &bodies, const std::string &parent, Spot &spot, Middles &middles) {
    auto &end = spot.end;
    const auto there = reached(model, parent, end.place);
    if (!there)
        return;
    std::optional<At> next;
    if (end.on == "part") {
        if (end.sort == Sort::point)
            return; // a fixed place, such as that of a locked part
        const auto &source = there->instance->source;
        if (!middles.contains(source))
            middles.emplace(source, middle_in(model, bodies, parent, end.place));
        const auto &now = middles.at(source);
        if (!now)
            return; // its shape is being worked out
        next = at_point(*now);
    } else {
        const auto kind = part_named(end.on);
        const auto *part = core::attach::part_of(model, end.name.feature);
        const auto body = kind && part && part->id == there->instance->source ? bodies(end.name.feature) : nullptr;
        const auto outcome = body ? body->find(*kind, end.name, end.sort == Sort::plane && !spot.opening ? naming::Takes::plane : naming::Takes::one) : naming::Outcome{};
        const auto found = outcome.state == State::found ? there_is(model, *body, *kind, outcome.numbers.front(), end.name.path, spot.opening) : std::nullopt;
        if (!found || found->sort != end.sort || found->opening != spot.opening) {
            end.state = naming::name(outcome.state == State::likely ? State::likely : State::lost);
            return;
        }
        end.state.clear();
        end.name.seen = body->looks(*kind, outcome.numbers, end.name.path);
        if (spot.opening)
            spot.words = found->words;
        // Turned as before as far as it can be, so that nothing jumps.
        const auto was = motion_of(end.frame);
        auto way = column(motion_of(found->frame), 2);
        if (end.sort == Sort::line && dot(way, column(was, 2)) < 0)
            way = {-way.x, -way.y, -way.z};
        next = end.sort == Sort::point ? found->frame : frame_of(point_of(found->frame), way, column(was, 0));
    }
    if (!std::ranges::equal(*next, end.frame, [](double a, double b) { return std::abs(a - b) < 1e-9; })) // so that reading it twice changes nothing
        end.frame = *next;
}

} // namespace

Vec3 SpotPicked::at() const { return kernel::applied(part(), point_of(spot.end.frame)); }

std::optional<Vec3> middle_in(const Model &model, const core::attach::Bodies &bodies, const std::string &parent, const std::string &place) {
    const auto stands = stands_in(model, parent, place);
    const auto box = stands ? fills(model, bodies, parent, place, back(*stands)) : std::nullopt;
    return box ? std::optional(middle(*box)) : std::nullopt;
}

std::optional<SpotPicked> spot_kept(const Model &model, const std::string &parent, const Spot &spot) {
    const auto there = reached(model, parent, spot.end.place);
    if (!there)
        return std::nullopt;
    SpotPicked result{.spot = spot, .body = motion_of(find(model, spot.end.body())->at), .in_body = there->in_body};
    if (spot.end.sort == Sort::plane || (spot.end.sort == Sort::line && spot.words.starts_with("round edge")))
        result.faces = column(motion_of(spot.end.frame), 2);
    return result;
}

std::variant<SpotPicked, Clash> spot_picked(const Model &model, const core::attach::Bodies &bodies, const std::string &parent, const json::Value &pick,
                                            const char *field, bool openings) {
    Spot spot;
    auto &end = spot.end;
    end.place = text_in(pick, "place");
    const auto there = reached(model, parent, end.place);
    if (!there)
        return missing(field, end.place);
    if (pick.member("on"))
        end.on = text_in(pick, "on");
    std::optional<Vec3> faces;
    if (const auto kind = part_named(end.on)) {
        const auto name = core::attach::part_name_from(pick.member("name"));
        if (!name)
            return Clash{"`args." + std::string(field) + "` says no name of what was picked."};
        const auto &called = there->instance->name;
        const auto *part = core::attach::part_of(model, name->feature);
        if (!part || part->id != there->instance->source)
            return Clash{"What was picked is not on " + called + "."};
        const auto body = bodies(name->feature);
        if (!body)
            return Clash{called + " has no shape to place by."};
        const auto outcome = body->find(*kind, *name);
        if (outcome.state != State::found)
            return Clash{"What was picked on " + called + " is no longer there. Pick it again."};
        const bool asked = flag(pick, "opening");
        const auto found = there_is(model, *body, *kind, outcome.numbers.front(), name->path, asked || openings);
        if (!found)
            return Clash{"What was picked on " + called + " has no middle to place by. Pick a flat face, something round, a straight edge or a corner."};
        if (asked && !found->opening)
            return Clash{"The edge that was picked on " + called + " is on no opening of a flat face."};
        end.name = *name;
        end.name.seen = body->looks(*kind, outcome.numbers, name->path);
        end.sort = found->sort;
        end.frame = found->frame;
        spot.opening = found->opening;
        spot.words = found->words;
        faces = found->faces;
    } else {
        end.frame = at_point(middle_in(model, bodies, parent, end.place).value_or(Vec3{}));
    }
    auto result = *spot_kept(model, parent, spot);
    result.faces = faces;
    return result;
}

std::vector<std::shared_ptr<const Placing>> placings_read_again(const Model &model) {
    auto all = model.placings;
    if (all.empty())
        return all;
    const auto bodies = core::attach::bodies_of(model);
    Middles middles;
    for (auto &placing : all) {
        auto now = *placing;
        for (auto &spot : now.ends)
            read_again(model, bodies, now.parent, spot, middles);
        if (json::write(to_json(now)) != json::write(to_json(*placing)))
            placing = std::make_shared<const Placing>(std::move(now));
    }
    return all;
}

} // namespace assembly
