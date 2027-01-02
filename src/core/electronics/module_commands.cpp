// The commands that put finished boards into a project beyond those of the library: a board typed from measurements (R-ELEC-025)
// and a plate that carries several (R-ELEC-024), each with the view that works it out before it is made.
#include "core/electronics/module_commands.h"

#include "core/command_support.h"
#include "core/electronics/battery_check.h"
#include "core/electronics/design_check.h"
#include "core/electronics/mounting_plate.h"
#include "core/electronics/previews.h"
#include "core/electronics/standoffs.h"
#include "core/electronics/typed_board.h"
#include "core/eval/key.h"
#include "core/eval/model_steps.h"
#include "core/eval/plan.h"
#include "core/features/shape_commands.h"
#include "core/params/names.h"
#include "core/params/sizes.h"
#include "core/stock/cut.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using command_support::Outcome;
using command_support::text;
using eval::model_steps::numbers;
using eval::model_steps::numbers_of;

constexpr std::size_t LARGEST_PHOTO = 24'000'000; ///< Characters of Base64: 18 MB, as much as a PNG of 2400 × 2400 pixels can need; a JPEG has about 1.

/** Changes a step that the model has. */
void change_step(Model &model, const std::string &id, const std::function<void(Feature &)> &change) {
    auto changed = command_support::with_feature(model, id, [&](Applied &, auto &features, std::size_t i) { project_commands::replace(features[i], change); });
    if (auto *done = std::get_if<Applied>(&changed))
        model = std::move(done->model);
}

/** Puts a step elsewhere: its place moves by a way. */
void move_step(Model &model, const std::string &id, const kernel::Vec3 &by) {
    change_step(model, id, [&by](Feature &feature) {
        const auto found = feature.params.find("at");
        auto at = numbers_of(found == feature.params.end() ? nullptr : &found->second, 12);
        if (at.size() != 12)
            at = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};
        const std::array<double, 3> way{by.x, by.y, by.z};
        json::Array moved;
        for (std::size_t k = 0; k < at.size(); ++k)
            moved.push_back({k < 9 ? at[k] : at[k] + way[k - 9]});
        feature.params.insert_or_assign("at", json::Value{std::move(moved)});
    });
}

/** Moves the modules of a plate apart and onto their standoffs (R-ELEC-024 C2); `nudges` has moves by hand, by the step of the module. */
std::optional<Refusal> arrange(Model &model, const Feature &feature, const json::Value *nudges) {
    if (nudges)
        if (const auto *all = nudges->as<json::Object>())
            for (const auto &[id, way] : *all)
                if (const auto by = numbers_of(&way, 2); by.size() == 2)
                    move_step(model, id, {by[0], by[1], 0});
    const auto read = read_plate(model, feature);
    if (const auto *refusal = std::get_if<Refusal>(&read))
        return *refusal;
    const auto &plate = std::get<MountingPlate>(read);
    std::vector<Box> boxes;
    for (const auto &module : plate.modules)
        boxes.push_back(covered(module));
    const auto moves = spread(boxes, plate.spacing);
    for (std::size_t i = 0; i < plate.modules.size(); ++i)
        move_step(model, plate.modules[i].feature, {moves[i].x, moves[i].y, plate.rise(plate.modules[i])});
    return std::nullopt;
}

/** The arguments without the moves by hand, which are done once and not kept. */
json::Value without_nudges(const json::Value &args) {
    auto kept = *args.as<json::Object>();
    kept.erase("nudges");
    return {std::move(kept)};
}

Outcome add_mounting_plate(const Model &before, const json::Value &args) {
    const auto prepare = [&](Model &model, Feature &feature) -> std::optional<Refusal> {
        const auto read = read_plate(model, feature);
        if (const auto *refusal = std::get_if<Refusal>(&read))
            return *refusal;
        if (!feature.params.contains("z")) { // it lies where its lowest module lay
            const auto &modules = std::get<MountingPlate>(read).modules;
            const auto lowest = std::ranges::min_element(modules, {}, [](const Module &one) { return one.at.shift.z; });
            feature.params.emplace("z", json::Value{lowest->at.shift.z});
        }
        return arrange(model, feature, args.member("nudges"));
    };
    return stock::add_part(before, without_nudges(args), {.type = MOUNTING_PLATE, .step = "Mounting plate", .part = "Mounting plate"}, nullptr, prepare);
}

Outcome edit_mounting_plate(const Model &before, const json::Value &args) {
    auto outcome = shape_commands::edit_step(before, without_nudges(args), MOUNTING_PLATE,
                                             [](const Model &, const std::string &, const json::Object &) -> std::optional<Refusal> { return std::nullopt; });
    auto *done = std::get_if<Applied>(&outcome);
    if (!done)
        return outcome;
    const auto id = text(args, "feature");
    if (const auto *fitted = args.member("fitted"))
        change_step(done->model, id, [&](Feature &feature) {
            feature.params.erase("fitted");
            for (const char *size : {"length", "width"})
                if (*fitted->as<bool>()) { // back to the size that its modules need
                    feature.params.erase(size);
                    feature.formulas.erase(size);
                }
        });
    const auto feature = *step_named(done->model, id);
    if (auto refusal = arrange(done->model, feature, args.member("nudges")))
        return *refusal;
    if (auto refusal = stock::refused(done->model, id))
        return *refusal;
    return outcome;
}

/** What a board from measurements takes as its settings: all but the photo, which is kept beside the steps (R-ELEC-039 C6). */
json::Value board_settings(const Model &before, const json::Value &args) {
    const auto settings = with_zeros(before, args, {"above", "below"});
    auto kept = *settings.as<json::Object>();
    kept.erase("photo");
    kept.erase("withoutPhoto");
    return {std::move(kept)};
}

/** Keeps the photo that the arguments have with the project, and its trace with the step. */
std::optional<Refusal> keep_photo(Model &model, Feature &feature, const json::Value &args) {
    const auto *photo = args.member("photo");
    if (!photo)
        return std::nullopt;
    const auto &image = text(*photo, "image");
    if (!image.starts_with("/9j/") && !image.starts_with("iVBORw0KGgo")) // how each JPEG and each PNG begins in Base64
        return Refusal{"The photo is not a JPEG or PNG picture."};
    if (image.size() > LARGEST_PHOTO)
        return Refusal{"The photo is too large to keep in the project."};
    const auto hash = eval::text_of(eval::sha256(image));
    model.geometry.insert_or_assign(hash, std::make_shared<const std::string>(image));
    feature.params.insert_or_assign("photo", json::Value{json::Object{{"data", {hash}}, {"trace", *photo->member("trace")}}});
    return std::nullopt;
}

Outcome add_reference_board(const Model &before, const json::Value &args) {
    const auto prepare = [&](Model &model, Feature &feature) -> std::optional<Refusal> {
        if (auto refusal = keep_photo(model, feature, args))
            return refusal;
        const auto board = typed_board(feature.params, model.units);
        if (const auto *refusal = std::get_if<Refusal>(&board))
            return *refusal;
        if (!feature.params.contains("at")) {
            const auto free = stock::free_place(before);
            const auto corner = numbers_of(&free, 2);
            feature.params.emplace("at", numbers({1, 0, 0, 0, 1, 0, 0, 0, 1, corner[0] + std::get<TypedBoard>(board).length / 2, corner[1], 0}));
        }
        return std::nullopt;
    };
    return stock::add_part(before, board_settings(before, args), {.type = REFERENCE_BOARD, .step = "Reference board", .part = "Reference board"}, nullptr, prepare);
}

Outcome edit_reference_board(const Model &before, const json::Value &args) {
    auto outcome = stock::edit_cut(before, board_settings(before, args), REFERENCE_BOARD);
    auto *done = std::get_if<Applied>(&outcome);
    if (!done)
        return outcome;
    const bool has_places = args.member("holes"), has_spacing = args.member("across") || args.member("along");
    const auto *drops = args.member("withoutPhoto");
    std::optional<Refusal> refusal;
    change_step(done->model, text(args, "feature"), [&](Feature &feature) {
        if (has_places) // holes are at their own places or in a rectangle, not both
            for (const char *size : {"across", "along"}) {
                feature.params.erase(size);
                feature.formulas.erase(size);
            }
        else if (has_spacing)
            feature.params.erase("holes");
        if (drops && *drops->as<bool>())
            feature.params.erase("photo");
    });
    Model &model = done->model;
    change_step(model, text(args, "feature"), [&](Feature &feature) { refusal = keep_photo(model, feature, args); });
    return refusal ? Outcome{*refusal} : outcome;
}

/** `view:reference_board_photo` in the schema: the photo that a board was traced on, when the project keeps it. */
json::Value board_photo(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto feature = step_named(*model, text(args, "feature"));
    const auto found = feature ? feature->params.find("photo") : json::Object::const_iterator{};
    if (!feature || feature->type != REFERENCE_BOARD || found == feature->params.end())
        return {json::Object{}};
    const auto kept = model->geometry.find(text(found->second, "data"));
    if (kept == model->geometry.end())
        return {json::Object{}};
    return {json::Object{{"image", {*kept->second}}, {"trace", *found->second.member("trace")}}};
}

json::Value corners_json(const Module &module) {
    json::Array corners;
    for (const auto &corner : module.outline) {
        const auto at = kernel::applied(module.at, {corner.x, corner.y, module.underside});
        corners.push_back(numbers({at.x, at.y, at.z}));
    }
    return {std::move(corners)};
}

/** `view:mounting_plate_preview` in the schema. */
json::Value preview_plate(const Model &model, const json::Value &args, const std::function<bool()> & /*stop*/) {
    const auto &settings = *args.member("args");
    auto outcome = settings.member("feature") ? edit_mounting_plate(model, settings) : add_mounting_plate(model, settings);
    if (const auto *refusal = std::get_if<Refusal>(&outcome))
        return problem(refusal->reason);
    const auto &after = std::get<Applied>(outcome).model;
    const auto plate = plate_of(after, made_by(after, settings));
    if (!plate)
        return problem(NO_MODULES);
    json::Array rows, sizes;
    std::size_t stands = 0;
    std::vector<std::string> screws;
    for (const auto &module : plate->modules) {
        const auto from = module_of(model, *step_named(model, module.feature));
        const auto count = stands_of(module);
        stands += count;
        const double way = std::hypot(module.at.shift.x - from->at.shift.x, module.at.shift.y - from->at.shift.y);
        rows.push_back({json::Object{{"feature", json::Value{module.feature}}, {"name", json::Value{module.name}}, {"stands", json::Value{static_cast<double>(count)}},
                                     {"corners", json::Value{module.holes.empty()}}, {"from", corners_json(*from)}, {"to", corners_json(module)}, {"moved", json::Value{way}}}});
        for (const auto &hole : module.holes)
            if (const auto fixing = fixing_for(hole.size); fixing && std::ranges::find(screws, fixing->size) == screws.end())
                screws.push_back(fixing->size);
    }
    for (const auto &size : screws)
        sizes.push_back({size});
    const auto box = plate->box(), least = plate->smallest();
    return {json::Object{{"at", numbers({box.low.x, box.low.y, plate->z})}, {"length", json::Value{box.length()}}, {"width", json::Value{box.width()}},
                         {"thickness", json::Value{plate->thickness}}, {"smallest", numbers({least.length(), least.width()})},
                         {"standoff", json::Value{plate->standoff}}, {"stands", json::Value{static_cast<double>(stands)}},
                         {"screws", json::Value{std::move(sizes)}}, {"modules", json::Value{std::move(rows)}}}};
}

/** `view:reference_board_preview` in the schema: the board where it will stand, or why it cannot. */
json::Value preview_board(const Model &model, const json::Value &args, const std::function<bool()> & /*stop*/) {
    const auto &settings = *args.member("args");
    auto outcome = settings.member("feature") ? edit_reference_board(model, settings) : add_reference_board(model, settings);
    if (const auto *refusal = std::get_if<Refusal>(&outcome))
        return problem(refusal->reason);
    const auto &after = std::get<Applied>(outcome).model;
    const auto &feature = made_by(after, settings);
    const auto module = module_of(after, feature);
    const auto board = typed_board(feature.params, after.units);
    json::Array holes, ports;
    for (const auto &hole : module->holes)
        holes.push_back({json::Object{{"x", json::Value{hole.at.x + std::get<TypedBoard>(board).length / 2}}, {"y", json::Value{hole.at.y + std::get<TypedBoard>(board).width / 2}},
                                      {"diameter", json::Value{hole.size}}}});
    for (const auto &port : module->ports) {
        const auto at = kernel::applied(module->at, {port.at.x, port.at.y, *port.up});
        ports.push_back({json::Object{{"name", json::Value{port.name}}, {"at", numbers({at.x, at.y, at.z})}}});
    }
    const auto &size = std::get<TypedBoard>(board);
    return {json::Object{{"corners", corners_json(*module)}, {"length", json::Value{size.length}}, {"width", json::Value{size.width}},
                         {"thickness", json::Value{size.thickness}}, {"above", json::Value{size.above}}, {"below", json::Value{size.below}},
                         {"holes", json::Value{std::move(holes)}}, {"ports", json::Value{std::move(ports)}}}};
}

json::Value modules(const Session &session, const json::Value & /*args*/) { return read_modules(*session.document().snapshot()); }

} // namespace

const Feature &made_by(const Model &after, const json::Value &settings) {
    return settings.member("feature") ? *step_named(after, text(settings, "feature")) : *after.parts.back()->features.back();
}

json::Value with_zeros(const Model &before, const json::Value &args, std::initializer_list<const char *> lengths) {
    auto settings = *args.as<json::Object>();
    for (const char *name : lengths)
        if (const auto *formula = args.member(name) ? args.member(name)->as<std::string>() : nullptr) {
            Model tried = before;
            const auto taken = params::take_place(tried, params::PROJECT, *formula, params::Kind::length);
            if (const auto *typed = std::get_if<params::Taken>(&taken); typed && typed->value == 0)
                settings.insert_or_assign(name, json::Value{0.0});
        }
    return json::Value{std::move(settings)};
}

std::vector<Command> module_commands() {
    return {{"add_mounting_plate", &add_mounting_plate, &always_needs_bodies},
            {"edit_mounting_plate", &edit_mounting_plate, &always_needs_bodies},
            {"add_reference_board", &add_reference_board, &always_needs_bodies},
            {"edit_reference_board", &edit_reference_board},
            {"confirm_battery", &confirm_battery}};
}

std::vector<NamedView> module_views() {
    return {{"modules", &modules}, {"design_check", &beside<&read_design_check>, true}, {"reference_board_photo", &board_photo}, {"mounting_plate_preview", &beside<&preview_plate>, true}, {"reference_board_preview", &beside<&preview_board>, true}};
}

std::vector<ApartView> module_apart_views() { return {{"design_check", &read_design_check}, {"mounting_plate_preview", &preview_plate}, {"reference_board_preview", &preview_board}}; }

} // namespace core::electronics
