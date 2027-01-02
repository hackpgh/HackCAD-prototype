#include "core/electronics/carrier.h"

#include "core/artwork/outlines.h"
#include "core/electronics/board_form.h"
#include "core/electronics/jumper_body.h"
#include "core/electronics/linked.h"
#include "core/electronics/modules.h"
#include "core/electronics/mounting_plate.h"
#include "core/electronics/placed.h"
#include "core/electronics/typed_board.h"
#include "core/eval/model_steps.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <variant>

namespace core::electronics {
namespace {

using kernel::Point2;

constexpr const char *PICK_ONE = "Pick a board or a mounting plate.";

/** Adds a port; two of one name on a part are told apart by a number. */
void add_port(Carrier &carrier, const std::string &of, CarrierPort port) {
    port.id = of + "/" + port.name;
    const auto base = port.id;
    const auto taken = [&] { return std::ranges::any_of(carrier.ports, [&](const auto &one) { return one.id == port.id; }); };
    for (int number = 2; taken(); ++number)
        port.id = base + "-" + std::to_string(number);
    carrier.ports.push_back(std::move(port));
}

/** Takes the outline, the bodies and the ports from the common form of a board, whose lower face is at z = 0. */
void take_form(Carrier &carrier, BoardForm form, double foot) {
    carrier.shape = std::move(form.shape);
    carrier.thickness = form.thickness;
    carrier.above = form.thickness;
    for (auto &body : form.bodies) {
        const double height = body.height.value_or(UNKNOWN_HEIGHT);
        if (!body.height)
            carrier.unknown.push_back(body.part);
        if (body.top)
            carrier.above = std::max(carrier.above, foot + height);
        else
            carrier.below = std::max(carrier.below, height);
        for (const auto &port : body.ports)
            add_port(carrier, body.part, {.id = {}, .name = port.name, .at = port.at, .out = port.out, .width = port.width, .height = port.height, .up = port.up, .card = port.card});
        carrier.bodies.push_back({.id = body.part, .name = body.name, .outline = std::move(body.outline), .at = body.at, .rotation = body.rotation, .top = body.top, .warm = body.warm,
                                  .height = body.height ? std::optional(body.top ? foot + *body.height : *body.height) : std::nullopt});
    }
}

/**
 * What a board from KiCad tells of itself: the holes for its screws, and which heights are only estimated (R-ELEC-020 C3). A part without
 * a 3D model keeps the room of its block, but nobody knows how high it is, nor where something plugs into it.
 */
void take_link(Carrier &carrier, const Linked &link) {
    for (const auto &hole : link.holes) // a screw goes through the middle of a slot
        carrier.holes.push_back({{{(hole.at.x + hole.to.x) / 2, (hole.at.y + hole.to.y) / 2}}, hole.diameter / 2});
    for (const auto &part : link.parts) {
        if (!part.estimated)
            continue;
        carrier.unknown.push_back(part.name);
        for (auto &body : carrier.bodies)
            if (body.id == part.name)
                body.height.reset();
        for (auto &port : carrier.ports)
            if (port.id.starts_with(part.name + "/"))
                port.up.reset();
    }
}

std::variant<Carrier, Refusal> of_layout(const Model &model, const Feature &feature, Carrier carrier) {
    const auto *id = eval::model_steps::text_of(feature.params, "layout");
    const auto found = std::ranges::find_if(model.layouts, [&](const auto &one) { return id && one->id == *id; });
    if (found == model.layouts.end())
        return Refusal{"The drawing of " + feature.name + " is not in the project any longer."};
    const auto &layout = **found;
    auto form = form_of(model, layout);
    if (auto *refused = std::get_if<Refusal>(&form))
        return std::move(*refused);
    auto &board = std::get<BoardForm>(form);
    for (const auto &hole : layout.board.holes) // a linked board has its own
        carrier.holes.push_back({{hole.at}, hole.diameter / 2});
    const double thickness = board.thickness;
    take_form(carrier, std::move(board), thickness);
    if (layout.board.link) { // its parts are not those of the circuit, also when they are called the same
        take_link(carrier, *layout.board.link);
        return carrier;
    }
    for (const auto &jumper : layout.board.jumpers) { // no part of the circuit, but it needs its room
        const auto made = form_of(layout, jumper);
        auto &room = made.at.top ? carrier.above : carrier.below;
        room = std::max(room, height_of(made) + (made.at.top ? thickness : 0));
    }
    for (auto &body : carrier.bodies)
        if (const auto *part = model.netlist ? part_named(*model.netlist, body.id) : nullptr) {
            body.library = part->library;
            const auto kind = electronic_part(model, body.library);
            if (kind && kind->electronic->picture)
                body.picture = PictureArea{.at = on_board({.at = body.at, .top = body.top, .height = {}}, body.rotation, kind->electronic->picture_middle()), .turn = body.rotation,
                                           .width = kind->electronic->picture->width, .height = kind->electronic->picture->height};
        }
    return carrier;
}

/** A module or a typed board: what rests on the standoffs is not always z = 0 of its own frame. */
std::variant<Carrier, Refusal> of_module(const Module &module, Carrier carrier) {
    const double seat = module.seat();
    auto &rim = carrier.shape.outer;
    for (std::size_t i = 0; i < module.outline.size(); ++i) {
        rim.line.emplace_back(kernel::Line{module.outline[i], module.outline[(i + 1) % module.outline.size()]});
        rim.names.push_back("edge-" + std::to_string(i + 1));
    }
    rim.corners = module.outline;
    carrier.thickness = module.underside + module.thickness - seat;
    carrier.above = std::max(carrier.thickness, module.height - seat);
    carrier.below = seat + module.below;
    for (const auto &hole : module.holes)
        carrier.holes.push_back({{hole.at}, hole.size / 2});
    for (const auto &port : module.ports)
        add_port(carrier, module.feature, {.id = {}, .name = port.name, .at = port.at, .out = port.direction, .width = port.width, .height = port.height,
                                          .up = port.up ? std::optional(*port.up - seat) : std::nullopt, .card = port.card});
    carrier.bodies.push_back({.id = module.feature, .name = module.name, .outline = module.outline, .at = {}, .warm = module.warm, .height = carrier.above});
    if (module.picture)
        carrier.bodies.back().picture = PictureArea{.at = module.picture_at, .turn = 0, .width = module.picture->width, .height = module.picture->height};
    carrier.at = module.at;
    carrier.at.shift = kernel::applied(module.at, {0, 0, seat});
    return carrier;
}

std::variant<Carrier, Refusal> of_plate(const Model &model, const Feature &feature, Carrier carrier) {
    const auto plate = plate_of(model, feature);
    if (!plate)
        return Refusal{feature.name + " cannot be built as it is now. Put that right first."};
    auto form = form_of(*plate);
    if (auto *refused = std::get_if<Refusal>(&form))
        return std::move(*refused);
    const auto box = plate->box();
    carrier.plate = true;
    take_form(carrier, std::get<BoardForm>(std::move(form)), plate->thickness);
    const Point2 middle{(box.low.x + box.high.x) / 2, (box.low.y + box.high.y) / 2};
    for (const auto &module : plate->modules)
        for (auto &body : carrier.bodies)
            if (module.picture && body.id == module.feature) {
                const auto at = kernel::applied(module.at, {module.picture_at.x, module.picture_at.y, 0});
                body.picture = PictureArea{.at = {at.x - middle.x, at.y - middle.y}, .turn = body.rotation, .width = module.picture->width, .height = module.picture->height};
            }
    carrier.at.shift = {middle.x, middle.y, plate->z};
    return carrier;
}

/** How far along the ray from a point the line between two others is crossed; nothing when it is not. */
std::optional<double> crossing(const Point2 &from, const Point2 &way, const Point2 &a, const Point2 &b) {
    const double ex = b.x - a.x, ey = b.y - a.y, across = way.x * ey - way.y * ex;
    if (std::abs(across) < 1e-9)
        return std::nullopt;
    const double dx = a.x - from.x, dy = a.y - from.y, on = (dx * way.y - dy * way.x) / across;
    return on < -1e-9 || on > 1 + 1e-9 ? std::nullopt : std::optional((dx * ey - dy * ex) / across);
}

} // namespace

bool is_carrier(const Feature &feature) {
    return feature.type == "board" || feature.type == MOUNTING_PLATE || feature.type == REFERENCE_BOARD || feature.type == "library_part";
}

std::variant<Carrier, Refusal> carrier_of(const Model &model, std::string_view feature) {
    const auto *step = step_named(model, feature);
    if (!step || !is_carrier(*step))
        return Refusal{step ? PICK_ONE : "The board of this enclosure is not in the project any longer. Edit it and pick another."};
    if (step->suppressed)
        return Refusal{step->name + " is switched off."};
    Carrier carrier;
    carrier.feature = step->id;
    carrier.name = step->name;
    if (step->type == "board")
        return of_layout(model, *step, std::move(carrier));
    if (step->type == MOUNTING_PLATE)
        return of_plate(model, *step, std::move(carrier));
    const auto module = module_of(model, *step);
    return module ? of_module(*module, std::move(carrier)) : Refusal{PICK_ONE};
}

std::optional<Facing> facing_of(const Carrier &carrier, const CarrierPort &port, double clearance) {
    const auto &rim = carrier.shape.outer.corners;
    const double turn = artwork::area_of(carrier.shape.outer.line) < 0 ? -1 : 1; // below 0 when it runs clockwise
    std::optional<Facing> best;
    double least = 0;
    for (std::size_t i = 0; i < rim.size(); ++i) {
        const auto &a = rim[i], &b = rim[(i + 1) % rim.size()];
        const double length = std::hypot(b.x - a.x, b.y - a.y);
        const auto along = length > 0 ? crossing(port.at, port.out, a, b) : std::nullopt;
        const double lean = length > 0 ? turn * (port.out.x * (b.y - a.y) - port.out.y * (b.x - a.x)) / length : 0;
        if (!along || lean < 0.2 || (best && std::abs(*along) >= least))
            continue;
        least = std::abs(*along);
        best = Facing{.gap = *along + clearance / lean, .lean = lean};
    }
    return best;
}

} // namespace core::electronics
