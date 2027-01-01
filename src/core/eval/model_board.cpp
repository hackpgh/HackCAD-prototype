#include "core/eval/model_board.h"

#include "core/electronics/board_form.h"
#include "core/electronics/jumper.h"
#include "core/electronics/jumper_body.h"
#include "core/electronics/linked.h"
#include "core/electronics/mounting_plate.h"
#include "core/electronics/netlist.h"
#include "core/electronics/placed.h"
#include "core/electronics/typed_board.h"
#include "core/eval/key.h"
#include "core/eval/model_library.h"
#include "core/eval/model_steps.h"
#include "core/json.h"
#include "core/kernel/motion.h"
#include "core/kernel/step.h"
#include "core/library/build.h"
#include "core/library/view.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace eval::model_board {
namespace {

using kernel::Error;
using kernel::Failure;
using model_steps::reference;
using model_steps::value;

/** A kernel::Motion from the frame of a part on a board to its place there. */
kernel::Motion place_of(const Step &step) {
    // One on the bottom hangs below the board: half a turn about y mirrors its footprint as the bottom side shows it.
    const kernel::Axis upright{{0, 0, 0}, {0, 0, 1}}, across{{0, 0, 0}, {0, 1, 0}};
    auto at = kernel::turned(upright, value(step, "rotation"));
    if (reference(step, "side") == "bottom")
        at = kernel::then(kernel::turned(across, 180), at);
    at.shift = {value(step, "x"), value(step, "y"), value(step, "z")};
    return at;
}

/** A part of a board from KiCad: its 3D model, or a block when none was found (R-ELEC-020 C3). */
void read_linked(Step &step, const core::electronics::Linked &link, const std::string &id, const core::Model &model) {
    const auto part = std::ranges::find(link.parts, id, &core::electronics::LinkedPart::id);
    if (part == link.parts.end())
        return model_steps::refuse(step, Error::lost_reference, "The part is not on the board from KiCad any longer.");
    step.values["x"] = part->at.x;
    step.values["y"] = part->at.y;
    step.values["z"] = part->top ? link.thickness : 0;
    step.values["rotation"] = part->rotation;
    step.references["side"] = part->top ? "top" : "bottom";
    if (part->shape.empty()) {
        step.values["height"] = part->height;
        step.references["outline"] = json::write(core::electronics::points_json(part->outline));
        return;
    }
    step.references["shape"] = part->shape;
    if (const auto kept = model.geometry.find(part->shape); kept != model.geometry.end())
        step.data = kept->second;
}

/** The body of a part of a board from KiCad in its own frame. */
kernel::Result<kernel::Shape> linked_body(const Step &step) {
    if (const auto hash = reference(step, "shape"); !hash.empty()) {
        if (!step.data || text_of(sha256(*step.data)) != hash)
            return Failure{Error::bad_input, "Its 3D model is missing or damaged in the project file. Open the board in KiCad, save it, and it is read again."};
        auto kept = kernel::kept_shape(*step.data);
        if (!kept)
            return kept.failure();
        return std::move(kept->shape);
    }
    const auto outline = json::parse(reference(step, "outline"));
    auto block = core::electronics::block_of(core::electronics::points_of(outline ? &*outline : nullptr), value(step, "height"), step.id);
    if (!block)
        return block.failure();
    return std::move(block->shape);
}

/** Where a part of a board stands. */
void take_spot(Step &step, const core::electronics::Spot &spot, double rotation, double thickness) {
    step.values["x"] = spot.at.x;
    step.values["y"] = spot.at.y;
    step.values["z"] = spot.top ? thickness : 0;
    step.values["rotation"] = rotation;
    step.references["side"] = spot.top ? "top" : "bottom";
}

/** The wire or the 0 ohm resistor of a jumper (R-ELEC-018 C11). */
void read_jumper(Step &step, const core::electronics::Layout &layout, const core::electronics::Jumper &jumper) {
    const auto form = core::electronics::form_of(layout, jumper);
    take_spot(step, form.at, form.rotation, form.thickness);
    step.values["length"] = form.length;
    step.values["thickness"] = form.thickness;
    step.references["jumper"] = form.resistor ? "resistor" : "wire";
}

/** The body of a part that comes from no file of the library: one of a board from KiCad, or a jumper. */
std::optional<kernel::Result<kernel::Shape>> own_shape(const Step &step) {
    if (step.references.contains("shape") || step.references.contains("outline"))
        return linked_body(step);
    if (const auto kind = reference(step, "jumper"); !kind.empty())
        return core::electronics::body_of({.length = value(step, "length"), .thickness = value(step, "thickness"), .resistor = kind == "resistor", .at = {}}, step.id);
    return std::nullopt;
}

/** The layout that the feature names; null, and a problem, when it is not there. */
const core::electronics::Layout *layout_of(Step &step, const core::Feature &feature, const core::Model &model) {
    const auto *id = model_steps::text_of(feature.params, "layout");
    const auto found = std::find_if(model.layouts.begin(), model.layouts.end(), [&](const auto &one) { return id && one->id == *id; });
    if (found != model.layouts.end())
        return found->get();
    model_steps::refuse(step, Error::lost_reference, "The drawing of its board is not in the project any longer.");
    return nullptr;
}

/** Where a board of its own lies, in the parameter `at`. */
void take_place(Step &step, const core::Feature &feature) {
    const auto at = feature.params.find("at");
    const auto numbers = model_steps::numbers_of(at == feature.params.end() ? nullptr : &at->second, 12);
    for (std::size_t i = 0; i < numbers.size(); ++i)
        step.values["at" + std::to_string(i)] = numbers[i];
}

} // namespace

void read_board(Step &step, const core::Feature &feature, const core::Model &model, const Plan & /*plan*/, std::string_view /*part*/) {
    const auto *layout = layout_of(step, feature, model);
    if (layout && layout->board.link)
        step.references["bought"] = "yes"; // it is made from the files of KiCad, not here
    else
        step.references["process"] = "cnc"; // R-ELEC-008 C9; R-FAB-001 asks the first step of a body
    if (!layout)
        return;
    const auto form = core::electronics::form_of(model, *layout);
    if (const auto *refused = std::get_if<core::Refusal>(&form))
        return model_steps::refuse(step, Error::bad_input, refused->reason.substr(refused->reason.find(": ") + 2));
    step.references["form"] = core::electronics::solid_text(std::get<core::electronics::BoardForm>(form));
}

kernel::Result<Solid> board(const Inputs &inputs) {
    const auto form = core::electronics::form_from(reference(inputs.step, "form"));
    if (!form)
        return Failure{Error::bad_input, "The outline of the board cannot be read."};
    const auto made = core::electronics::solid_of(*form, inputs.step.id);
    if (!made)
        return made.failure();
    return Solid{made->shape, made->faces};
}

void read_component(Step &step, const core::Feature &feature, const core::Model &model, const Plan & /*plan*/, std::string_view /*part*/) {
    step.references["bought"] = "yes";
    const auto *layout = layout_of(step, feature, model);
    if (!layout)
        return;
    const auto *part = model_steps::text_of(feature.params, "part");
    if (layout->board.link)
        return read_linked(step, *layout->board.link, part ? *part : std::string(), model);
    if (const auto *jumper = part ? core::electronics::jumper_named(layout->board, *part) : nullptr)
        return read_jumper(step, *layout, *jumper);
    const auto placement = std::find_if(layout->placements.begin(), layout->placements.end(), [&](const auto &one) { return part && one.part == *part; });
    const auto *listed = part && model.netlist ? core::electronics::part_named(*model.netlist, *part) : nullptr;
    if (placement == layout->placements.end() || !placement->spot || !listed)
        return model_steps::refuse(step, Error::lost_reference, "The part is not on its board any longer.");
    const auto kept = model.library.find(listed->library);
    const auto library = core::electronics::electronic_part(model, listed->library);
    if (kept == model.library.end() || !kept->second || !library)
        return model_steps::refuse(step, Error::bad_input, "The project does not keep the file of " + listed->library + ".");
    step.data = kept->second;
    step.references["part"] = listed->library;
    step.references["data"] = text_of(sha256(*kept->second));
    const auto &spot = *placement->spot;
    take_spot(step, spot, placement->rotation, layout->board.thickness);
    if (spot.height || !library->electronic->height)
        step.values["height"] = spot.height.value_or(core::electronics::UNKNOWN_HEIGHT);
}

kernel::Result<Solid> component(const Inputs &inputs) {
    const auto &step = inputs.step;
    std::optional<kernel::Shape> shape;
    auto own = own_shape(step);
    if (own) {
        if (!*own)
            return own->failure();
        shape = std::move(**own);
    }
    const auto part = own ? kernel::Result<library::Part>(library::Part{}) : model_library::part_of(step);
    if (!part)
        return part.failure();
    if (own) {
    } else if (const double height = value(step, "height"); height > 0) {
        const auto block = core::electronics::block_of(part->electronic->outline, height, step.id);
        if (!block)
            return block.failure();
        shape = block->shape;
    } else {
        auto built = library::build(*part, library::shown_size(*part));
        if (const auto *refused = std::get_if<core::Refusal>(&built))
            return Failure{Error::bad_input, refused->reason};
        shape = std::get<kernel::Shape>(std::move(built));
    }
    auto made = kernel::placed(*shape, place_of(step));
    if (!made)
        return made.failure();
    Solid solid{made->shape, {}};
    // By the numbers of the faces of the part as it is built, which are the same each time it is.
    for (const auto &from : made->faces)
        solid.faces.push_back(from.empty() ? std::vector<std::string>{} : std::vector{step.id + "/face-" + std::to_string(from.front().number)});
    return solid;
}

void place_component(Plan &plan, Step step, std::string_view part) {
    auto name = step.name;
    own_body(plan, std::move(step), part);
    plan.bodies.back().name = std::move(name);
}

void read_reference_board(Step &step, const core::Feature &feature, const core::Model &model, const Plan & /*plan*/, std::string_view /*part*/) {
    step.references["as"] = "reference";
    const auto board = core::electronics::typed_board(feature.params, model.units);
    if (const auto *refused = std::get_if<core::Refusal>(&board))
        return model_steps::refuse(step, Error::bad_input, refused->reason);
    const auto form = core::electronics::form_of(std::get<core::electronics::TypedBoard>(board), feature.name);
    if (const auto *refused = std::get_if<core::Refusal>(&form))
        return model_steps::refuse(step, Error::bad_input, refused->reason);
    step.references["form"] = core::electronics::solid_text(std::get<core::electronics::BoardForm>(form));
    take_place(step, feature);
}

void read_milled_board(Step &step, const core::Feature &feature, const core::Model &model, const Plan & /*plan*/, std::string_view /*part*/) {
    step.references["process"] = "cnc";
    const auto *hash = model_steps::text_of(feature.params, "data");
    const auto kept = hash ? model.geometry.find(*hash) : model.geometry.end();
    const auto read = kept == model.geometry.end() || !kept->second ? std::nullopt : ::json::parse(*kept->second);
    const auto *form = read ? read->member("form") : nullptr;
    const auto *text = form ? form->as<std::string>() : nullptr;
    if (!text)
        return model_steps::refuse(step, Error::bad_input, "The project does not keep the layers of this board. Import them again.");
    step.references["form"] = *text;
    take_place(step, feature);
}

kernel::Result<Solid> reference_board(const Inputs &inputs) {
    const auto lying = board(inputs);
    if (!lying)
        return lying;
    const auto made = kernel::placed(lying->shape, model_library::motion_of(inputs.step));
    if (!made)
        return made.failure();
    return Solid{made->shape, naming::follow(made->faces, {&lying->faces})};
}

void read_mounting_plate(Step &step, const core::Feature &feature, const core::Model &model, const Plan & /*plan*/, std::string_view /*part*/) {
    step.references["process"] = "print";
    const auto read = core::electronics::read_plate(model, feature);
    if (const auto *refused = std::get_if<core::Refusal>(&read))
        return model_steps::refuse(step, Error::lost_reference, refused->reason);
    const auto &plate = std::get<core::electronics::MountingPlate>(read);
    if (auto refused = core::electronics::refused(plate, model.units))
        return model_steps::refuse(step, Error::bad_input, std::move(refused->reason));
    const auto box = plate.box();
    step.values["x"] = (box.low.x + box.high.x) / 2;
    step.values["y"] = (box.low.y + box.high.y) / 2;
    step.values["z"] = plate.z;
    step.values["length"] = box.length();
    step.values["width"] = box.width();
    step.values["thickness"] = plate.thickness;
    const auto pieces = core::electronics::pieces_of(plate);
    step.references["add"] = core::electronics::pieces_text(pieces.add);
    step.references["cut"] = core::electronics::pieces_text(pieces.cut);
}

kernel::Result<Solid> mounting_plate(const Inputs &inputs) {
    const auto &step = inputs.step;
    const kernel::Vec3 from{value(step, "x"), value(step, "y"), value(step, "z")};
    const features::joint::Piece flat{.part = "plate", .from = from, .to = {from.x, from.y, from.z + value(step, "thickness")}, .u = {1, 0, 0}, .v = {0, 1, 0},
                                      .wide = value(step, "length"), .high = value(step, "width")};
    std::optional<features::Named> all;
    auto pieces = core::electronics::pieces_from(reference(step, "add"));
    pieces.insert(pieces.begin(), flat);
    if (auto failed = model_steps::join_pieces(all, pieces, step.id))
        return *failed;
    Solid solid{all->shape, all->faces};
    for (const auto &piece : core::electronics::pieces_from(reference(step, "cut"))) {
        const auto tool = features::joint::solid_of(piece, step.id);
        if (!tool)
            return tool.failure();
        auto cut = model_steps::cut_by(solid, *tool);
        if (!cut) { // the room around a board with holes may have nothing to cut
            if (piece.round)
                return cut.failure();
            continue;
        }
        solid = std::move(*cut);
    }
    return solid;
}

} // namespace eval::model_board
