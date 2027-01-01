#include "core/electronics/jumper_body.h"

#include "core/electronics/board_form.h"
#include "core/electronics/jumper.h"
#include "core/kernel/motion.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

using kernel::Point2;

/** A 22 AWG wire: 0.644 mm (table of https://en.wikipedia.org/wiki/American_wire_gauge, after ASTM B258; checked 2027-01-01). */
constexpr double WIRE = 0.644;
constexpr double LEAD = 0.58; ///< Of the library part `resistor`, from the data sheet that it names.
constexpr double OUT = 1;     ///< How far the legs come out of the other side of the board: our own.

double half_width(const std::vector<Point2> &outline) {
    return std::ranges::max(outline, {}, &Point2::x).x;
}

/** An outline in x and z, made `thick` along y about the middle. */
kernel::Result<kernel::Shape> upright(const std::vector<Point2> &outline, double thick, const std::string &step) {
    const auto flat = block_of(outline, thick, step);
    if (!flat)
        return flat.failure();
    auto standing = kernel::turned({{0, 0, 0}, {1, 0, 0}}, 90);
    standing.shift = {0, thick / 2, 0};
    auto made = kernel::placed(flat->shape, standing);
    if (!made)
        return made.failure();
    return std::move(made->shape);
}

/** A wire of a thickness bent down through both holes, its underside at a height. */
std::vector<Point2> bent(double length, double thick, double under, double down) {
    const double half = thick / 2;
    return {{-half, down}, {half, down}, {half, under}, {length - half, under}, {length - half, down}, {length + half, down}, {length + half, under + thick}, {-half, under + thick}};
}

/** The measures of a 0 ohm resistor on its leads. */
struct Resistor {
    double half = 0, thick = 0;
    bool lies = false;    ///< Else it stands on its first hole.
    double leads_up = 0;  ///< The underside of its leads between the holes.
};
Resistor resistor_of(const JumperForm &form) {
    const auto &part = resistor_part();
    Resistor made{.half = half_width(part.outline), .thick = part.height.value_or(2 * JUMPER_ABOVE)};
    made.lies = form.length > 2 * made.half + LEAD;
    made.leads_up = made.lies ? (made.thick - LEAD) / 2 : 2 * made.half + LEAD;
    return made;
}

} // namespace

JumperForm form_of(const Layout &layout, const Jumper &jumper) {
    const bool top = wires_on_top(layout);
    const double angle = std::atan2(jumper.to.y - jumper.from.y, jumper.to.x - jumper.from.x) * 180 / std::numbers::pi;
    // A part on the bottom is turned over about y first, which makes its x point the other way.
    return {.length = length_of(jumper), .thickness = layout.board.thickness, .resistor = jumper.resistor, .at = Spot{jumper.from, top, {}}, .rotation = top ? angle : angle + 180};
}

double height_of(const JumperForm &form) {
    if (!form.resistor)
        return JUMPER_ABOVE + WIRE;
    const auto made = resistor_of(form);
    return std::max(made.thick, made.leads_up + LEAD);
}

kernel::Result<kernel::Shape> body_of(const JumperForm &form, const std::string &step) {
    const double down = -form.thickness - OUT;
    if (!form.resistor)
        return upright(bent(form.length, WIRE, JUMPER_ABOVE, down), WIRE, step);
    const auto [half, thick, lies, leads_up] = resistor_of(form);
    const double middle = form.length / 2;
    const std::vector<Point2> body = lies ? std::vector<Point2>{{middle - half, 0}, {middle + half, 0}, {middle + half, thick}, {middle - half, thick}}
                                          : std::vector<Point2>{{-thick / 2, 0}, {thick / 2, 0}, {thick / 2, 2 * half}, {-thick / 2, 2 * half}};
    const auto leads = upright(bent(form.length, LEAD, leads_up, down), LEAD, step);
    const auto block = upright(body, thick, step);
    if (!leads)
        return leads.failure();
    if (!block)
        return block.failure();
    return kernel::combine(kernel::Boolean::join, *block, *leads);
}

} // namespace core::electronics
