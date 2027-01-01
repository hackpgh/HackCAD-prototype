#include "core/electronics/board_check.h"

#include "core/electronics/board_shape.h"
#include "core/electronics/flat.h"
#include "core/electronics/jumper.h"
#include "core/electronics/placed.h"
#include "core/electronics/rules.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

constexpr double CLOSE = 0.0005; ///< Less than this too little is a matter of rounding.

/** A hole and what it belongs to. */
struct Hole {
    std::string item; ///< A designator, or the ID of a via or a mounting hole.
    Flat shape;
    bool plated = false;
};

kernel::Point2 middle_of(const Flat &flat) {
    const auto box = box_of(flat);
    return {(box.low.x + box.high.x) / 2, (box.low.y + box.high.y) / 2};
}

/** How far a shape is from a closed line, whichever side it is on. */
double to_line(const std::vector<kernel::Point2> &line, const Flat &flat) {
    double least = std::numeric_limits<double>::max();
    for (std::size_t i = 0; i < line.size(); ++i)
        least = std::min(least, distance({{line[i], line[(i + 1) % line.size()]}, 0}, flat));
    return least;
}

class Check {
  public:
    Check(const Model &model, const Layout &layout, BoardShape shape, const std::function<bool()> &stop)
        : model_(model), layout_(layout), shape_(std::move(shape)), rules_(rules_of(layout.board)), parts_(placed_parts(model, layout)),
          copper_(copper_of(layout, parts_)), stop_(stop) {}

    Checked all() {
        for (const auto &step : {&Check::widths, &Check::clearances, &Check::outline, &Check::holes, &Check::parts, &Check::areas, &Check::sides}) {
            if (stop_ && stop_())
                break;
            (this->*step)();
        }
        found_.unrouted = differences(model_, parts_, copper_).open;
        return std::move(found_);
    }

  private:
    void widths() {
        for (const auto &trace : layout_.board.traces)
            if (trace.width < rules_.least_width - CLOSE && !trace.points.empty())
                found_.errors.push_back({"trace_width", trace.points[(trace.points.size() - 1) / 2], {trace.id}, {trace.net}, trace.width, rules_.least_width});
    }

    /** One for each two things that are too close; the pads of one part count as one thing among themselves. */
    void clearances() {
        std::map<std::pair<std::string, std::string>, Finding> worst;
        for (const auto &[a, b] : couples_within(copper_, rules_.clearance)) {
            const auto &one = copper_[a], &other = copper_[b];
            if (same_net(one, other))
                continue;
            const auto gap = gap_between(one, other);
            if (gap.distance >= rules_.clearance - CLOSE)
                continue;
            const bool inside_part = !one.part.empty() && one.part == other.part;
            const auto key = inside_part ? std::pair(one.part, one.part) : std::pair(one.item, other.item);
            Finding now{"clearance", gap.at, {one.item, other.item}, {one.net, other.net}, gap.distance, rules_.clearance};
            const auto [place, is_new] = worst.emplace(key, now);
            if (!is_new && gap.distance < *place->second.measured)
                place->second = std::move(now);
            if (stop_ && stop_())
                return;
        }
        for (auto &[key, finding] : worst)
            found_.errors.push_back(std::move(finding));
    }

    [[nodiscard]] bool on_board_whole(const Flat &flat) const {
        return within(shape_.outer.corners, flat) &&
               std::none_of(shape_.cut_outs.begin(), shape_.cut_outs.end(), [&](const Rim &cut) { return distance({cut.corners, 0}, flat) <= 0; });
    }

    void outline() {
        for (const auto &part : parts_) {
            const auto pad = std::find_if(part.pads.begin(), part.pads.end(), [&](const PlacedPad &one) { return !on_board_whole(one.copper); });
            if (pad != part.pads.end())
                found_.errors.push_back({"beyond_outline", middle_of(pad->copper), {part.part + "." + pad->pin}, {}, {}, {}});
            else if (!part.outline.empty() && !within(shape_.outer.corners, {part.outline, 0}))
                found_.errors.push_back({"beyond_outline", part.spot.at, {part.part}, {}, {}, {}});
            else
                continue;
            beyond_.insert(part.part);
        }
        for (const auto &one : copper_)
            if (one.kind != Copper::Kind::pad)
                for (const auto &shape : one.shapes)
                    if (!on_board_whole(shape)) {
                        found_.errors.push_back({"beyond_outline", middle_of(shape), {one.item}, {}, {}, {}});
                        beyond_.insert(one.item);
                        break;
                    }
    }

    [[nodiscard]] std::vector<Hole> all_holes() const {
        std::vector<Hole> holes;
        for (const auto &part : parts_) {
            for (const auto &pad : part.pads)
                if (pad.hole)
                    holes.push_back({part.part, *pad.hole, true});
            for (const auto &hole : part.holes)
                holes.push_back({part.part, hole, false});
        }
        for (const auto &ring : rings_of(layout_.board))
            holes.push_back({ring.id, {{ring.at}, ring.drill / 2}, true});
        for (const auto &hole : layout_.board.holes)
            holes.push_back({hole.id, {{hole.at}, hole.diameter / 2}, false});
        return holes;
    }

    void holes() {
        auto holes = all_holes();
        std::map<std::string, Finding> edges; // the nearest hole of each thing
        for (const auto &hole : holes) {
            if (beyond_.contains(hole.item))
                continue;
            double gap = on_board_whole(hole.shape) ? to_line(shape_.outer.corners, hole.shape) : 0;
            for (const auto &cut : shape_.cut_outs)
                gap = std::min(gap, to_line(cut.corners, hole.shape));
            if (gap < HOLE_TO_EDGE - CLOSE)
                if (const auto [place, is_new] = edges.emplace(hole.item, Finding{"hole_to_edge", middle_of(hole.shape), {hole.item}, {}, gap, HOLE_TO_EDGE});
                    !is_new && gap < *place->second.measured) {
                    place->second.at = middle_of(hole.shape);
                    place->second.measured = gap;
                }
        }
        for (auto &[item, finding] : edges)
            found_.errors.push_back(std::move(finding));
        std::sort(holes.begin(), holes.end(), [](const Hole &a, const Hole &b) { return box_of(a.shape).low.x < box_of(b.shape).low.x; });
        std::map<std::pair<std::string, std::string>, Finding> pairs;
        for (std::size_t i = 0; i < holes.size(); ++i) {
            const double reach = box_of(holes[i].shape).high.x + HOLE_TO_HOLE;
            for (std::size_t k = i + 1; k < holes.size() && box_of(holes[k].shape).low.x < reach; ++k) {
                const double gap = distance(holes[i].shape, holes[k].shape);
                if (gap >= HOLE_TO_HOLE - CLOSE)
                    continue;
                const auto key = std::minmax(holes[i].item, holes[k].item);
                pairs.emplace(std::pair(key.first, key.second),
                              Finding{"hole_to_hole", between(holes[i].shape, holes[k].shape), {key.first, key.second}, {}, gap, HOLE_TO_HOLE});
            }
        }
        for (auto &[key, finding] : pairs)
            found_.errors.push_back(std::move(finding));
        for (const auto &hole : holes)
            if (!hole.plated)
                for (const auto &one : copper_)
                    if (std::any_of(one.shapes.begin(), one.shapes.end(), [&](const Flat &shape) { return distance(shape, hole.shape) <= 0; }))
                        found_.errors.push_back({"hole_in_copper", middle_of(hole.shape), {hole.item, one.item}, {}, {}, {}});
    }

    void parts() {
        for (std::size_t i = 0; i < parts_.size(); ++i)
            for (std::size_t k = i + 1; k < parts_.size(); ++k)
                if (parts_[i].spot.top == parts_[k].spot.top && overlap(parts_[i].outline, parts_[k].outline))
                    found_.errors.push_back({"parts_overlap", {(parts_[i].spot.at.x + parts_[k].spot.at.x) / 2, (parts_[i].spot.at.y + parts_[k].spot.at.y) / 2},
                                             {parts_[i].part, parts_[k].part}, {}, {}, {}});
        wires();
    }

    /** The wire of a jumper lies over a part or over another wire (R-ELEC-018 C2). */
    void wires() {
        const bool top = wires_on_top(layout_);
        const auto &jumpers = layout_.board.jumpers;
        for (std::size_t i = 0; i < jumpers.size(); ++i) {
            const auto wire = wire_of(jumpers[i]);
            const auto report = [&](const std::string &other) { found_.errors.push_back({"parts_overlap", middle_of(wire), {jumpers[i].id, other}, {}, {}, {}}); };
            for (const auto &part : parts_)
                if (part.spot.top == top && overlap(wire.core, part.outline))
                    report(part.part);
            for (std::size_t k = i + 1; k < jumpers.size(); ++k)
                if (overlap(wire.core, wire_of(jumpers[k]).core))
                    report(jumpers[k].id);
        }
    }

    /** Areas that stay free of copper (R-ELEC-008 C8). */
    void areas() {
        for (const auto &area : layout_.board.keep_outs)
            for (const auto &one : copper_)
                for (const auto &shape : one.shapes)
                    if (distance({area.points, 0}, shape) <= 0) {
                        found_.errors.push_back({"keep_out", between({area.points, 0}, shape), {one.item, area.id}, {}, {}, {}});
                        break;
                    }
    }

    /** Surface pads on the side of a board that has no copper there. */
    void sides() {
        if (layout_.board.copper > 1)
            return;
        for (const auto &part : parts_)
            for (const auto &pad : part.pads)
                if (!pad.hole && pad.top) {
                    found_.errors.push_back({"no_copper", part.spot.at, {part.part}, {}, {}, {}});
                    break;
                }
    }

    const Model &model_;
    const Layout &layout_;
    BoardShape shape_;
    Rules rules_;
    std::vector<PlacedPart> parts_;
    std::vector<Copper> copper_;
    const std::function<bool()> &stop_;
    std::set<std::string> beyond_; ///< What is reported as beyond the outline: its holes are not reported once more.
    Checked found_;
};

} // namespace

std::variant<Checked, Refusal> check_board(const Model &model, const Layout &layout, const std::function<bool()> &stop) {
    auto shape = shape_of(model, layout);
    if (auto *refused = std::get_if<Refusal>(&shape))
        return std::move(*refused);
    return Check(model, layout, std::get<BoardShape>(std::move(shape)), stop).all();
}

} // namespace core::electronics
