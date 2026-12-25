#include "core/drawing/lines.h"

#include "core/drawing/ring.h"
#include "core/kernel/splits.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <deque>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <numbers>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

using Form = kernel::Shadow::Form;

/** Lengths and angles closer than this are the same (mm of the model, radians). */
constexpr double SAME = 1e-6;
/** Pieces shorter than this are left out (mm of the model). */
constexpr double SHORT = 1e-4;
/** How many views are kept. */
constexpr std::size_t KEPT = 512;
constexpr double WHOLE_TURN = 2 * std::numbers::pi;

kernel::Vec3 scaled(const kernel::Vec3 &v, double by) { return {v.x * by, v.y * by, v.z * by}; }

double dot(const kernel::Vec3 &a, const kernel::Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

kernel::Vec3 cross(const kernel::Vec3 &a, const kernel::Vec3 &b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

kernel::Vec3 unit(const kernel::Vec3 &v) { return scaled(v, 1 / std::sqrt(dot(v, v))); }

/**
 * A straight piece on its line: the direction (pointing right, or up when upright), how far the line is from the origin across
 * it, and where the piece starts and ends along it.
 */
struct OnLine {
    kernel::Point2 along;
    double offset = 0;
    double from = 0, to = 0;
};

OnLine on_line(const std::vector<double> &n) {
    double dx = n[2] - n[0], dy = n[3] - n[1];
    const double length = std::hypot(dx, dy);
    dx /= length;
    dy /= length;
    if (dx < -SAME || (std::abs(dx) <= SAME && dy < 0)) {
        dx = -dx;
        dy = -dy;
    }
    const double a = n[0] * dx + n[1] * dy, b = n[2] * dx + n[3] * dy;
    return {.along = {dx, dy}, .offset = n[1] * dx - n[0] * dy, .from = std::min(a, b), .to = std::max(a, b)};
}

bool same_line(const OnLine &a, const OnLine &b) {
    return std::abs(a.along.x - b.along.x) <= SAME && std::abs(a.along.y - b.along.y) <= SAME &&
           std::abs(a.offset - b.offset) <= SAME;
}

using Span = std::pair<double, double>;

/** Spans that overlap or touch joined into one. */
std::vector<Span> joined(std::vector<Span> spans) {
    std::sort(spans.begin(), spans.end());
    std::vector<Span> result;
    for (const auto &span : spans)
        if (!result.empty() && span.first <= result.back().second + SAME)
            result.back().second = std::max(result.back().second, span.second);
        else
            result.push_back(span);
    return result;
}

/** What is left of spans where others (joined, in order) are not. */
std::vector<Span> without(const std::vector<Span> &spans, const std::vector<Span> &covered) {
    std::vector<Span> result;
    for (auto span : spans) {
        for (const auto &cover : covered) {
            if (cover.second <= span.first + SAME || cover.first >= span.second - SAME)
                continue;
            if (cover.first > span.first + SHORT)
                result.emplace_back(span.first, cover.first);
            span.first = std::max(span.first, cover.second);
            if (span.first >= span.second - SHORT)
                break;
        }
        if (span.second - span.first > SHORT)
            result.push_back(span);
    }
    return result;
}

kernel::Shadow line_on(const OnLine &line, const Span &span) {
    const kernel::Point2 base{-line.along.y * line.offset, line.along.x * line.offset};
    return {.form = Form::line,
            .numbers = {base.x + line.along.x * span.first, base.y + line.along.y * span.first,
                        base.x + line.along.x * span.second, base.y + line.along.y * span.second},
            .closed = false,
            .hole = false};
}

/** The straight edges, joined, and hidden ones left out under visible ones. */
void tidy_lines(const std::vector<kernel::SeenEdge> &edges, std::vector<Mark> &to) {
    struct Group {
        OnLine line;
        std::vector<Span> visible, hidden;
    };
    std::vector<Group> groups;
    for (const auto &edge : edges) {
        const auto &n = edge.shape.numbers;
        if (edge.shape.form != Form::line || n.size() != 4 || std::hypot(n[2] - n[0], n[3] - n[1]) <= SHORT)
            continue;
        const auto line = on_line(n);
        auto found = std::find_if(groups.begin(), groups.end(), [&](const Group &group) { return same_line(group.line, line); });
        if (found == groups.end()) {
            groups.push_back({.line = line, .visible = {}, .hidden = {}});
            found = std::prev(groups.end());
        }
        (edge.hidden ? found->hidden : found->visible).emplace_back(line.from, line.to);
    }
    for (const auto &group : groups) {
        const auto visible = joined(group.visible);
        for (const auto &span : visible)
            to.push_back({.hidden = false, .shape = line_on(group.line, span)});
        for (const auto &span : without(joined(group.hidden), visible))
            to.push_back({.hidden = true, .shape = line_on(group.line, span)});
    }
}

double turn(double angle) {
    angle = std::fmod(angle, WHOLE_TURN);
    return angle < 0 ? angle + WHOLE_TURN : angle;
}

/** Whether two angles are the same, also a whole turn apart. */
bool same_angle(double a, double b) {
    const double apart = turn(a - b);
    return apart <= SAME || apart >= WHOLE_TURN - SAME;
}

/** A round edge: its circle, and the part of it from `from` counter-clockwise to `to` (the whole circle when `whole`). */
struct Round {
    double x = 0, y = 0, radius = 0;
    double from = 0, to = 0;
    bool whole = false;
};

bool same_circle(const Round &a, const Round &b) {
    return std::abs(a.x - b.x) <= SAME && std::abs(a.y - b.y) <= SAME && std::abs(a.radius - b.radius) <= SAME;
}

/** Arcs of one circle joined where one starts at the end of another; a circle when they go all round. */
std::vector<Round> joined_rounds(std::vector<Round> rounds) {
    bool again = true;
    while (again) {
        again = false;
        for (std::size_t i = 0; i < rounds.size() && !again; ++i)
            for (std::size_t j = 0; j < rounds.size() && !again; ++j) {
                if (i == j || rounds[i].whole || rounds[j].whole || !same_angle(rounds[j].from, rounds[i].to))
                    continue;
                rounds[i].to = rounds[j].to;
                rounds[i].whole = same_angle(rounds[i].to, rounds[i].from);
                rounds.erase(rounds.begin() + static_cast<std::ptrdiff_t>(j));
                again = true;
            }
    }
    return rounds;
}

/** Whether an arc lies on another of the same circle. */
bool covers(const Round &over, const Round &under) {
    if (over.whole)
        return true;
    if (under.whole)
        return false;
    const double span = turn(over.to - over.from);
    return turn(under.from - over.from) <= span + SAME && turn(under.to - over.from) <= span + SAME;
}

kernel::Shadow round_shadow(const Round &round) {
    if (round.whole)
        return {.form = Form::circle, .numbers = {round.x, round.y, round.radius}, .closed = false, .hole = false};
    return {.form = Form::arc, .numbers = {round.x, round.y, round.radius, round.from, round.to}, .closed = false, .hole = false};
}

/** Rounds that no other one of them, or of `over`, lies on. */
std::vector<Round> uncovered(const std::vector<Round> &rounds, const std::vector<Round> &over) {
    std::vector<Round> result;
    const auto on = [](const std::vector<Round> &list, const Round &round) {
        return std::any_of(list.begin(), list.end(), [&](const Round &other) { return covers(other, round); });
    };
    for (const auto &round : rounds)
        if (!on(over, round) && !on(result, round))
            result.push_back(round);
    return result;
}

/** The circles and arcs, joined, each once, and hidden ones left out under visible ones. */
void tidy_rounds(const std::vector<kernel::SeenEdge> &edges, std::vector<Mark> &to) {
    struct Group {
        Round circle;
        std::vector<Round> visible, hidden;
    };
    std::vector<Group> groups;
    for (const auto &edge : edges) {
        const auto &n = edge.shape.numbers;
        Round round;
        if (edge.shape.form == Form::circle && n.size() == 3)
            round = {.x = n[0], .y = n[1], .radius = n[2], .from = 0, .to = 0, .whole = true};
        else if (edge.shape.form == Form::arc && n.size() == 5)
            round = {.x = n[0], .y = n[1], .radius = n[2], .from = turn(n[3]), .to = turn(n[4]), .whole = false};
        else
            continue;
        auto found =
            std::find_if(groups.begin(), groups.end(), [&](const Group &group) { return same_circle(group.circle, round); });
        if (found == groups.end()) {
            groups.push_back({.circle = round, .visible = {}, .hidden = {}});
            found = std::prev(groups.end());
        }
        (edge.hidden ? found->hidden : found->visible).push_back(round);
    }
    for (const auto &group : groups) {
        const auto visible = uncovered(joined_rounds(group.visible), {});
        for (const auto &round : visible)
            to.push_back({.hidden = false, .shape = round_shadow(round)});
        for (const auto &round : uncovered(joined_rounds(group.hidden), visible))
            to.push_back({.hidden = true, .shape = round_shadow(round)});
    }
}

bool same_numbers(const kernel::Shadow &a, const kernel::Shadow &b) {
    if (a.form != b.form || a.numbers.size() != b.numbers.size())
        return false;
    for (std::size_t i = 0; i < a.numbers.size(); ++i)
        if (std::abs(a.numbers[i] - b.numbers[i]) > SAME)
            return false;
    return true;
}

struct Kept {
    std::mutex lock;
    std::map<std::string, std::shared_ptr<const ViewLines>, std::less<>> lines;
    std::deque<std::string> order;
};

Kept &kept() {
    static Kept one;
    return one;
}

std::atomic<std::size_t> &computed() {
    static std::atomic<std::size_t> count{0};
    return count;
}

/** The text a key is kept by; nothing when a body has no key, and the lines are then not kept. */
std::optional<std::string> text_of_key(const LinesKey &key) {
    std::string text = key.kind + (key.hidden ? "|h" : "|-") + (key.smooth ? "s" : "-");
    std::ostringstream numbers; // every digit, so that two planes are the same only when they are
    numbers.precision(17);
    const auto add = [&](std::initializer_list<double> list) {
        for (const double one : list)
            numbers << ' ' << one;
    };
    if (const auto &look = key.special.look)
        add({look->direction.x, look->direction.y, look->direction.z, look->right.x, look->right.y, look->right.z});
    if (const auto &cut = key.special.cut) {
        numbers << " cut";
        add({cut->origin.x, cut->origin.y, cut->origin.z});
        for (const bool whole : key.special.whole)
            numbers << (whole ? 'w' : 'c');
    }
    if (const auto &ring = key.special.ring) {
        numbers << " ring";
        add({ring->centre.x, ring->centre.y, ring->radius});
    }
    text += numbers.str();
    for (const auto &body : key.bodies) {
        if (body.empty())
            return {};
        text += "|" + body;
    }
    return text;
}

void keep(const std::string &text, const std::shared_ptr<const ViewLines> &lines) {
    const std::scoped_lock hold(kept().lock);
    if (!kept().lines.emplace(text, lines).second)
        return;
    kept().order.push_back(text);
    if (kept().order.size() > KEPT) {
        kept().lines.erase(kept().order.front());
        kept().order.pop_front();
    }
}

/** The bodies with what is before the plane taken away, and where the plane cuts them. */
kernel::Result<std::pair<std::vector<kernel::Shape>, std::vector<CutFace>>> cut_open(const std::vector<kernel::Shape> &shapes,
                                                                                     const Special &special, const kernel::Look &look) {
    std::pair<std::vector<kernel::Shape>, std::vector<CutFace>> result;
    const auto origin = seen_at(look, special.cut->origin);
    for (std::size_t i = 0; i < shapes.size(); ++i) {
        if (i < special.whole.size() && special.whole[i]) {
            result.first.push_back(shapes[i]);
            continue;
        }
        const auto rest = kernel::behind(shapes[i], *special.cut);
        if (!rest)
            return rest.failure();
        if (*rest)
            result.first.push_back(**rest);
        const auto loops = kernel::section(shapes[i], *special.cut);
        if (!loops)
            return loops.failure();
        CutFace face{.body = i, .loops = {}};
        for (const auto &loop : *loops) {
            auto points = loop.points;
            for (auto &point : points)
                point = {point.x + origin.x, point.y + origin.y};
            face.loops.push_back(std::move(points));
        }
        if (!face.loops.empty())
            result.second.push_back(std::move(face));
    }
    return result;
}

/** The lines of a view that nothing was kept of. */
kernel::Result<std::shared_ptr<const ViewLines>> made_lines(const std::vector<kernel::Shape> &shapes, const LinesKey &key) {
    const auto look = key.special.look ? key.special.look : look_of(key.kind);
    if (!look)
        return kernel::Failure{kernel::Error::bad_input, "There is no view called " + key.kind + "."};
    auto lines = std::make_shared<ViewLines>();
    std::vector<kernel::Shape> left;
    if (key.special.cut) {
        auto open = cut_open(shapes, key.special, *look);
        if (!open)
            return open.failure();
        left = std::move(open->first);
        lines->cuts = std::move(open->second);
    }
    const auto seen = kernel::hidden_lines(key.special.cut ? left : shapes, *look, key.smooth);
    ++computed();
    if (!seen)
        return seen.failure();
    lines->marks = tidied(seen->edges);
    if (!key.hidden)
        std::erase_if(lines->marks, [](const Mark &mark) { return mark.hidden; });
    lines->axes = seen->axes;
    return std::shared_ptr<const ViewLines>(std::move(lines));
}

} // namespace

std::optional<kernel::Look> look_of(std::string_view kind) {
    if (kind == "front")
        return kernel::Look{.direction = {0, 1, 0}, .right = {1, 0, 0}};
    if (kind == "top")
        return kernel::Look{.direction = {0, 0, -1}, .right = {1, 0, 0}};
    if (kind == "right")
        return kernel::Look{.direction = {-1, 0, 0}, .right = {0, 1, 0}};
    if (kind == "bottom")
        return kernel::Look{.direction = {0, 0, 1}, .right = {1, 0, 0}};
    if (kind == "iso")
        return kernel::Look{.direction = unit({-1, 1, -1}), .right = unit({1, 1, 0})};
    return std::nullopt;
}

kernel::Point2 seen_at(const kernel::Look &look, const kernel::Vec3 &point) {
    const auto up = unit(cross(scaled(look.direction, -1), look.right));
    return {dot(point, look.right), dot(point, up)};
}

std::pair<kernel::Point2, kernel::Point2> seen_box(const kernel::Look &look, const kernel::Vec3 &low, const kernel::Vec3 &high) {
    kernel::Point2 least{1e300, 1e300}, most{-1e300, -1e300};
    for (int corner = 0; corner < 8; ++corner) {
        const kernel::Vec3 point{(corner & 1) ? high.x : low.x, (corner & 2) ? high.y : low.y, (corner & 4) ? high.z : low.z};
        const auto seen = seen_at(look, point);
        least = {std::min(least.x, seen.x), std::min(least.y, seen.y)};
        most = {std::max(most.x, seen.x), std::max(most.y, seen.y)};
    }
    return {least, most};
}

std::vector<Mark> tidied(const std::vector<kernel::SeenEdge> &edges) {
    std::vector<Mark> marks;
    tidy_lines(edges, marks);
    tidy_rounds(edges, marks);
    for (const auto &edge : edges) {
        const auto form = edge.shape.form;
        if (form == Form::line || form == Form::circle || form == Form::arc || form == Form::point)
            continue;
        const bool known = std::any_of(marks.begin(), marks.end(), [&](const Mark &mark) {
            return (mark.hidden == edge.hidden || !mark.hidden) && same_numbers(mark.shape, edge.shape);
        });
        if (!known)
            marks.push_back({.hidden = edge.hidden, .shape = edge.shape});
    }
    return marks;
}

kernel::Result<std::shared_ptr<const ViewLines>> lines_of(const std::vector<kernel::Shape> &shapes, const LinesKey &key) {
    const auto text = text_of_key(key);
    if (text) {
        const std::scoped_lock hold(kept().lock);
        if (const auto found = kept().lines.find(*text); found != kept().lines.end())
            return found->second;
    }
    std::shared_ptr<const ViewLines> made;
    if (key.special.ring) { // a detail is cut out of the lines of its view, which are kept too
        auto whole = key;
        whole.special.ring.reset();
        const auto lines = lines_of(shapes, whole);
        if (!lines)
            return lines.failure();
        made = std::make_shared<const ViewLines>(within(**lines, *key.special.ring));
    } else {
        auto lines = made_lines(shapes, key);
        if (!lines)
            return lines.failure();
        made = std::move(*lines);
    }
    if (text)
        keep(*text, made);
    return made;
}

std::size_t computed_views() { return computed(); }

double sweep_of(const kernel::Shadow &arc) {
    const double sweep = std::fmod(arc.numbers[4] - arc.numbers[3], 2 * std::numbers::pi);
    return sweep > 1e-9 ? sweep : sweep + 2 * std::numbers::pi;
}

} // namespace core::drawing
