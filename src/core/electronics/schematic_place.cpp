#include "core/electronics/schematic_place.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <functional>
#include <limits>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics::schematic {
namespace {

constexpr int GAP = 5 * STEP;           ///< Between two areas: room for lines side by side.
constexpr int LINK = 8;                 ///< A step of a line counts as this many steps of a larger sheet.
constexpr int BEND = 3, BEHIND = 6;     ///< In steps of a line: one that is not straight, and one that must go round a part.
constexpr int WRONG_WAY = 6;            ///< For a ground pin that points to the side and not down, or a supply pin that does and not up,
constexpr int NO_ROOM = 18;             ///< one without the room for its sign there, which gets a flag,
constexpr int OPPOSITE = 24;            ///< and one that points the other way.
constexpr int UPRIGHT = 4;              ///< For a part that stands without a reason.
constexpr int ROW_WIDTH = 12000;        ///< Of the rows of parts after MOST_ARRANGED.

/** An end that a part should come near to. */
struct Target {
    At at;
    Way way = Way::right;
};

/** The ends on the net of one pin of the new part. */
struct Pull {
    std::size_t pin = 0;
    std::vector<Target> targets;
};

struct Span {
    int from = 0, to = 0;
};

int behind(At from, Way way, At to) {
    const auto out = along(way);
    const int ahead = ((to.x - from.x) * out.x + (to.y - from.y) * out.y) / STEP;
    return ahead < 0 ? BEHIND - 2 * ahead : 0;
}

int cost_of(At from, Way way, const Target &target) {
    const int dx = std::abs(target.at.x - from.x) / STEP, dy = std::abs(target.at.y - from.y) / STEP;
    return dx + dy + (dx != 0 && dy != 0 ? BEND : 0) + behind(from, way, target.at) + behind(target.at, target.way, from);
}

/** How badly the pins on supply and ground of a shape point. */
int turned_wrong(const Shape &shape, const std::vector<std::string> &roles) {
    int cost = 0;
    bool any = false;
    for (std::size_t i = 0; i < shape.pins.size(); ++i) {
        const bool ground = roles[i] == "ground", supply = roles[i] == "supply";
        if (!ground && !supply)
            continue;
        any = true;
        const auto right_way = ground ? Way::down : Way::up;
        const auto way = shape.pins[i].way;
        cost += way == right_way ? 0 : !is_level(way) ? OPPOSITE : shape.pins[i].bent ? WRONG_WAY : NO_ROOM;
    }
    return any ? cost : shape.turn % 2 == 1 ? UPRIGHT : 0;
}

class Placer {
  public:
    Placer(const Wanted &wanted, const std::function<bool()> &stop) : m_wanted(wanted), m_stop(stop) {}

    std::vector<Shape> all() {
        const auto count = m_wanted.shapes.size();
        m_done.resize(count);
        m_there.assign(count, false);
        for (std::size_t part = 0; part < count; ++part)
            if (const auto &kept = m_wanted.kept[part])
                put_where_kept(part, *kept);
        std::vector<std::size_t> order{m_wanted.controller};
        order.insert(order.end(), m_wanted.order.begin(), m_wanted.order.end());
        for (const auto part : order) {
            if (part == NO_PART || m_there[part])
                continue;
            if (m_stop && m_stop())
                return {};
            if (part < MOST_ARRANGED)
                arrange(part);
        }
        for (auto part = MOST_ARRANGED; part < count; ++part)
            put_in_row(part);
        return std::move(m_done);
    }

  private:
    /** Twice as wide as from the controller to the far edge, so that it stays in the middle; else just as wide as the box. */
    [[nodiscard]] int size_of(const Box &box) const {
        int wide = box.right - box.left;
        if (m_wanted.controller != NO_PART && m_there[m_wanted.controller]) {
            const auto &body = m_done[m_wanted.controller].body;
            const int middle = (body.left + body.right) / 2;
            wide = 2 * std::max(middle - box.left, box.right - middle);
        }
        return std::max(2 * wide, 3 * (box.bottom - box.top)) / STEP;
    }

    void put(std::size_t part, const Shape &shape, At at) {
        auto one = shape;
        one.at = at;
        one.body = moved(one.body, at);
        one.area = moved(one.area, at);
        for (auto &pin : one.pins)
            pin.at = moved(pin.at, at);
        for (auto &stroke : one.strokes)
            move(stroke, at);
        for (auto &text : one.texts)
            text.box = moved(text.box, at);
        m_bounds = m_count == 0 ? one.area : around(m_bounds, one.area);
        m_done[part] = std::move(one);
        m_there[part] = true;
        ++m_count;
    }

    /** Where a member put it; further down when a part there takes more room than it did, as one with a longer name. */
    void put_where_kept(std::size_t part, const Kept &kept) {
        const auto &shapes = m_wanted.shapes[part];
        const auto found = std::ranges::find(shapes, kept.turn, &Shape::turn);
        const auto &shape = found == shapes.end() ? shapes.front() : *found;
        At at = kept.at;
        const auto taken = [&] {
            for (std::size_t other = 0; other < part; ++other)
                if (m_there[other] && too_close(m_done[other].area, moved(shape.area, at)))
                    return true;
            return false;
        };
        while (taken())
            at.y += STEP;
        put(part, shape, at);
    }

    void put_in_row(std::size_t part) {
        const auto &shape = m_wanted.shapes[part].front();
        if (!m_row || m_row->x + shape.area.right - shape.area.left > m_bounds.left + std::max(ROW_WIDTH, m_first_width)) {
            if (!m_row)
                m_first_width = m_bounds.right - m_bounds.left;
            m_row = At{m_bounds.left, m_bounds.bottom + GAP};
        }
        const At at{m_row->x - shape.area.left, m_row->y - shape.area.top};
        m_row->x += shape.area.right - shape.area.left + GAP;
        put(part, shape, at);
    }

    std::vector<Pull> pulls_on(std::size_t part) const {
        std::vector<Pull> pulls;
        const auto &nets = m_wanted.net[part];
        for (std::size_t pin = 0; pin < nets.size(); ++pin) {
            if (nets[pin] == NO_NET)
                continue;
            Pull pull{.pin = pin, .targets = {}};
            for (const auto &other : m_wanted.pins[nets[pin]])
                if (m_there[other.part]) {
                    const auto &there = m_done[other.part];
                    pull.targets.push_back({exit_of(there.area, there.pins[other.pin]), there.pins[other.pin].way});
                }
            // Counted among the earlier parts alone: a pin that is added must not move them.
            if (!pull.targets.empty() && pull.targets.size() < MOST_LINE_PINS)
                pulls.push_back(std::move(pull));
        }
        return pulls;
    }

    /** The heights at which the part can touch another, stand in line with one, or have a straight line. */
    std::set<int> rows_for(const Shape &shape, const std::vector<Pull> &pulls) const {
        std::set<int> rows;
        for (std::size_t part = 0; part < m_done.size(); ++part) {
            if (!m_there[part])
                continue;
            const auto &one = m_done[part];
            rows.insert(one.area.bottom + GAP - shape.area.top);
            rows.insert(one.area.top - GAP - shape.area.bottom);
            rows.insert(one.area.top - shape.area.top);
        }
        for (const auto &pull : pulls)
            for (const auto &target : pull.targets)
                rows.insert(target.at.y - exit_of(shape.area, shape.pins[pull.pin]).y);
        return rows;
    }

    /** The places across at one height that are free: next to other parts, and those with a straight line. */
    std::vector<int> free_in_row(const Shape &shape, int side, const std::vector<Pull> &pulls, int y) const {
        std::vector<Span> taken;
        for (std::size_t part = 0; part < m_done.size(); ++part)
            if (const auto &one = m_done[part]; m_there[part] && shape.area.top + y < one.area.bottom + GAP && one.area.top - GAP < shape.area.bottom + y)
                taken.push_back({one.area.left - GAP - shape.area.right, one.area.right + GAP - shape.area.left});
        std::set<int> wanted{m_bounds.left - shape.area.left};
        for (const auto &one : taken)
            wanted.insert({one.from, one.to});
        int least = std::numeric_limits<int>::min(), most = std::numeric_limits<int>::max();
        if (side != 0 && m_wanted.controller != NO_PART && m_there[m_wanted.controller]) {
            const auto &middle = m_done[m_wanted.controller].area;
            int &limit = side < 0 ? most : least;
            limit = side < 0 ? middle.left - GAP - shape.area.right : middle.right + GAP - shape.area.left;
            wanted.insert(limit);
        }
        for (const auto &pull : pulls)
            for (const auto &target : pull.targets)
                wanted.insert(target.at.x - exit_of(shape.area, shape.pins[pull.pin]).x);
        std::vector<int> free;
        for (const int x : wanted)
            if (least <= x && x <= most && std::ranges::none_of(taken, [&](const Span &one) { return one.from < x && x < one.to; }))
                free.push_back(x);
        return free;
    }

    void arrange(std::size_t part) {
        const auto &shapes = m_wanted.shapes[part];
        if (m_count == 0) {
            const auto best = std::ranges::min_element(shapes, {}, [&](const Shape &shape) { return turned_wrong(shape, m_wanted.roles[part]); });
            put(part, *best, {});
            return;
        }
        const auto pulls = pulls_on(part);
        const Shape *best = nullptr;
        At best_at;
        int least = std::numeric_limits<int>::max();
        const int size = size_of(m_bounds);
        for (const auto &shape : shapes) {
            const int fixed = LINK * turned_wrong(shape, m_wanted.roles[part]);
            // The least that a row can cost comes first, so that most rows need no look.
            std::vector<std::pair<int, int>> rows;
            for (const int y : rows_for(shape, pulls)) {
                int cost = fixed + size_of(around(m_bounds, {m_bounds.left, shape.area.top + y, m_bounds.right, shape.area.bottom + y})) - size;
                for (const auto &pull : pulls) {
                    const int from = exit_of(shape.area, shape.pins[pull.pin]).y + y;
                    int away = std::numeric_limits<int>::max();
                    for (const auto &target : pull.targets)
                        away = std::min(away, std::abs(target.at.y - from) / STEP);
                    cost += LINK * away;
                }
                rows.emplace_back(cost, y);
            }
            std::ranges::sort(rows);
            for (const auto &[at_least, y] : rows) {
                if (at_least >= least)
                    break;
                for (const int x : free_in_row(shape, m_wanted.side[part], pulls, y)) {
                    int cost = fixed + size_of(around(m_bounds, moved(shape.area, {x, y}))) - size;
                    for (const auto &pull : pulls) {
                        const auto &pin = shape.pins[pull.pin];
                        const auto from = moved(exit_of(shape.area, pin), {x, y});
                        int away = std::numeric_limits<int>::max();
                        for (const auto &target : pull.targets)
                            away = std::min(away, cost_of(from, pin.way, target));
                        cost += LINK * away;
                    }
                    if (cost < least) {
                        least = cost;
                        best = &shape;
                        best_at = {x, y};
                    }
                }
            }
        }
        put(part, *best, best_at); // there is one always: beside all others
    }

    const Wanted &m_wanted;
    const std::function<bool()> &m_stop;
    std::vector<Shape> m_done; ///< By part,
    std::vector<bool> m_there; ///< of those that have their places.
    std::size_t m_count = 0;
    Box m_bounds;
    std::optional<At> m_row;
    int m_first_width = 0;
};

} // namespace

At exit_of(const Box &area, const DrawnPin &pin) {
    switch (pin.way) {
    case Way::right:
        return {area.right + STEP, pin.at.y};
    case Way::left:
        return {area.left - STEP, pin.at.y};
    case Way::up:
        return {pin.at.x, area.top - STEP};
    case Way::down:
        break;
    }
    return {pin.at.x, area.bottom + STEP};
}

std::vector<Shape> place(const Wanted &wanted, const std::function<bool()> &stop) { return Placer(wanted, stop).all(); }

} // namespace core::electronics::schematic
