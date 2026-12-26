/**
 * @file
 * The shape of a library part in a sketch (R-LIB-019): the commands `add_part_shape`, whose lines are ordinary ones, and
 * `show_part_shape`, a reference as an overlay of another sketch is, and the view `part_shapes` with what the part looks like from
 * each side. Neither command adds the part; a reference keeps the part's file in the project, so that it says what it is of there too.
 */
#include "core/library/insert_commands.h"

#include "core/attach/follow.h"
#include "core/command_support.h"
#include "core/eval/model_library.h"
#include "core/json_fields.h"
#include "core/library/build.h"
#include "core/library/part.h"
#include "core/library/side_shape.h"
#include "core/library/view.h"
#include "core/params/names.h"
#include "core/session.h"
#include "core/sketch/commands.h"
#include "core/sketch/overlay.h"
#include "core/sketch/placed.h"
#include "core/sketch/views.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <list>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::library_commands {
namespace {

using namespace command_support;
using json_fields::text_of;

constexpr std::array SIDES{library::Side::top, library::Side::front, library::Side::side};

/** A library part at a size with its settings worked out. */
struct Chosen {
    std::string file;
    library::Part part;
    std::string size;
    library::Settings settings;
};

/** What a chosen part looks like from a side, or why it has no shape from there. */
struct Seen {
    std::string name; ///< The part and its size.
    std::variant<library::SideShape, Refusal> shape;
};

/**
 * The shapes that were made last. The window reads them beside itself for its pictures (part_shapes), so that the command that
 * follows has them at once and does not build the part again while the window waits. What it holds never changes.
 */
class LastShapes {
  public:
    std::shared_ptr<const Seen> find(const Chosen &of, library::Side side, bool inner) {
        const std::scoped_lock held(lock_);
        const auto found = std::find_if(kept_.begin(), kept_.end(), [&](const Kept &one) {
            return one.side == side && one.inner == inner && one.size == of.size && one.settings == of.settings && one.file == of.file;
        });
        if (found == kept_.end())
            return nullptr;
        kept_.splice(kept_.begin(), kept_, found);
        return kept_.front().seen;
    }
    void keep(const Chosen &of, library::Side side, bool inner, std::shared_ptr<const Seen> seen) {
        const std::scoped_lock held(lock_);
        kept_.push_front({of.file, of.size, of.settings, side, inner, std::move(seen)});
        if (kept_.size() > MOST)
            kept_.pop_back();
    }

  private:
    struct Kept {
        std::string file, size;
        library::Settings settings;
        library::Side side;
        bool inner;
        std::shared_ptr<const Seen> seen;
    };
    static constexpr std::size_t MOST = 24; // three sides, with and without inner edges, of four parts

    std::mutex lock_;
    std::list<Kept> kept_; // the one used last first
};

LastShapes &last_shapes() {
    static LastShapes shapes;
    return shapes;
}

/** The part that the arguments ask for, or why it cannot be had; `in` is the part of the project whose parameters its settings use. */
std::variant<Chosen, Refusal> chosen(const Model &model, const std::string &in, const json::Value &args) {
    auto read = library::read_part(text(args, "file"), library::Origin::project);
    if (const auto *refusal = std::get_if<Refusal>(&read))
        return Refusal{"`args.file` is not a library part: " + refusal->reason};
    Chosen out{text(args, "file"), std::get<library::Part>(std::move(read)), {}, {}};
    out.size = args.member("size") ? text_of(args, "size") : std::string(library::shown_size(out.part));
    if (!(out.size.empty() && out.part.sizes.empty()) && !library::find_size(out.part, out.size))
        return Refusal{out.part.name + " has no size \"" + out.size + "\"."};
    auto work = model;
    Feature asked;
    if (auto wrong = take_settings(work, in, out.part, out.size, asked, args.member("settings")))
        return *wrong;
    if (asked.formulas.empty())
        return out;
    const params::Names names(work);
    constexpr std::string_view SETTING = "set.";
    for (const auto &[field, formula] : asked.formulas) {
        const auto name = field.substr(SETTING.size());
        std::string problem;
        const auto value = eval::model_library::setting_value(names, in, formula, problem);
        if (!value)
            return Refusal{"`args.settings." + name + "`: " + problem};
        out.settings.emplace(name, *value);
    }
    return out;
}

/** What a part looks like from some sides, built at most once; those that `stop` came before are left out. */
std::vector<std::shared_ptr<const Seen>> seen_from(const Chosen &of, const std::vector<library::Side> &sides, bool inner, const std::function<bool()> &stop) {
    std::vector<std::shared_ptr<const Seen>> all;
    std::optional<std::variant<library::SidePart, Refusal>> built;
    for (const auto side : sides) {
        auto seen = last_shapes().find(of, side, inner);
        if (!seen) {
            if (stop && stop())
                return all;
            if (!built)
                built = library::side_part(of.part, of.size, of.settings);
            if (const auto *refusal = std::get_if<Refusal>(&*built)) {
                seen = std::make_shared<const Seen>(Seen{of.part.name, *refusal});
            } else {
                const auto &part = std::get<library::SidePart>(*built);
                seen = std::make_shared<const Seen>(Seen{part.name, library::shape_from(part, side, inner)});
            }
            last_shapes().keep(of, side, inner, seen);
        }
        all.push_back(std::move(seen));
    }
    return all;
}

/** The part of the project that a sketch is in; empty when there is no such sketch. */
std::string part_of_sketch(const Model &model, const json::Value &args) { return part_id_of(model, text(args, "feature")); }

/** A part, and its shape from the side that the arguments name. */
struct Asked {
    Chosen of;
    library::Side side = library::Side::top;
    bool inner = false;
    std::shared_ptr<const Seen> seen;
    const library::SideShape &shape() const { return std::get<library::SideShape>(seen->shape); }
};

std::variant<Asked, Refusal> asked_for(const Model &model, const json::Value &args) {
    auto of = chosen(model, part_of_sketch(model, args), args);
    if (const auto *refusal = std::get_if<Refusal>(&of))
        return *refusal;
    Asked asked{std::get<Chosen>(std::move(of)), *library::side_named(text(args, "side")), json_fields::yes(args, "inner", false), nullptr};
    asked.seen = seen_from(asked.of, {asked.side}, asked.inner, {}).front();
    if (const auto *refusal = std::get_if<Refusal>(&asked.seen->shape))
        return *refusal;
    return asked;
}

/** Where the arguments put the middle of the shape, and how it is turned there (C3). */
sketch::Placement placement_of(const json::Value &args) {
    sketch::Placement at;
    if (const auto *position = args.member("position")) {
        const auto to = sketch_args::point_of(*position);
        at.position = {to->x, to->y};
    }
    at.turns = static_cast<int>(json_fields::number_of(args, "rotation", 0));
    at.mirrored = json_fields::yes(args, "mirrored", false);
    return at;
}

Outcome add_part_shape(const Model &before, const json::Value &args) {
    return sketch_commands::with_sketch(before, args, [&](const sketch::Sketch &was) -> Changed {
        const auto asked = asked_for(before, args);
        if (const auto *refusal = std::get_if<Refusal>(&asked))
            return *refusal;
        auto moved = sketch::moved(std::get<Asked>(asked).shape().sketch, sketch::rigid_of(placement_of(args)));
        if (auto *why = std::get_if<std::string>(&moved))
            return Refusal{std::move(*why)};
        return sketch::joined(was, std::get<sketch::Moved>(moved).sketch).sketch;
    });
}

Outcome show_part_shape(const Model &before, const json::Value &args) {
    std::optional<library::Part> part;
    auto shown = sketch_commands::with_sketch(before, args, [&](const sketch::Sketch &was) -> Changed {
        const auto read = asked_for(before, args);
        if (const auto *refusal = std::get_if<Refusal>(&read))
            return *refusal;
        const auto &asked = std::get<Asked>(read);
        part = asked.of.part;
        const auto at = placement_of(args);
        auto made = was;
        sketch::Overlay overlay;
        overlay.id = "overlay-" + std::to_string(++made.last_overlay);
        overlay.name = asked.seen->name + ", " + library::name_of(asked.side);
        overlay.part = sketch::OverlaidPart{.part = part->id,
                                            .version = part->version,
                                            .size = asked.of.size,
                                            .settings = asked.of.settings,
                                            .side = library::name_of(asked.side),
                                            .inner = asked.inner};
        overlay.shift = at.position;
        overlay.turns = at.turns;
        overlay.mirrored = at.mirrored;
        made.overlays.push_back(overlay);
        sketch::put(made, overlay.id, sketch::shown(asked.shape().sketch, {}, overlay), &attach::follow);
        return made;
    });
    // A copy that the project has stays as it is: an inserted part may use it, and only update_part changes that one.
    if (auto *applied = std::get_if<Applied>(&shown); applied && !applied->model.library.contains(part->id))
        library::keep(applied->model, *part);
    return shown;
}

json::Value read_shapes(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto of = chosen(model, part_of_sketch(model, args), args);
    if (const auto *refusal = std::get_if<Refusal>(&of))
        return sketch_args::problem(refusal->reason);
    const auto seen = seen_from(std::get<Chosen>(of), {SIDES.begin(), SIDES.end()}, json_fields::yes(args, "inner", false), stop);
    if (seen.size() < SIDES.size())
        return sketch_args::problem("Stopped"); // nobody waits for it any more
    json::Object sides;
    for (std::size_t i = 0; i < SIDES.size(); ++i) {
        json::Object one;
        if (const auto *refusal = std::get_if<Refusal>(&seen[i]->shape)) {
            one.emplace("refused", json::Value{refusal->reason});
        } else {
            const auto &shape = std::get<library::SideShape>(seen[i]->shape);
            one.emplace("entities", sketch_views::drawn(shape.sketch, nullptr));
            one.emplace("heldAsOne", json::Value{shape.held_as_one});
        }
        sides.emplace(library::name_of(SIDES[i]), json::Value{std::move(one)});
    }
    return {json::Object{{"name", {seen.front()->name}}, {"sides", {std::move(sides)}}}};
}

json::Value read_shapes_here(const Session &session, const json::Value &args) { return read_shapes(*session.document().snapshot(), args, {}); }

} // namespace

std::vector<Command> shape_commands() { return {{"add_part_shape", &add_part_shape}, {"show_part_shape", &show_part_shape}}; }

NamedView shapes_view() { return {.name = "part_shapes", .read = &read_shapes_here, .needs_bodies = false}; }

ApartView shapes_apart_view() { return {.name = "part_shapes", .read = &read_shapes}; }

} // namespace core::library_commands
