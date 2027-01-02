#include "spikes/auto_place/bench.h"

#include "core/electronics/layout.h"
#include "core/electronics/netlist.h"
#include "core/electronics/placed.h"
#include "core/library/electronic.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace auto_place {
namespace {

Point2 quarter(Point2 point) { return {-point.y, point.x}; }

Turned boxed(Turned turned) {
    turned.low = {HUGE_VAL, HUGE_VAL};
    turned.high = {-HUGE_VAL, -HUGE_VAL};
    const auto hold = [&](Point2 at, double radius) {
        turned.low = {std::min(turned.low.x, at.x - radius), std::min(turned.low.y, at.y - radius)};
        turned.high = {std::max(turned.high.x, at.x + radius), std::max(turned.high.y, at.y + radius)};
    };
    for (const auto &corner : turned.outline)
        hold(corner, 0);
    for (const auto &pad : turned.pads)
        hold(pad.at, pad.radius);
    return turned;
}

int turn_of(double rotation) {
    const double turns = rotation / 90;
    if (std::abs(turns - std::round(turns)) > 1e-9)
        throw std::runtime_error("the spike turns parts by quarters only");
    return int(((std::lround(turns) % 4) + 4) % 4);
}

Role role_of(const library::Electronic &part) {
    if (part.is_controller())
        return Role::centre;
    return part.at_edge || part.prefix == "S" || part.prefix == "J" ? Role::edge : Role::none;
}

} // namespace

Item item_of(const std::string &part, const std::vector<Point2> &outline, const std::vector<Pad> &pads) {
    Item item{.part = part, .turns = {}, .role = Role::none, .fixed = false};
    Turned turned{.outline = outline, .pads = pads, .low = {}, .high = {}};
    for (auto &one : item.turns) {
        one = boxed(turned);
        std::ranges::transform(turned.outline, turned.outline.begin(), quarter);
        for (auto &pad : turned.pads)
            pad.at = quarter(pad.at);
    }
    return item;
}

Bench bench_of(const core::Model &model, const std::vector<std::string> &fixed) {
    const auto &layout = *model.layouts.back();
    Bench bench{.width = layout.width, .height = layout.height, .nets = {}, .items = {}, .start = {}};
    for (const auto &net : model.netlist->nets)
        bench.nets.push_back(net.id);
    for (const auto &placement : layout.placements) {
        const auto *listed = core::electronics::part_named(*model.netlist, placement.part);
        const auto library = core::electronics::electronic_part(model, listed->library);
        const auto &electronic = *library->electronic;
        std::vector<Pad> pads;
        for (const auto &pad : electronic.pads) {
            if (pad.shape != "round" || pad.width != pad.height)
                throw std::runtime_error(placement.part + " has pads that are not round");
            const auto pin = placement.part + "." + pad.pin;
            const auto *net = core::electronics::net_of(*model.netlist, pin);
            pads.push_back({.pin = pin, .at = pad.at, .radius = pad.width / 2, .net = net ? int(net - model.netlist->nets.data()) : -1});
        }
        if (!placement.spot->top)
            throw std::runtime_error(placement.part + " is on the bottom");
        auto item = item_of(placement.part, electronic.outline, pads);
        item.role = role_of(electronic);
        item.fixed = std::ranges::find(fixed, placement.part) != fixed.end();
        bench.items.push_back(std::move(item));
        bench.start.push_back({placement.spot->at, turn_of(placement.rotation)});
    }
    return bench;
}

core::Model moved_to(const core::Model &model, const Bench &bench, const Places &places) {
    auto result = model;
    auto layout = *model.layouts.back();
    for (std::size_t i = 0; i < places.size(); ++i) {
        if (layout.placements[i].part != bench.items[i].part)
            throw std::logic_error("the board has other parts");
        layout.placements[i].spot->at = places[i].at;
        layout.placements[i].rotation = places[i].turn * 90.0;
    }
    result.layouts.back() = std::make_shared<const core::electronics::Layout>(std::move(layout));
    return result;
}

} // namespace auto_place
