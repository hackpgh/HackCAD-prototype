#include "core/electronics/case_links.h"

#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/electronics/board_shape.h"
#include "core/electronics/cutouts.h"
#include "core/history/chain.h"
#include "core/json_fields.h"
#include "core/kernel/measure.h"
#include "core/naming/names.h"
#include "core/project_commands.h"
#include "core/sketch/args.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using json_fields::text_of;
using kernel::Point2;
using kernel::Vec3;
using State = naming::Outcome::State;

constexpr double STILL = 1e-6; ///< In mm; less is no move.

/** Where the middle of an opening is now, or what became of it. */
std::variant<Point2, State> opening_now(const attach::Bodies &bodies, const CaseLink &link) {
    const auto body = bodies(link.opening.feature);
    if (!body)
        return State::lost;
    const auto outcome = body->find(kernel::Part::edge, link.opening);
    if (outcome.state != State::found)
        return outcome.state;
    const auto found = kernel::opening_of(body->shape(), outcome.numbers.front());
    if (!found)
        return State::lost;
    return Point2{found->centre.x, found->centre.y};
}

/** The axes of a plane along the board, as seen from above. */
std::pair<Point2, Point2> axes(const kernel::Plane &plane) {
    const auto &x = plane.x_axis, &n = plane.normal;
    return {{x.x, x.y}, {n.y * x.z - n.z * x.y, n.z * x.x - n.x * x.z}};
}

/** Moves a sketch within its plane by a way along the board. */
void move(Model &model, const Feature &sketch, Point2 by) {
    const auto [x, y] = axes(attach::place_of(model, sketch).face.plane);
    for (auto &part : model.parts)
        for (std::size_t i = 0; i < part->features.size(); ++i) {
            if (part->features[i]->id != sketch.id)
                continue;
            project_commands::replace(part, [&](core::Part &changed) {
                project_commands::replace(changed.features[i], [&](Feature &its) {
                    auto &attachment = its.params.try_emplace("attachment", json::Value{json::Object{{"plane", {"top"}}}}).first->second;
                    auto fields = *attachment.as<json::Object>();
                    const auto *old = attachment.member("shift") ? attachment.member("shift")->as<json::Array>() : nullptr;
                    const auto was = [&](std::size_t at) { return old && old->size() == 2 && (*old)[at].as<double>() ? *(*old)[at].as<double>() : 0.0; };
                    fields.insert_or_assign("shift", json::Value{json::Array{{was(0) + by.x * x.x + by.y * x.y}, {was(1) + by.x * y.x + by.y * y.y}}});
                    attachment = json::Value{std::move(fields)};
                });
            });
            return;
        }
}

/** A part on a layout. */
using Seat = std::pair<std::string, std::string>;

/** What the parts and openings of a model depend on, through its steps and its links. */
class Ties {
  public:
    explicit Ties(const Model &model) : model_(model), chain_(model) {
        for (const auto &layout : model.layouts)
            for (const auto &placement : layout->placements)
                for (const auto &link : placement.case_links) {
                    const Seat seat{layout->id, placement.part};
                    if (link.drives) {
                        if (const auto from = cutter_of(model, link.opening.path))
                            placed_from_[seat].push_back(from->id);
                    } else if (const auto sketch = moved_by_part(model, link); const auto *its = std::get_if<std::shared_ptr<const Feature>>(&sketch)) {
                        moved_by_[(*its)->id].push_back(seat);
                    }
                }
    }

    const std::map<Seat, std::vector<std::string>> &placed_from() const { return placed_from_; }

    /** The parts that decide where a part comes, by the step that gives it its place: each with the step that leads to it. */
    std::optional<std::vector<Seat>> loop(const Seat &seat) const {
        std::map<Seat, Seat> came;
        std::vector<Seat> open{seat};
        for (std::size_t next = 0; next < open.size(); ++next) {
            const auto one = open[next];
            const auto from = placed_from_.find(one);
            if (from == placed_from_.end())
                continue;
            for (const auto &step : from->second)
                for (const auto &on : parts_behind(step)) {
                    if (on == seat) {
                        std::vector<Seat> between;
                        for (auto back = one; back != seat; back = came.at(back))
                            between.push_back(back);
                        std::ranges::reverse(between);
                        return between;
                    }
                    if (came.emplace(on, one).second)
                        open.push_back(on);
                }
        }
        return std::nullopt;
    }

  private:
    /** The parts whose places a step is built from. */
    std::set<Seat> parts_behind(const std::string &step) const {
        std::set<Seat> found;
        const auto add = [&](const std::string &id) {
            if (const auto moved = moved_by_.find(id); moved != moved_by_.end())
                found.insert(moved->second.begin(), moved->second.end());
            const auto feature = chain_.step(id).feature;
            if (!feature)
                return;
            if (feature->type == "board_component")
                found.insert({text_of({feature->params}, "layout"), text_of({feature->params}, "part")});
            if (feature->type != BOARD_CUTOUTS)
                return;
            const auto board = chain_.step(text_of({feature->params}, "board")).feature;
            const auto read = cutouts_of(model_, *feature);
            const auto *all = std::get_if<Cutouts>(&read);
            if (!board || board->type != "board" || !all)
                return;
            const auto layout = text_of({board->params}, "layout");
            for (const auto &control : all->controls)
                if (control.on)
                    for (const auto &part : control.cap.controls)
                        found.insert({layout, part});
            for (const auto &opening : all->openings)
                if (opening.on)
                    found.insert({layout, opening.port.id.substr(0, opening.port.id.find('/'))});
        };
        // an opening is where its sketch has it, whatever else was cut into the body before
        const auto feature = chain_.step(step).feature;
        const auto sketch = feature ? text_of({feature->params}, "sketch") : std::string();
        const auto &from = chain_.step(sketch).feature ? sketch : step;
        add(from);
        if (feature && feature->type == BOARD_CUTOUTS)
            return found;
        for (const auto &link : chain_.all(from))
            add(link.id);
        return found;
    }

    const Model &model_;
    history::Chain chain_;
    std::map<Seat, std::vector<std::string>> placed_from_;
    std::map<std::string, std::vector<Seat>, std::less<>> moved_by_;
};

bool has_links(const Model &model, bool driving) {
    return std::ranges::any_of(model.layouts, [&](const auto &layout) {
        return std::ranges::any_of(layout->placements, [&](const Placement &one) {
            return std::ranges::any_of(one.case_links, [&](const CaseLink &link) { return link.drives || !driving; });
        });
    });
}

} // namespace

json::Value to_json(const CaseLink &link) {
    json::Object fields{{"opening", attach::to_json(link.opening)}, {"drive", {link.drives ? "case" : "part"}}, {"round", {link.round}}};
    if (!link.state.empty())
        fields.emplace("state", json::Value{link.state});
    return json_fields::joined(link.unknown, std::move(fields));
}

std::vector<CaseLink> case_links_from(const json::Value *value) {
    std::vector<CaseLink> links;
    if (const auto *all = value ? value->as<json::Array>() : nullptr)
        for (const auto &one : *all)
            if (auto opening = attach::part_name_from(one.member("opening")))
                links.push_back({.opening = std::move(*opening), .drives = text_of(one, "drive") != "part", .round = json_fields::yes(one, "round", false),
                                 .state = text_of(one, "state"), .unknown = json_fields::others(one, {"opening", "drive", "round", "state"})});
    return links;
}

Point2 middle_of(const PlacedPart &part, bool round) {
    if (part.library && part.library->electronic->picture) // the window of a display is around its picture
        return on_board(part.spot, part.rotation, part.library->electronic->picture_middle());
    if (round || part.outline.empty())
        return part.spot.at;
    const auto box = box_of(Flat{.core = part.outline});
    return {(box.low.x + box.high.x) / 2, (box.low.y + box.high.y) / 2};
}

std::shared_ptr<const Feature> cutter_of(const Model &model, std::string_view path) {
    const auto ids = naming::ids_in(path);
    std::shared_ptr<const Feature> latest, drawn;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (std::ranges::find(ids, feature->id) != ids.end()) {
                latest = feature;
                if (feature->type == BOARD_CUTOUTS || !text_of({feature->params}, "sketch").empty())
                    drawn = feature;
            }
    return drawn ? drawn : latest;
}

std::variant<std::shared_ptr<const Feature>, std::string> moved_by_part(const Model &model, const CaseLink &link) {
    const auto cutter = cutter_of(model, link.opening.path);
    if (!cutter)
        return "The step that cut the opening is not there.";
    if (cutter->type == BOARD_CUTOUTS)
        return cutter->name + " cuts its openings where the parts are, so they follow the parts already.";
    const auto sketch = attach::feature_of(model, text_of({cutter->params}, "sketch"));
    const auto own = " Draw the opening in a sketch of its own and cut it with Extrude.";
    if (!sketch || sketch->type != "sketch" || cutter->id == link.opening.feature)
        return cutter->name + " was not cut from a sketch of its own, so a part cannot move it." + own;
    const auto read = sketch::from_json(sketch->params);
    const auto *drawing = std::get_if<sketch::Sketch>(&read);
    if (!drawing || sketch::regions(*drawing).list.size() != 1)
        return sketch->name + " holds more than this one opening, and all of it would move." + own;
    if (sketch->params.contains("linkedTo") || std::ranges::any_of(drawing->entities, [](const sketch::Entity &one) { return one.fixed(); }))
        return sketch->name + " follows other geometry, so a part cannot move it." + own;
    const json::Value settings{sketch->params};
    const auto *attachment = settings.member("attachment");
    if (attachment && (attachment->member("joint") || attachment->member("blank")))
        return sketch->name + " lies where a joint or a blank puts it, so a part cannot move it." + own;
    if (std::abs(std::abs(attach::place_of(model, *sketch).face.plane.normal.z) - 1) > 1e-9)
        return sketch->name + " is not parallel to the board, so a part cannot move it along the board.";
    return sketch;
}

const CaseLink *placed_by(const Placement &placement) {
    const auto found = std::ranges::find_if(placement.case_links, &CaseLink::drives);
    return found == placement.case_links.end() ? nullptr : &*found;
}

LinksRead links_read_again(const Model &model) {
    LinksRead result{.layouts = model.layouts, .parts = model.parts};
    if (!has_links(model, false))
        return result;
    const auto bodies = attach::bodies_of(model);
    Model after = model;
    std::set<std::string> moved; // each sketch once: two parts that pull at one never end
    for (auto &layout : after.layouts) {
        Layout now = *layout;
        bool changed = false;
        for (auto &placement : now.placements)
            for (auto &link : placement.case_links) {
                const auto there = opening_now(bodies, link);
                const auto *at = std::get_if<Point2>(&there);
                std::string state = at ? "" : naming::name(std::get<State>(there));
                if (state != link.state) {
                    link.state = std::move(state);
                    changed = true;
                }
                const auto part = at ? placed_part(model, placement) : std::nullopt;
                if (!part)
                    continue;
                const auto middle = middle_of(*part, link.round);
                const Point2 by{at->x - middle.x, at->y - middle.y};
                if (std::hypot(by.x, by.y) < STILL)
                    continue;
                if (link.drives) {
                    placement.spot->at.x += by.x;
                    placement.spot->at.y += by.y;
                    changed = true;
                } else if (const auto sketch = moved_by_part(model, link); const auto *its = std::get_if<std::shared_ptr<const Feature>>(&sketch)) {
                    if (!(*its)->params.contains("lastPlane") && moved.insert((*its)->id).second) {
                        move(after, **its, {-by.x, -by.y});
                        result.behind = true;
                    }
                }
            }
        if (changed) {
            layout = std::make_shared<const Layout>(std::move(now));
            result.behind = true;
        }
    }
    result.layouts = std::move(after.layouts);
    result.parts = std::move(after.parts);
    return result;
}

std::optional<Refusal> refuse_case_loop(const Model &before, const Model &after) {
    if ((before.parts == after.parts && before.layouts == after.layouts) || !has_links(after, true))
        return std::nullopt;
    const Ties now(after);
    std::optional<Ties> then;
    for (const auto &[seat, steps] : now.placed_from()) {
        const auto between = now.loop(seat);
        if (!between)
            continue;
        if (!then)
            then.emplace(before);
        if (then->loop(seat))
            continue;
        const auto &name = attach::feature_of(after, steps.front())->name;
        std::string through;
        for (const auto &one : *between)
            through += (through.empty() ? ", by way of " : ", ") + one.second;
        return Refusal{"drive_cycle: " + seat.second + " takes its place from " + name + ", and " + name + " depends on the place of " + seat.second + through +
                       ". One of them has to come first. Nothing was changed."};
    }
    return std::nullopt;
}

} // namespace core::electronics
