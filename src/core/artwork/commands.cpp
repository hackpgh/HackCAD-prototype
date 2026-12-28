/**
 * @file
 * The commands `add_artwork` and `edit_artwork` (R-FEAT-027 to R-FEAT-029).
 */
#include "core/artwork/artwork.h"
#include "core/artwork/scale.h"
#include "core/artwork/words.h"
#include "core/attach/attachment.h"
#include "core/command_support.h"
#include "core/eval/key.h"
#include "core/eval/model_artwork.h"
#include "core/features/command_params.h"
#include "core/features/shape_commands.h"

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::artwork {
namespace {

using namespace command_support;
using ::features::param;
using ::features::text_of;

const std::string TYPE{eval::model_artwork::TYPE};

bool is_on(const json::Object &params, const char *name) {
    const auto *value = param(params, name);
    const auto *on = value ? value->as<bool>() : nullptr;
    return on && *on;
}

/** Keeps outlines with the project and gives the name they are found by (R-FEAT-027 C6, R-FEAT-028 C4). */
json::Value kept(Model &model, std::string outlines) {
    auto hash = eval::text_of(eval::sha256(outlines));
    model.geometry.insert_or_assign(hash, std::make_shared<const std::string>(std::move(outlines)));
    return {std::move(hash)};
}

/** What the timeline calls the step (SCR-MODEL-14 A1), after its ID. */
std::string title(const json::Object &params, const std::string &id) {
    const auto source = text_of(params, "source"), number = id.substr(id.rfind('-') + 1);
    if (source == "text")
        return "Text · " + text_of(params, "words");
    if (source == "drawing") {
        const auto file = text_of(params, "file");
        return "Drawing · " + file.substr(0, file.rfind('.'));
    }
    if (source == "scale")
        return (text_of(params, "preset") == "fence" ? "Fence scale " : "Scale ") + number;
    return (is_on(params, "raise") ? "Emboss " : "Engrave ") + number;
}

/** Why the settings do not go together; nothing when they do. */
std::optional<Refusal> refused(const Model &model, const std::string & /*type*/, const json::Object &params) {
    const auto source = text_of(params, "source");
    const auto lacks = [&](const char *name) { return !param(params, name); };
    if (!is_on(params, "through") && lacks("depth"))
        return Refusal{"Artwork takes `depth`, or `through`."};
    if (is_on(params, "through") && is_on(params, "raise"))
        return Refusal{"Only what is engraved goes `through`."};
    if (source == "text" && lacks("height"))
        return Refusal{"A text takes `height`."};
    if (source == "sketch" && (!is_sketch(model, param(params, "sketch")) || lacks("regions")))
        return Refusal{"Artwork from a sketch takes a sketch and `regions`."};
    if (source == "scale") {
        for (const char *name : {"length", "tick", "numberEvery"})
            if (lacks(name))
                return Refusal{"A scale takes `length`, `tick` and `numberEvery`."};
        if (text_of(params, "preset") == "fence" && lacks("opening"))
            return Refusal{"Pick the round opening of the bit to set zero."};
        const auto number = [&](const char *name) { return *param(params, name)->as<double>(); };
        if (const auto why = problem_of({number("length"), number("tick"), number("numberEvery"), text_of(params, "unit") == "in" ? 25.4 : 1}); !why.empty())
            return Refusal{why};
    }
    return std::nullopt;
}

/** Whether the step has another source, words or font than before; its kept outlines are not used then. */
bool is_other(const json::Object &all, const json::Object &before, std::initializer_list<const char *> names) {
    return std::ranges::any_of(names, [&](const char *name) { return text_of(all, name) != text_of(before, name); });
}

/** The arguments with the outlines kept in the model in place of letters and drawings. */
std::variant<json::Object, Refusal> settled(Model &model, const json::Value &args, const json::Object &before) {
    auto ready = *args.as<json::Object>();
    ready.erase("letters");
    ready.erase("drawing");
    auto all = before;
    for (const auto &[name, value] : ready)
        all[name] = value;
    const auto source = text_of(all, "source");
    if (source == "text" && (text_of(before, "font").empty() || is_other(all, before, {"source", "words", "font"}))) {
        const auto font = text_of(all, "font").empty() ? std::string(BUILT_IN_FONT) : text_of(all, "font");
        json::Object wanted{{"words", {text_of(all, "words")}}};
        if (const auto *letters = args.member("letters"))
            wanted.emplace("letters", *letters);
        auto made = worded(json::Value{std::move(wanted)}, font, Align::centre);
        if (const auto *why = std::get_if<Refusal>(&made))
            return *why;
        const auto &text = std::get<Worded>(made);
        ready.insert_or_assign("words", json::Value{text.words});
        ready.insert_or_assign("font", json::Value{text.font});
        ready.insert_or_assign("missing", texts_json(text.missing));
        ready.insert_or_assign("data", kept(model, json::write(shapes_json(text.shapes))));
    }
    if (source == "drawing") {
        if (auto why = keep_drawing(model, args, ready))
            return *why;
        if (is_other(all, before, {"source"}) && !ready.contains("data"))
            return Refusal{"Artwork from a file takes `drawing`."};
    }
    if (source == "scale" && is_other(all, before, {"source", "preset"})) {
        const bool fence = text_of(all, "preset") == "fence", inches = fence || model.units != Units::mm;
        ready.emplace("unit", json::Value{std::string(inches ? "in" : "mm")});
        if (fence) // R-FEAT-029 C4
            for (const auto &[name, size] : {std::pair{"length", FENCE_LENGTH}, {"tick", FENCE_TICK}, {"numberEvery", FENCE_NUMBER}, {"depth", FENCE_DEPTH}})
                ready.emplace(name, json::Value{size});
    }
    return ready;
}

/** Gives the step the name that its settings make, unless a member gave it another one. */
Outcome named(Outcome outcome, const std::string &id, const std::string &was) {
    if (!std::holds_alternative<Applied>(outcome))
        return outcome;
    const auto model = std::get<Applied>(std::move(outcome)).model;
    return with_feature(model, id, [&](Applied &result, auto &features, std::size_t i) {
        Feature feature = *features[i];
        if (feature.name == was)
            feature.name = title(feature.params, id);
        result.name = feature.name;
        features[i] = std::make_shared<const Feature>(std::move(feature));
    });
}

// trace: R-FEAT-027.C3, C6, R-FEAT-028.C1, C4, R-FEAT-029.C1, C4
Outcome add_artwork(const Model &before, const json::Value &args) {
    auto model = before;
    auto ready = settled(model, args, {});
    if (const auto *why = std::get_if<Refusal>(&ready))
        return *why;
    auto &all = std::get<json::Object>(ready);
    if (auto why = keep_part(before, args, all))
        return *why;
    auto numbered = model;
    const auto number = next_number(numbered, TYPE);
    return named(shape_commands::add_step(model, json::Value{std::move(all)}, TYPE, "Artwork", &refused), TYPE + "-" + number, "Artwork " + number);
}

// trace: R-FEAT-027.C3, C5, R-FEAT-028.C4
Outcome edit_artwork(const Model &before, const json::Value &args) {
    const auto &id = text(args, "feature");
    if (auto wrong = not_of_type(before, id, TYPE, "text, a drawing or a scale"))
        return *wrong;
    const auto feature = attach::feature_of(before, id);
    auto model = before;
    if (const auto *clear = args.member("clear")) {
        std::vector<std::string> names;
        for (const auto &name : *clear->as<json::Array>())
            names.push_back(*name.as<std::string>());
        auto cleared = without(before, id, names);
        if (const auto *why = std::get_if<Refusal>(&cleared))
            return *why;
        model = std::get<Applied>(std::move(cleared)).model;
    }
    auto ready = settled(model, args, feature->params);
    if (const auto *why = std::get_if<Refusal>(&ready))
        return *why;
    auto &all = std::get<json::Object>(ready);
    all.erase("clear");
    return named(shape_commands::edit_step(model, json::Value{std::move(all)}, TYPE, &refused), id, title(feature->params, id));
}

} // namespace

std::variant<Applied, Refusal> without(const Model &before, const std::string &feature, const std::vector<std::string> &settings) {
    return with_feature(before, feature, [&](Applied &, auto &features, std::size_t i) {
        Feature less = *features[i];
        for (const auto &name : settings) {
            less.params.erase(name);
            less.formulas.erase(name);
            less.tolerances.erase(name);
        }
        features[i] = std::make_shared<const Feature>(std::move(less));
    });
}

std::optional<Refusal> keep_part(const Model &model, const json::Value &args, json::Object &ready) {
    const auto part = part_id_of(model, text(*args.member("face"), "feature"));
    if (part.empty())
        return Refusal{"`args.face` is of no part."};
    ready.insert_or_assign("part", json::Value{part});
    return std::nullopt;
}

std::optional<Refusal> keep_drawing(Model &model, const json::Value &args, json::Object &ready) {
    const auto *given = args.member("drawing");
    if (!given)
        return std::nullopt;
    const auto drawing = drawing_from(*given->as<std::string>());
    if (!drawing)
        return Refusal{"`drawing` is not a drawing that hc_get_drawing() gave."};
    ready.insert_or_assign("data", kept(model, kept_text(*drawing)));
    return std::nullopt;
}

std::vector<Command> commands() {
    return {{"add_artwork", &add_artwork, &always_needs_bodies}, {"edit_artwork", &edit_artwork, &always_needs_bodies}};
}

} // namespace core::artwork
