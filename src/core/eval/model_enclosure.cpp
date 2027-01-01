#include "core/eval/model_enclosure.h"

#include "core/electronics/board_form.h"
#include "core/electronics/enclosure.h"
#include "core/electronics/modules.h"
#include "core/electronics/mounting_plate.h"
#include "core/eval/model_library.h"
#include "core/eval/model_steps.h"
#include "core/json.h"
#include "core/kernel/motion.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace eval::model_enclosure {
namespace {

namespace electronics = core::electronics;
using features::Named;
using features::joint::Piece;
using kernel::Error;
using kernel::Failure;
using kernel::Result;
using model_steps::reference;
using model_steps::value;

/** What both halves are made from. */
void take(Step &step, const electronics::Enclosure &all, const electronics::CasePieces &pieces) {
    step.references["outline"] = json::write(electronics::rim_json(all.carrier.shape.outer));
    step.references["add"] = electronics::pieces_text(pieces.add);
    step.references["cut"] = electronics::pieces_text(pieces.cut);
    step.references["notches"] = electronics::pieces_text(pieces.notches);
    step.values["wall"] = all.settings.wall;
    step.values["clearance"] = all.clearance;
    step.values["top"] = all.top();
    model_library::take_motion(step, all.carrier.at);
}

/** Between two outlines around the board, or all within the first, from one height to another. */
Result<Named> ring(const electronics::Rim &board, double outside, std::optional<double> inside, double from, double to, const std::string &name, const std::string &step) {
    const auto outer = electronics::grown_rim(board, outside);
    if (!outer)
        return outer.failure();
    std::vector<electronics::Rim> holes;
    if (inside) {
        auto inner = electronics::grown_rim(board, *inside, "inside-");
        if (!inner)
            return inner.failure();
        holes.push_back(std::move(*inner));
    }
    return features::extrude({electronics::region_of(name, *outer, holes, from)}, {.distance = to - from}, step);
}

std::optional<electronics::Rim> outline_of(const Step &step) {
    const auto read = ::json::parse(reference(step, "outline"));
    return read ? electronics::rim_from(*read) : std::nullopt;
}

/** Adds the pieces, cuts the others and puts it where its board is. */
Result<Solid> finished(const Inputs &inputs, std::optional<Named> all) {
    const auto &step = inputs.step;
    if (auto failed = model_steps::join_pieces(all, electronics::pieces_from(reference(step, "add")), step.id))
        return *failed;
    Solid solid{all->shape, all->faces};
    const auto cut = [&](const Result<Named> &tool) -> std::optional<Failure> {
        if (!tool)
            return tool.failure();
        auto left = model_steps::cut_by(solid, *tool);
        if (!left)
            return left.failure();
        solid = std::move(*left);
        return std::nullopt;
    };
    for (const auto &piece : electronics::pieces_from(reference(step, "cut")))
        if (auto failed = cut(features::joint::solid_of(piece, step.id)))
            return *failed;
    for (const auto &piece : electronics::pieces_from(reference(step, "notches")))
        if (auto failed = cut(electronics::notch_of(piece, step.id)))
            return *failed;
    auto made = kernel::placed(solid.shape, model_library::motion_of(step));
    if (!made)
        return made.failure();
    return Solid{made->shape, naming::follow(made->faces, {&solid.faces})};
}

} // namespace

void read_base(Step &step, const core::Feature &feature, const core::Model &model, const Plan & /*plan*/, std::string_view /*part*/) {
    step.references["process"] = "print";
    const auto read = electronics::enclosure_of(model, feature);
    if (const auto *refused = std::get_if<core::Refusal>(&read))
        return model_steps::refuse(step, electronics::step_named(model, electronics::case_settings(feature.params).board) ? Error::bad_input : Error::lost_reference, refused->reason);
    const auto &all = std::get<electronics::Enclosure>(read);
    take(step, all, all.base);
    step.values["floor"] = all.floor();
}

Result<Solid> base(const Inputs &inputs) {
    const auto &step = inputs.step;
    const auto board = outline_of(step);
    if (!board)
        return Failure{Error::bad_input, "The outline of the board cannot be read."};
    const double wall = value(step, "wall"), clearance = value(step, "clearance"), floor = value(step, "floor"), top = value(step, "top");
    std::optional<Named> all;
    auto walls = ring(*board, clearance + wall, clearance, floor, top, "walls", step.id);
    if (!walls)
        return walls.failure();
    auto bottom = ring(*board, clearance + wall, std::nullopt, floor - wall, floor, "floor", step.id);
    if (!bottom)
        return bottom.failure();
    for (auto *one : {&*walls, &*bottom})
        if (auto failed = model_steps::join_into(all, std::move(*one)))
            return *failed;
    return finished(inputs, std::move(all));
}

void read_lid(Step &step, const core::Feature &feature, const core::Model &model, const Plan & /*plan*/, std::string_view /*part*/) {
    step.references["process"] = "print";
    const auto *of = model_steps::text_of(feature.params, "of");
    const auto *main = of ? electronics::step_named(model, *of) : nullptr;
    if (!main || main->type != electronics::BOARD_ENCLOSURE)
        return model_steps::refuse(step, Error::lost_reference, "The enclosure that this lid belongs to is not in the project any longer.");
    const auto read = main->suppressed ? std::variant<electronics::Enclosure, core::Refusal>{core::Refusal{}} : electronics::enclosure_of(model, *main);
    const auto *all = std::get_if<electronics::Enclosure>(&read);
    if (!all) { // said once, on the step with the settings
        step.because = main->name;
        return;
    }
    take(step, *all, all->lid);
    step.values["slip"] = all->slip;
    step.values["lip"] = all->settings.snap ? electronics::LIP_DEEP : 0;
}

Result<Solid> lid(const Inputs &inputs) {
    const auto &step = inputs.step;
    const auto board = outline_of(step);
    if (!board)
        return Failure{Error::bad_input, "The outline of the board cannot be read."};
    const double wall = value(step, "wall"), clearance = value(step, "clearance"), top = value(step, "top"), lip = value(step, "lip");
    std::optional<Named> all;
    auto flat = ring(*board, clearance + wall, std::nullopt, top, top + wall, "lid", step.id);
    if (!flat)
        return flat.failure();
    if (auto failed = model_steps::join_into(all, std::move(*flat)))
        return *failed;
    if (lip > 0) {
        const double outside = clearance - value(step, "slip");
        auto one = ring(*board, outside, outside - electronics::LIP_THICK, top - lip, top, "lip", step.id);
        if (!one)
            return one.failure();
        if (auto failed = model_steps::join_into(all, std::move(*one)))
            return *failed;
    }
    return finished(inputs, std::move(all));
}

} // namespace eval::model_enclosure
