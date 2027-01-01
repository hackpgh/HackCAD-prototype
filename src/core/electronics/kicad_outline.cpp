#include "core/electronics/kicad_outline.h"

#include "core/artwork/outlines.h"
#include "core/electronics/flat.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using kernel::Point2;

/** Points of a round piece for comparing closed lines with each other. */
constexpr int PER_CURVE = 16;

std::string in_line(int line) { return line > 0 ? " (line " + std::to_string(line) + ")" : ""; }

LinkedRim rim_of_chain(Chain chain) {
    if (artwork::area_of(chain.line) < 0) {
        chain.line = artwork::reversed(chain.line);
        std::ranges::reverse(chain.keys);
    }
    std::vector<std::string> names(chain.line.size());
    return {rim_of(std::move(chain.line), std::move(names)), std::move(chain.keys)};
}

const kernel::Circle *circle_in(const Chain &chain) { return chain.line.size() == 1 ? std::get_if<kernel::Circle>(&chain.line.front()) : nullptr; }

} // namespace

std::variant<OutlineFound, Refusal> outline_of(const std::vector<LoosePiece> &pieces) {
    if (pieces.empty())
        return Refusal{"The board has no outline. In KiCad it is drawn on the layer Edge.Cuts."};
    auto chains = chains_of(pieces);
    auto &closed = chains.closed;
    std::ranges::stable_sort(closed, [](const Chain &a, const Chain &b) { return std::abs(artwork::area_of(a.line)) > std::abs(artwork::area_of(b.line)); });
    const Chain *gap = nullptr;
    double widest = closed.empty() ? 0 : std::hypot(artwork::box_of(closed.front().line).width(), artwork::box_of(closed.front().line).height());
    for (const auto &open : chains.open)
        if (const auto box = artwork::box_of(open.line); std::hypot(box.width(), box.height()) > widest) {
            widest = std::hypot(box.width(), box.height());
            gap = &open;
        }
    if (gap) // what is open is larger than all that is closed: that was to be the board
        return Refusal{"The outline of the board is not closed: there is a gap between " + place_in_file(artwork::end_of(gap->line.back())) + " and " +
                       place_in_file(artwork::start_of(gap->line.front())) + in_line(gap->from) + ". Close it in KiCad on the layer Edge.Cuts."};
    if (closed.empty() || std::abs(artwork::area_of(closed.front().line)) < 1)
        return Refusal{"The board has no closed outline on the layer Edge.Cuts."};

    std::vector<std::vector<Point2>> rings;
    for (const auto &chain : closed)
        rings.push_back(artwork::points_of(chain.line, PER_CURVE));
    const auto crossings = crossings_of(rings);
    if (!crossings)
        return Refusal{"The outline of the board has too many pieces to be checked."};
    std::vector<std::optional<Point2>> bad(closed.size()); // crosses itself, or one that is larger
    for (const auto &one : *crossings) {
        if (one.a == 0 && one.b == 0)
            return Refusal{"The outline of the board crosses itself at " + place_in_file(one.at) + "."};
        if (one.a == 0 && circle_in(closed[one.b])) // a round hole over the edge is cut like any other
            continue;
        if (!bad[one.a] || one.a == one.b)
            bad[one.b] = one.at;
    }

    OutlineFound found;
    found.outer = rim_of_chain(closed.front());
    std::vector<std::size_t> kept;
    for (std::size_t i = 1; i < closed.size(); ++i) {
        const auto &chain = closed[i];
        const auto *circle = circle_in(chain);
        const Point2 at = circle ? circle->centre : artwork::start_of(chain.line.front());
        const auto leave = [&](const char *kind, Point2 where) { found.left_out.push_back({kind, "", where, chain.from}); };
        if (circle && std::ranges::any_of(found.holes, [&](const LinkedHole &one) { return std::hypot(one.at.x - at.x, one.at.y - at.y) < 0.01; }))
            continue;
        if (bad[i])
            leave("outline_crossing", *bad[i]);
        else if (!inside(rings.front(), at))
            leave("outline_outside", at);
        else if (std::ranges::any_of(kept, [&](std::size_t other) { return inside(rings[other], at); }))
            leave("outline_inside", at);
        else if (circle)
            found.holes.push_back({"", chain.keys.front(), "", at, at, circle->radius * 2});
        else {
            found.cut_outs.push_back(rim_of_chain(chain));
            kept.push_back(i);
        }
    }
    for (const auto &open : chains.open)
        found.left_out.push_back({"outline_open", "", artwork::end_of(open.line.back()), open.from});
    return found;
}

} // namespace core::electronics
