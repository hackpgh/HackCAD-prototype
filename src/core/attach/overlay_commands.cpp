#include "core/attach/overlay_commands.h"

#include "core/attach/attachment.h"
#include "core/attach/follow.h"
#include "core/attach/overlays.h"
#include "core/attach/projection.h"
#include "core/command_support.h"
#include "core/sketch/commands.h"
#include "core/sketch/overlay.h"
#include "core/sketch/placed.h"
#include "core/sketch/views.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::attach {
namespace {

using namespace command_support;
using sketch_args::names_in;
using sketch_args::point_of;

/** The sketch that is dropped on another one, or why it cannot be used there at all. */
std::variant<sketch::Sketch, Refusal> dropped(const Model &model, const std::string &open, const std::string &from) {
    const auto found = sketch_args::find_sketch(model, from);
    if (from == open)
        return Refusal{"This is the sketch that is open"};
    auto read = sketch_commands::read(model, from);
    if (auto *refused = std::get_if<Refusal>(&read))
        return std::move(*refused);
    const auto &sketch = std::get<sketch::Sketch>(read);
    if (std::all_of(sketch.entities.begin(), sketch.entities.end(), [](const sketch::Entity &one) { return one.overlay.has_value(); }))
        return Refusal{"There is nothing in " + found.feature->name + " yet"};
    return read;
}

/** The map as a move that keeps sizes and turns by quarters; one that changes nothing when it is none. */
sketch::Rigid move_of(const sketch::Affine &map) {
    std::array<int, 4> whole{};
    const std::array<double, 4> all{map.xx, map.xy, map.yx, map.yy};
    for (std::size_t i = 0; i < all.size(); ++i) {
        whole[i] = static_cast<int>(std::lround(all[i]));
        if (std::abs(all[i] - whole[i]) > 1e-9)
            return {};
    }
    if (!map.keeps_sizes())
        return {};
    return {whole[0], whole[1], whole[2], whole[3], map.shift};
}

/** A sketch with another one copied into it (R-SKT-040 C5). */
struct Added {
    sketch::Joined joined;
    sketch_commands::Kept formulas;
};

std::variant<Added, Refusal> add(const Model &model, const std::string &open, const sketch::Sketch &was, const std::string &from) {
    auto read = dropped(model, open, from);
    if (auto *refused = std::get_if<Refusal>(&read))
        return std::move(*refused);
    auto source = sketch::without_overlays(std::get<sketch::Sketch>(read));
    std::vector<std::string> projected; // they become ordinary locked shapes, as in a copy
    for (const auto &entity : source.entities)
        if (entity.reference && entity.source)
            projected.push_back(entity.id);
    if (!projected.empty()) {
        auto broken = break_link(source, projected);
        if (auto *why = std::get_if<std::string>(&broken))
            return Refusal{std::move(*why)};
        source = std::get<sketch::Sketch>(std::move(broken));
    }
    auto moved = sketch::moved(source, move_of(seen_from(model, from, open)));
    if (auto *why = std::get_if<std::string>(&moved))
        return Refusal{std::move(*why)};
    const auto &copy = std::get<sketch::Moved>(moved);
    Added out{sketch::joined(was, copy.sketch), {}};
    for (const auto &[rule, formula] : feature_of(model, from)->formulas)
        if (const auto now = out.joined.rules.find(rule); now != out.joined.rules.end() && !copy.resized.contains(rule))
            out.formulas.emplace(now->second, formula);
    return out;
}

Outcome add_from_sketch(const Model &before, const json::Value &args) {
    sketch_commands::Kept kept;
    return sketch_commands::with_sketch(before, args, [&](const sketch::Sketch &was) -> Changed {
        auto made = add(before, text(args, "feature"), was, text(args, "from"));
        if (auto *refused = std::get_if<Refusal>(&made))
            return std::move(*refused);
        kept = std::move(std::get<Added>(made).formulas);
        return std::move(std::get<Added>(made).joined.sketch);
    }, &kept);
}

/** A sketch with another one shown in it, as the last of its overlays. */
Changed show(const Model &model, const std::string &open, const sketch::Sketch &was, const std::string &from) {
    const auto read = dropped(model, open, from);
    if (const auto *refused = std::get_if<Refusal>(&read))
        return *refused;
    const auto &name = feature_of(model, from)->name;
    if (depends_on(model, from, open))
        return Refusal{name + " is built from this sketch"};
    if (std::any_of(was.overlays.begin(), was.overlays.end(), [&](const sketch::Overlay &one) {
            return one.sketch == from && !one.hidden && one.turns == 0 && !one.mirrored && one.shift == std::array<double, 2>{0, 0} && one.taken.empty();
        }))
        return Refusal{name + " is shown here already"};
    auto made = was;
    sketch::Overlay overlay;
    overlay.id = "overlay-" + std::to_string(++made.last_overlay);
    overlay.sketch = from;
    overlay.name = name;
    made.overlays.push_back(overlay);
    sketch::put(made, overlay.id, sketch::shown(std::get<sketch::Sketch>(read), seen_from(model, from, open), overlay), &follow);
    return made;
}

Outcome show_overlay(const Model &before, const json::Value &args) {
    return sketch_commands::with_sketch(before, args, [&](const sketch::Sketch &was) { return show(before, text(args, "feature"), was, text(args, "sketch")); });
}

/** Changes the sketch that `args.feature` names when it has the overlay that `args.overlay` names. */
template <typename Change> Outcome with_overlay(const Model &before, const json::Value &args, Change change) {
    return sketch_commands::with_sketch(before, args, [&](const sketch::Sketch &was) -> Changed {
        const auto &id = text(args, "overlay");
        if (!sketch::overlay_of(was, id))
            return Refusal{"There is no such reference in this sketch: " + id};
        auto made = was;
        auto &overlay = *std::find_if(made.overlays.begin(), made.overlays.end(), [&](const sketch::Overlay &one) { return one.id == id; });
        return change(made, overlay);
    });
}

/** Moves, turns and mirrors an overlay; what is left out stays as it is (R-SKT-041 C6). */
Outcome place_overlay(const Model &before, const json::Value &args) {
    return with_overlay(before, args, [&](sketch::Sketch &made, sketch::Overlay &overlay) -> Changed {
        if (overlay.lost)
            return Refusal{"The sketch that this reference shows is gone. Copy its lines into the sketch, or remove it"};
        const auto was = overlay;
        if (const auto *shift = args.member("shift")) {
            const auto to = point_of(*shift);
            overlay.shift = {to->x, to->y};
        }
        if (const auto *turns = args.member("rotation"))
            overlay.turns = static_cast<int>(*turns->as<double>());
        if (const auto *mirrored = args.member("mirrored"))
            overlay.mirrored = *mirrored->as<bool>();
        sketch::Shown now;
        if (overlay.part) {
            now = sketch::placed_again(made, was, overlay);
        } else {
            const auto read = sketch_commands::read(before, overlay.sketch);
            if (const auto *refused = std::get_if<Refusal>(&read))
                return *refused;
            now = sketch::shown(std::get<sketch::Sketch>(read), seen_from(before, overlay.sketch, text(args, "feature")), overlay);
        }
        if (sketch::put(made, overlay.id, now, &follow) == sketch::Put::apart)
            return Refusal{"The rules and sizes on this reference cannot hold there"};
        return std::move(made);
    });
}

Outcome hide_overlay(const Model &before, const json::Value &args) {
    return with_overlay(before, args, [&](sketch::Sketch &made, sketch::Overlay &overlay) -> Changed {
        overlay.hidden = *args.member("hidden")->as<bool>();
        return std::move(made);
    });
}

Outcome remove_overlay(const Model &before, const json::Value &args) {
    return with_overlay(before, args, [](sketch::Sketch &made, const sketch::Overlay &overlay) -> Changed {
        sketch::take_out(made, std::string(overlay.id));
        return std::move(made);
    });
}

Outcome copy_overlay(const Model &before, const json::Value &args) {
    return with_overlay(before, args, [&](const sketch::Sketch &was, const sketch::Overlay &overlay) -> Changed {
        auto made = sketch::copy_in(was, overlay.id, args.member("entities") ? names_in(args, "entities") : std::vector<std::string>{});
        if (auto *why = std::get_if<std::string>(&made))
            return Refusal{std::move(*why)};
        return std::move(std::get<sketch::Sketch>(made));
    });
}

} // namespace

std::vector<Command> overlay_commands() {
    return {{"add_from_sketch", &add_from_sketch, &always_needs_bodies},
            {"copy_overlay", &copy_overlay},
            {"hide_overlay", &hide_overlay},
            {"place_overlay", &place_overlay, &always_needs_bodies},
            {"remove_overlay", &remove_overlay},
            {"show_overlay", &show_overlay, &always_needs_bodies}};
}

json::Value read_overlay(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &open = text(args, "feature"), &from = text(args, "sketch");
    const auto read = sketch_commands::read(*model, open);
    if (const auto *refused = std::get_if<Refusal>(&read))
        return problem(refused->reason);
    const auto &was = std::get<sketch::Sketch>(read);
    const auto added = add(*model, open, was, from);
    if (const auto *refused = std::get_if<Refusal>(&added))
        return problem(refused->reason);
    const auto &joined = std::get<Added>(added).joined;
    json::Object out{{"name", {feature_of(*model, from)->name}}, {"add", sketch_views::drawn(joined.sketch, &joined.added)}};
    const auto shown = show(*model, open, was, from);
    if (const auto *refused = std::get_if<Refusal>(&shown)) {
        out.emplace("refused", refused->reason);
    } else {
        const auto &sketch = std::get<sketch::Sketch>(shown);
        std::vector<std::string> lines;
        for (const auto &entity : sketch.entities)
            if (entity.overlay && entity.overlay->overlay == sketch.overlays.back().id)
                lines.push_back(entity.id);
        out.emplace("reference", sketch_views::drawn(sketch, &lines));
    }
    return {std::move(out)};
}

} // namespace core::attach
