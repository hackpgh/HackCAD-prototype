// A copy of a chain of lines and arcs that runs beside it at one distance (R-SKT-013 C1 to C4).
#include "core/sketch/edit.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace sketch {
namespace {

constexpr double JOINED = 1.5e-6; // mm: ends that a rule joins are this near
constexpr double NOTHING = 1e-5;  // mm: shorter than this is nothing to draw
constexpr double FAR = 1e5;       // mm: far beyond every sketch

/** One entity of the chain, in the direction in which the chain is walked. */
struct Link {
    const Entity *entity;
    Curve curve;
    bool forward = true;

    Spot first() const { return forward ? Spot::start : Spot::end; }
    Spot last() const { return forward ? Spot::end : Spot::start; }
    Vec begin() const { return curve.at(forward ? curve.from : curve.to); }
    Vec end() const { return curve.at(forward ? curve.to : curve.from); }
    /** The way on at its begin or end. */
    Vec way(bool at_end) const { return unit(curve.towards(at_end == forward ? curve.to : curve.from)) * (forward ? 1 : -1); }
};

struct Chain {
    std::vector<Link> links;
    bool closed = false;
};

bool has_ends(const Entity &entity) { return entity.kind == Kind::line || entity.kind == Kind::arc; }

/** The chain that some entities make; of one entity, with everything that goes on from it without a branch. */
std::variant<Chain, std::string> chain_of(const Sketch &sketch, const std::vector<std::string> &ids) {
    std::vector<const Entity *> given;
    for (const auto &id : ids) {
        const auto *entity = sketch.find(id);
        if (entity->kind == Kind::point)
            continue;
        if (entity->kind == Kind::ellipse || entity->kind == Kind::spline)
            return std::string("Ellipses and splines can't be offset yet; take lines, arcs and circles");
        given.push_back(entity);
    }
    if (given.empty())
        return std::string("Select the lines, arcs or the circle to offset");
    Chain chain;
    if (given[0]->kind == Kind::circle) {
        if (given.size() > 1)
            return std::string("A circle is offset alone; select only the circle");
        chain.links.push_back({given[0], curve_of(*given[0])});
        chain.closed = true;
        return chain;
    }
    const bool grow = given.size() == 1;
    const auto used = [&](const Entity *entity) {
        return std::any_of(chain.links.begin(), chain.links.end(), [&](const Link &link) { return link.entity == entity; });
    };
    /** What goes on at a place: one link, or nothing at an end or where there is more than one way. */
    const auto next = [&](Vec place, const Entity *from, int &ways) {
        std::optional<Link> found;
        ways = 0;
        for (const auto &entity : sketch.entities) {
            const bool mine = grow ? has_ends(entity) && entity.construction == given[0]->construction
                                   : std::find(given.begin(), given.end(), &entity) != given.end();
            if (!mine || &entity == from || !has_ends(entity))
                continue;
            for (const bool forward : {true, false}) {
                Link link{&entity, curve_of(entity), forward};
                if (length(link.begin() - place) <= JOINED) {
                    ++ways;
                    found = link;
                }
            }
        }
        return ways == 1 ? found : std::nullopt;
    };
    chain.links.push_back({given[0], curve_of(*given[0])});
    int ways = 0;
    while (const auto link = next(chain.links.back().end(), chain.links.back().entity, ways)) {
        if (link->entity == chain.links.front().entity) {
            chain.closed = true;
            break;
        }
        if (used(link->entity))
            break;
        chain.links.push_back(*link);
    }
    if (!chain.closed) {
        std::vector<Link> before;
        while (auto link = next((before.empty() ? chain.links.front() : before.back()).begin(),
                                (before.empty() ? chain.links.front() : before.back()).entity, ways)) {
            if (used(link->entity) || std::any_of(before.begin(), before.end(), [&](const Link &one) { return one.entity == link->entity; }))
                break;
            link->forward = !link->forward; // it was found as one that begins here
            before.push_back(*link);
        }
        chain.links.insert(chain.links.begin(), before.rbegin(), before.rend());
    }
    if (!grow && chain.links.size() != given.size())
        return std::string("These don't make one chain; select lines and arcs that go on from one to the next");
    if (chain.closed && chain.links.size() == 1)
        return std::string("These don't make one chain; select lines and arcs that go on from one to the next");
    // An outline is walked with its inside on the left.
    if (chain.closed) {
        double area = 0;
        for (const auto &link : chain.links) {
            const auto corners = link.curve.corners(link.curve.from, link.curve.to);
            for (std::size_t i = 0; i + 1 < corners.size(); ++i)
                area += cross(corners[i], corners[i + 1]) * (link.forward ? 1 : -1);
        }
        if (area < 0) {
            std::reverse(chain.links.begin(), chain.links.end());
            for (auto &link : chain.links)
                link.forward = !link.forward;
        }
    }
    return chain;
}

double distance(const Chain &chain, Vec point) {
    double least = INFINITY;
    for (const auto &link : chain.links)
        least = std::min(least, length(link.curve.at(link.curve.nearest(point)) - point));
    return least;
}

/** Whether a point that is `nearby` from the outline, or farther, is inside it: how often the outline goes around it. */
bool inside(const Chain &chain, Vec point, double nearby) {
    double angle = 0;
    for (const auto &link : chain.links) {
        const auto &c = link.curve;
        const int steps = c.straight ? 1 : 8 + static_cast<int>((c.to - c.from) * std::sqrt(length(c.along) / nearby));
        for (int i = 0; i < steps; ++i) {
            const auto a = c.at(c.from + (c.to - c.from) * i / steps) - point, b = c.at(c.from + (c.to - c.from) * (i + 1) / steps) - point;
            angle += std::atan2(cross(a, b), dot(a, b)) * (link.forward ? 1 : -1);
        }
    }
    return std::abs(angle) > std::numbers::pi;
}

/** A link moved to the side. Its ends are those of the original unless it had to go on to a corner. */
struct Piece {
    std::size_t link; ///< The place in the chain.
    Curve curve;
    bool forward;
    bool first_kept = true, last_kept = true; ///< Whether the begin and the end are still beside the original's.

    double begin_t() const { return forward ? curve.from : curve.to; }
    double end_t() const { return forward ? curve.to : curve.from; }
    Vec begin() const { return curve.at(begin_t()); }
    Vec end() const { return curve.at(end_t()); }
    double size() const { return length(curve.towards(curve.from)) * (curve.to - curve.from); }

    /** Goes on from its begin or end to a place on the same line or circle, when that is beyond it. */
    void reach(Vec place, bool at_end) {
        const bool up = at_end == forward; // whether t grows on the way there
        const double from = up ? curve.to : curve.from;
        double by;
        if (curve.straight)
            by = dot(place - curve.middle, curve.along) / dot(curve.along, curve.along) - from;
        else
            by = std::remainder(std::atan2(place.y - curve.middle.y, place.x - curve.middle.x) - from, full_turn);
        if ((up ? by : -by) * length(curve.towards(from)) <= 1e-9 || (curve.round() && curve.to - curve.from + std::abs(by) >= full_turn))
            return;
        (up ? curve.to : curve.from) = from + by;
        (at_end ? last_kept : first_kept) = false;
    }
};

/** The whole line or circle that a piece is part of. */
Curve whole(const Curve &curve) {
    if (!curve.straight)
        return {curve.middle, curve.along, curve.across, 0, full_turn, false};
    const auto way = unit(curve.along) * FAR;
    return {curve.at(curve.from) - way, way * 2, {}, 0, 1, true};
}
/** A line whose t runs from 0 to 1 again. */
Curve trimmed(const Curve &curve, double from, double to) {
    auto out = curve;
    if (curve.straight) {
        out.middle = curve.at(from);
        out.along = curve.at(to) - out.middle;
        out.from = 0;
        out.to = 1;
    } else {
        out.from = from;
        out.to = to;
    }
    return out;
}

/** Two pieces of the same line that lie on each other become one, such as on both sides of a notch that is filled up. */
void merge(std::vector<Piece> &pieces, const Chain &chain) {
    for (std::size_t i = 0; i < pieces.size(); ++i)
        for (std::size_t j = i + 1; j < pieces.size();) {
            auto &a = pieces[i].curve;
            const auto &b = pieces[j].curve;
            const auto way = unit(a.along);
            const bool same = a.straight && b.straight && std::abs(cross(way, b.middle - a.middle)) <= 1e-7 &&
                              std::abs(cross(way, b.at(b.to) - a.middle)) <= 1e-7 &&
                              dot(a.along, b.along) * (pieces[i].forward == pieces[j].forward ? 1 : -1) > 0;
            const double size = length(a.along);
            double low = dot(b.at(b.from) - a.middle, way), high = dot(b.at(b.to) - a.middle, way);
            if (low > high)
                std::swap(low, high);
            if (!same || low >= size * a.to - 1e-7 || high <= size * a.from + 1e-7) {
                ++j;
                continue;
            }
            low = std::min(low / size, a.from);
            high = std::max(high / size, a.to);
            const auto one = trimmed(a, low, high);
            // It is the copy of the longer one, with the direction of that one.
            auto &keep = chain.links[pieces[i].link].curve, &other = chain.links[pieces[j].link].curve;
            if (length(other.along) > length(keep.along)) {
                pieces[i].link = pieces[j].link;
                pieces[i].forward = pieces[j].forward;
            }
            const bool turned = dot(one.along, chain.links[pieces[i].link].curve.along) < 0;
            pieces[i].curve = turned ? Curve{one.at(1), one.along * -1, {}, 0, 1, true} : one;
            pieces[i].first_kept = pieces[i].last_kept = false;
            pieces.erase(pieces.begin() + static_cast<std::ptrdiff_t>(j));
            j = i + 1;
        }
}

/** The copy at a distance to the left of the chain, in its order; nothing when it is not one outline or one open chain. */
std::optional<std::vector<Piece>> beside(const Chain &chain, double to_left) {
    const double size = std::abs(to_left);
    std::vector<Piece> raw;
    for (std::size_t i = 0; i < chain.links.size(); ++i) {
        const auto &link = chain.links[i];
        Piece piece{i, link.curve, link.forward};
        const double by = link.forward ? to_left : -to_left;
        if (link.curve.straight) {
            piece.curve.middle = link.curve.middle + left(unit(link.curve.along)) * by;
        } else {
            const double radius = length(link.curve.along) - by;
            if (radius <= NOTHING)
                continue;
            piece.curve.along = {radius, 0};
            piece.curve.across = {0, radius};
        }
        raw.push_back(piece);
    }
    if (raw.empty())
        return {};
    if (chain.links[0].curve.closed())
        return raw;
    // At a corner that opens, both go on until they meet.
    for (std::size_t i = 0; i + (chain.closed ? 0 : 1) < raw.size() && raw.size() > 1; ++i) {
        auto &a = raw[i], &b = raw[(i + 1) % raw.size()];
        if (length(a.end() - b.begin()) <= JOINED)
            continue;
        const auto corner = chain.links[a.link].end();
        const auto meet = meetings(whole(a.curve), whole(b.curve));
        const auto nearest = std::min_element(meet.begin(), meet.end(), [&](const Meeting &one, const Meeting &other) {
            return length(one.at - corner) < length(other.at - corner);
        });
        if (nearest != meet.end()) {
            a.reach(nearest->at, true);
            b.reach(nearest->at, false);
        }
    }
    merge(raw, chain);
    // Where they cross, only what stays at the distance is left.
    std::vector<Piece> kept;
    for (const auto &piece : raw) {
        std::vector<double> cuts{piece.curve.from, piece.curve.to};
        const auto cut_at = [&](const Curve &other) {
            for (const auto &meeting : meetings(piece.curve, other))
                if (meeting.a > piece.curve.from && meeting.a < piece.curve.to)
                    cuts.push_back(meeting.a);
        };
        for (const auto &other : raw)
            if (&other != &piece)
                cut_at(other.curve);
        for (const auto &link : chain.links)
            cut_at(link.curve);
        std::sort(cuts.begin(), cuts.end());
        std::optional<Piece> now;
        const double speed = length(piece.curve.towards(piece.curve.from));
        for (std::size_t i = 0; i + 1 < cuts.size(); ++i) {
            const double from = cuts[i], to = cuts[i + 1];
            if ((to - from) * speed <= NOTHING)
                continue;
            bool good = true;
            for (const double part : {0.02, 0.25, 0.5, 0.75, 0.98}) {
                const auto at = piece.curve.at(from + (to - from) * part);
                good = good && distance(chain, at) >= size - 1e-6 && (!chain.closed || inside(chain, at, size) == (to_left > 0));
            }
            if (good && now && (from - now->curve.to) * speed <= NOTHING) {
                now->curve.to = to;
            } else if (good) {
                if (now)
                    return {};
                now = piece;
                now->curve.from = from;
                now->curve.to = to;
            }
        }
        if (!now)
            continue;
        const auto same = [&](double a, double b) { return std::abs(a - b) * speed <= NOTHING; };
        now->first_kept = piece.first_kept && same(now->begin_t(), piece.begin_t());
        now->last_kept = piece.last_kept && same(now->end_t(), piece.end_t());
        kept.push_back(*now);
    }
    if (kept.empty())
        return {};
    // One after the other, around or from one end to the other.
    std::vector<Piece> ordered{kept.front()};
    kept.erase(kept.begin());
    const auto joins = [](Vec a, Vec b) { return length(a - b) <= 2 * NOTHING; };
    while (!kept.empty()) {
        const auto next = std::find_if(kept.begin(), kept.end(), [&](const Piece &one) { return joins(one.begin(), ordered.back().end()); });
        if (next != kept.end()) {
            ordered.push_back(*next);
            kept.erase(next);
            continue;
        }
        const auto before = std::find_if(kept.begin(), kept.end(), [&](const Piece &one) { return joins(one.end(), ordered.front().begin()); });
        if (before == kept.end())
            return {};
        const auto one = *before;
        kept.erase(before);
        ordered.insert(ordered.begin(), one);
    }
    if (joins(ordered.back().end(), ordered.front().begin()) != chain.closed || (chain.closed && ordered.size() < 2))
        return {};
    double around = 0, area = 0; // an outline whose sides lie on each other is none
    for (const auto &piece : ordered) {
        const auto corners = piece.curve.corners(piece.curve.from, piece.curve.to);
        for (std::size_t i = 0; i + 1 < corners.size(); ++i) {
            around += length(corners[i + 1] - corners[i]);
            area += cross(corners[i], corners[i + 1]) * (piece.forward ? 1 : -1) / 2;
        }
    }
    if (chain.closed && !(std::abs(area) > NOTHING * around))
        return {};
    return ordered;
}

/** Whether a piece is worth a join of its own there, or only stands beside the original's end because that goes on straight. */
bool smooth(const Chain &chain, const Piece &a, const Piece &b) {
    if (!a.last_kept || !b.first_kept)
        return false;
    const auto one = chain.links[a.link].way(true), other = chain.links[b.link].way(false);
    return length(chain.links[a.link].end() - chain.links[b.link].begin()) <= JOINED && std::abs(cross(one, other)) <= 1e-5 &&
           dot(one, other) > 0;
}

} // namespace

Edit offset(const Sketch &sketch, const Ask &ask) {
    const auto found = chain_of(sketch, ask.entities);
    if (const auto *why = std::get_if<std::string>(&found))
        return Refused{*why};
    const auto &chain = std::get<Chain>(found);
    double by = ask.size.value_or(0);
    if (!ask.size && !ask.points.empty()) {
        by = distance(chain, ask.points[0]);
        if (chain.closed && by > 1e-6 && inside(chain, ask.points[0], by))
            by = -by;
    }
    if (!(std::abs(by) > 1e-6))
        return Refused{"An offset needs a distance"};
    double side = chain.closed ? -1 : 1; // the inside is on the left, and more than 0 is outside
    if (!chain.closed && !ask.points.empty()) {
        double least = INFINITY;
        for (const auto &link : chain.links) {
            const double t = link.curve.nearest(ask.points[0]);
            const auto away = ask.points[0] - link.curve.at(t);
            const double turn = cross(link.curve.towards(t), away) * (link.forward ? 1 : -1);
            if (length(away) < least - 1e-9) {
                least = length(away);
                side = turn < 0 ? -1 : 1;
            }
        }
    }
    if (chain.links[0].curve.closed())
        side = -1;
    const double way = by > 0 ? 1 : -1;
    const auto pieces = beside(chain, by * side);
    if (!pieces) {
        const double most = largest(0, std::abs(by), [&](double size) { return size > 1e-6 && beside(chain, size * way * side); });
        if (!(most > 1e-3))
            return Refused{"No copy fits beside these"};
        return Refused{largest_text(most), most * way};
    }
    Edited out{sketch};
    out.size = by;
    auto &made = out.sketch;
    Constraint rule{{}, "offset", {}, by, {}, true};
    std::vector<bool> turned; // whether the copy comes first in its pair, which says on which side it is: see Constraint
    const auto pair = [&](bool turn, Ref original, Ref copy) {
        if (turn)
            std::swap(original, copy);
        rule.refs.push_back(std::move(original));
        rule.refs.push_back(std::move(copy));
    };
    for (const auto &piece : *pieces) {
        const auto &from = *chain.links[piece.link].entity;
        const auto &c = piece.curve;
        Entity copy{new_entity(made, from.kind), from.kind, {}, from.construction && !from.reference};
        const auto a = c.at(c.from), b = c.at(c.to);
        if (from.kind == Kind::line)
            copy.numbers = {a.x, a.y, b.x, b.y};
        else
            copy.numbers = {c.middle.x, c.middle.y, length(c.along), c.from, c.to};
        if (from.kind == Kind::circle)
            copy.numbers.resize(3);
        const auto &original = chain.links[piece.link].curve;
        const bool beyond = from.kind == Kind::line ? cross(original.along, c.at((c.from + c.to) / 2) - original.middle) > 0
                                                    : length(c.along) > length(original.along);
        turned.push_back(beyond != (by > 0));
        pair(turned.back(), {from.id, Spot::whole}, {copy.id, Spot::whole});
        out.entities.push_back(copy.id);
        made.entities.push_back(std::move(copy));
    }
    const auto count = pieces->size();
    const auto stand = [&](std::size_t i, bool at_end) { // the copy's end stays beside the original's
        const auto &link = chain.links[(*pieces)[i].link];
        const auto spot = at_end ? link.last() : link.first();
        pair(turned[i], {link.entity->id, spot}, {out.entities[i], spot});
    };
    std::vector<std::vector<Ref>> joints;
    if (!chain.closed && pieces->front().first_kept)
        stand(0, false);
    for (std::size_t i = 0; i + (chain.closed ? 0 : 1) < count && !chain.links[0].curve.closed(); ++i) {
        const auto j = (i + 1) % count;
        if (smooth(chain, (*pieces)[i], (*pieces)[j])) {
            stand(i, true);
            stand(j, false);
        } else {
            joints.push_back({{out.entities[i], chain.links[(*pieces)[i].link].last()}, {out.entities[j], chain.links[(*pieces)[j].link].first()}});
        }
    }
    if (!chain.closed && pieces->back().last_kept)
        stand(count - 1, true);
    for (auto &refs : joints)
        made.constraints.push_back({new_rule(made), "coincident", std::move(refs), {}, {}, true});
    rule.id = new_rule(made);
    made.constraints.push_back(std::move(rule));
    if (!settle(out, out.entities) || out.removed > 0)
        return Refused{"The rules of this sketch don't allow a copy at this distance"};
    return out;
}

} // namespace sketch
