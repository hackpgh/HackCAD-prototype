#include "core/sketch/outlines.h"

#include "core/sketch/curves.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <numbers>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace sketch {
namespace {

std::string key_of(const Ref &ref) { return ref.entity + "." + name_of(ref.spot); }

/** Looks for four edges in a square arrangement, with or without arcs between them. */
class Outlines {
  public:
    explicit Outlines(const Sketch &sketch) {
        Sets places;
        for (const auto &rule : sketch.constraints)
            if (rule.type == "coincident" && rule.driving && rule.refs.size() == 2)
                places.join(key_of(rule.refs[0]), key_of(rule.refs[1]));
        for (const auto &entity : sketch.entities)
            if (!entity.overlay && !entity.copied && (entity.kind == Kind::line || entity.kind == Kind::arc))
                for (const bool at_end : {false, true}) {
                    auto &place = at_[{&entity, at_end}] = places.root(key_of({entity.id, at_end ? Spot::end : Spot::start}));
                    ends_[place].push_back({&entity, at_end});
                }
    }

    /** The outline of a rectangle that begins with a line; empty when there is none. */
    std::vector<Step> from(const Entity &line) {
        walk_ = {{&line, false}};
        return go_on(0, 1) ? walk_ : std::vector<Step>{};
    }

  private:
    static Vec way(const Step &step) {
        const auto &n = step.entity->numbers;
        const Vec along{n[2] - n[0], n[3] - n[1]};
        return unit(step.turned ? along * -1 : along);
    }

    /** Goes on from the last step; `sense` is the side on which the corners turn, 0 before the first one. */
    bool go_on(int sense, int lines) {
        const auto last = walk_.back();
        const auto place = at_.at({last.entity, !last.turned});
        if (lines == 4 && place == at_.at({walk_.front().entity, false}))
            return turns(walk_[last_line()], walk_.front()) == sense;
        for (const auto &next : ends_.at(place)) {
            if (next.entity == last.entity || next.entity->construction != walk_.front().entity->construction ||
                std::any_of(walk_.begin(), walk_.end(), [&](const Step &one) { return one.entity == next.entity; }))
                continue;
            const bool round = next.entity->kind == Kind::arc;
            if (round && last.entity->kind == Kind::arc)
                continue;
            walk_.push_back(next);
            if (round) {
                if (go_on(sense, lines))
                    return true;
            } else if (lines < 4) {
                const int turn = turns(walk_[last_line(1)], next);
                if (turn != 0 && (sense == 0 || turn == sense) && go_on(turn, lines + 1))
                    return true;
            }
            walk_.pop_back();
        }
        return false;
    }

    std::size_t last_line(std::size_t before = 0) const {
        auto i = walk_.size() - 1 - before;
        while (walk_[i].entity->kind == Kind::arc)
            --i;
        return i;
    }

    /** 1 or -1 for a corner that is about square, by its side; 0 for any other. */
    static int turns(const Step &a, const Step &b) {
        const double side = cross(way(a), way(b));
        return std::abs(side) < std::cos(15 * std::numbers::pi / 180) ? 0 : side > 0 ? 1 : -1;
    }

    std::map<std::pair<const Entity *, bool>, std::string> at_;
    std::map<std::string, std::vector<Step>> ends_;
    std::vector<Step> walk_;
};

Vec middle_of(const Entity &line) { return {(line.numbers[0] + line.numbers[2]) / 2, (line.numbers[1] + line.numbers[3]) / 2}; }

} // namespace

std::string Sets::root(const std::string &one) const {
    auto at = one;
    for (auto up = above_.find(at); up != above_.end(); up = above_.find(at))
        at = up->second;
    return at;
}

void Sets::join(const std::string &a, const std::string &b) {
    const auto from = root(a), to = root(b);
    if (from != to)
        above_[from] = to;
}

std::vector<Rectangle> rectangles(const Sketch &sketch) {
    Outlines outlines(sketch);
    std::vector<Rectangle> all;
    std::set<const Entity *> taken;
    for (const auto &line : sketch.entities) {
        if (line.kind != Kind::line || line.overlay || line.copied || taken.count(&line))
            continue;
        auto outline = outlines.from(line);
        if (outline.empty())
            continue;
        std::vector<const Entity *> edges;
        for (const auto &step : outline)
            if (step.entity->kind == Kind::line)
                edges.push_back(step.entity);
        if (std::any_of(edges.begin(), edges.end(), [&](const Entity *edge) { return taken.count(edge) > 0; }))
            continue;
        // The top is the edge whose middle is highest, of two at the same height the one that comes first.
        std::size_t top = 0;
        for (std::size_t i = 1; i < 4; ++i)
            if (middle_of(*edges[i]).y > middle_of(*edges[top]).y + 1e-6)
                top = i;
        const auto *one = edges[(top + 1) % 4], *other = edges[(top + 3) % 4];
        const bool left_first = middle_of(*one).x < middle_of(*other).x;
        for (const auto &step : outline)
            taken.insert(step.entity);
        all.push_back({std::move(outline), edges[top], edges[(top + 2) % 4], left_first ? one : other, left_first ? other : one});
    }
    return all;
}

} // namespace sketch
