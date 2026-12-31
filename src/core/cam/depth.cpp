#include "core/cam/depth.h"

#include <cmath>
#include <optional>
#include <string>
#include <utility>

#include "core/cam/toolpath.h"
#include "core/cam/turn.h"
#include "core/cam/work_parts.h"
#include "core/stock/library.h"

namespace core::cam {

namespace {

/** Half of the last place that a depth is shown with: 0.01 mm, or 0.001 in. */
double half_a_step(Units units) { return (units == Units::mm ? 0.005 : 0.0127) + 1e-6; }

} // namespace

double part_below(const Workpiece &piece) { return piece.blank_top - piece.top; }

// trace: R-CAM-040.C1
std::optional<double> shown_depth(const Model &model, const Workpiece &piece, const Operation &operation, const Bit *bit) {
    if (operation.type == "pin_holes")
        return pin_hole_depth(piece);
    Need need{.type = operation.type, .line = number_in(operation.need, "line")};
    ask_of_body(need, model, piece, operation, bit);
    // How deep a mark or a tap goes is known with its bit only.
    if (operation.type == "spot" && !bit && !number_in(operation.settings, "depth"))
        return {};
    // The shape says how deep a V-carve goes from place to place; its floor in the model is where it ends at the latest.
    if (operation.type == "v_carve" && !need.depth) {
        const auto depth = carving_floor(piece, operation);
        return depth ? std::optional(piece.blank_top - *depth) : std::nullopt;
    }
    return need.depth;
}

// trace: R-CAM-040.C3, R-CAM-040.C4
std::string settle_depth(const Model &model, const Workpiece &piece, Operation &operation, double typed, const Bit *bit) {
    const auto is_shown = [&](const Operation &one) {
        const auto same = [&](const Bit *with) {
            const auto shown = shown_depth(model, piece, one, with);
            return shown && std::abs(*shown - typed) <= half_a_step(model.units);
        };
        return same(bit) || (bit && same(nullptr));
    };
    if (operation.settings.contains("depth") && is_shown(operation))
        return {};
    auto plain = operation;
    plain.settings.erase("depth");
    if (is_shown(plain)) {
        operation.settings.erase("depth");
        return {};
    }
    if (operation.type == "pin_holes")
        return "Pin holes go through the blank and into the board under it, so that the pins stand firm.";
    if (operation.type == "countersink")
        return "How deep a countersink goes follows from the screw head and the angle of the bit. Change the countersink in the part instead.";
    if (operation.type == "engrave")
        return "How deep an engraved line goes follows from its width and the angle of the bit. Type another line width instead.";
    plain.settings.insert_or_assign("depth", json::Value{std::round((typed - part_below(piece)) * 1e6) / 1e6});
    // A cut that comes out of the part goes on through the blank. Whoever types where the part or the blank ends means that; another number would
    // be cut deeper or less deep than it says.
    const double off = half_a_step(model.units);
    const bool ends = std::abs(typed - (piece.blank_top - piece.bottom)) <= off || std::abs(typed - (piece.blank_top - piece.blank_bottom)) <= off;
    if (const auto shown = shown_depth(model, piece, plain, bit); shown && std::abs(*shown - typed) > off && !ends) {
        const auto length = [&](double mm) { return stock::length_text(mm, model.units); };
        return "This cut goes through the part, and the bit ends " + length(*shown) + " below the top of the blank. Type that, or less than " + length(piece.blank_top - piece.bottom) + " to stay in the part.";
    }
    operation.settings = std::move(plain.settings);
    return {};
}

} // namespace core::cam
