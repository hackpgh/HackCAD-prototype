#include "core/eval/model_board.h"

#include "core/electronics/board_form.h"
#include "core/electronics/netlist.h"
#include "core/electronics/placed.h"
#include "core/eval/key.h"
#include "core/eval/model_library.h"
#include "core/eval/model_steps.h"
#include "core/kernel/motion.h"
#include "core/library/build.h"
#include "core/library/view.h"

#include <algorithm>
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

/** The layout that the feature names; null, and a problem, when it is not there. */
const core::electronics::Layout *layout_of(Step &step, const core::Feature &feature, const core::Model &model) {
    const auto *id = model_steps::text_of(feature.params, "layout");
    const auto found = std::find_if(model.layouts.begin(), model.layouts.end(), [&](const auto &one) { return id && one->id == *id; });
    if (found != model.layouts.end())
        return found->get();
    model_steps::refuse(step, Error::lost_reference, "The drawing of its board is not in the project any longer.");
    return nullptr;
}

} // namespace

void read_board(Step &step, const core::Feature &feature, const core::Model &model, const Plan & /*plan*/, std::string_view /*part*/) {
    step.references["process"] = "cnc"; // R-ELEC-008 C9; R-FAB-001 asks the first step of a body
    const auto *layout = layout_of(step, feature, model);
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
    step.values["x"] = spot.at.x;
    step.values["y"] = spot.at.y;
    step.values["z"] = spot.top ? layout->board.thickness : 0;
    step.values["rotation"] = placement->rotation;
    step.references["side"] = spot.top ? "top" : "bottom";
    if (spot.height || !library->electronic->height)
        step.values["height"] = spot.height.value_or(core::electronics::UNKNOWN_HEIGHT);
}

kernel::Result<Solid> component(const Inputs &inputs) {
    const auto &step = inputs.step;
    const auto part = model_library::part_of(step);
    if (!part)
        return part.failure();
    std::optional<kernel::Shape> shape;
    if (const double height = value(step, "height"); height > 0) {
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
    // One on the bottom hangs below the board: half a turn about y mirrors its footprint as the bottom side shows it.
    const kernel::Axis upright{{0, 0, 0}, {0, 0, 1}}, across{{0, 0, 0}, {0, 1, 0}};
    auto at = kernel::turned(upright, value(step, "rotation"));
    if (reference(step, "side") == "bottom")
        at = kernel::then(kernel::turned(across, 180), at);
    at.shift = {value(step, "x"), value(step, "y"), value(step, "z")};
    auto made = kernel::placed(*shape, at);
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

} // namespace eval::model_board
