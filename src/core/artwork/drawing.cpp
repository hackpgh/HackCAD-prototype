#include "core/artwork/drawing.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::artwork {

using kernel::Curve;
using kernel::Outline;
using kernel::Point2;

namespace {

double apart(const Point2 &a, const Point2 &b) { return std::hypot(a.x - b.x, a.y - b.y); }

/** Moves the end of a piece a little, so that it lies exactly on that of another. */
void put_end(Curve &curve, const Point2 &to) {
    if (auto *line = std::get_if<kernel::Line>(&curve))
        line->to = to;
    else if (auto *arc = std::get_if<kernel::Arc>(&curve))
        arc->to = to;
    else if (auto *free = std::get_if<kernel::Bezier>(&curve))
        free->poles[3] = to;
}

bool is_circle(const Outline &line) { return line.size() == 1 && std::holds_alternative<kernel::Circle>(line[0]); }

/** A piece as whole numbers, the same whichever way it runs, to find lines that are drawn twice. */
std::array<std::int64_t, 6> key_of(const Curve &curve) {
    const auto whole = [](double value) { return static_cast<std::int64_t>(std::llround(std::clamp(value / SAME_POINT, -4e18, 4e18))); };
    auto from = start_of(curve), to = end_of(curve);
    const auto middle = point_on(curve, 0.5);
    if (from.x > to.x || (from.x == to.x && from.y > to.y))
        std::swap(from, to);
    return {whole(from.x), whole(from.y), whole(to.x), whole(to.y), whole(middle.x), whole(middle.y)};
}

/** The ends of lines, found by where they are. */
class Ends {
  public:
    explicit Ends(double cell) : cell_(cell) {}
    void add(const Point2 &at, std::size_t line) { cells_.emplace(cell_of(at), line); }
    void remove(const Point2 &at, std::size_t line) {
        const auto [from, to] = cells_.equal_range(cell_of(at));
        for (auto one = from; one != to; ++one)
            if (one->second == line) {
                cells_.erase(one);
                return;
            }
    }
    template <typename Take> void around(const Point2 &at, Take take) const {
        const auto [x, y] = cell_of(at);
        for (const std::int64_t dx : {-1, 0, 1})
            for (const std::int64_t dy : {-1, 0, 1}) {
                const auto [from, to] = cells_.equal_range({x + dx, y + dy});
                for (auto one = from; one != to; ++one)
                    take(one->second);
            }
    }

  private:
    using Cell = std::pair<std::int64_t, std::int64_t>;
    [[nodiscard]] Cell cell_of(const Point2 &at) const {
        const auto part = [&](double value) { return static_cast<std::int64_t>(std::floor(std::clamp(value / cell_, -4e18, 4e18))); };
        return {part(at.x), part(at.y)};
    }
    double cell_;
    std::multimap<Cell, std::size_t> cells_;
};

/** Whether every number of an outline is one that can be kept. Its box alone does not tell: it leaves out what is not a number. */
bool all_numbers(const Outline &outline) {
    const auto usable = [](const Point2 &point) { return std::abs(point.x) < 1e6 && std::abs(point.y) < 1e6; }; // false for what is not a number
    const auto all_usable = [&](const Curve &curve) {
        if (const auto *arc = std::get_if<kernel::Arc>(&curve))
            return usable(arc->through);
        if (const auto *circle = std::get_if<kernel::Circle>(&curve))
            return usable(circle->centre) && circle->radius < 1e6;
        if (const auto *free = std::get_if<kernel::Bezier>(&curve))
            return std::ranges::all_of(free->poles, usable) && std::ranges::all_of(free->weights, [](double weight) { return weight > 0 && std::isfinite(weight); }) &&
                   usable(point_on(curve, 0.5));
        return true;
    };
    return std::ranges::all_of(outline, [&](const Curve &curve) {
        const auto box = box_of(curve);
        return usable(start_of(curve)) && usable(end_of(curve)) && all_usable(curve) && usable(box.low) && usable(box.high);
    });
}

} // namespace

Joined joined(std::vector<Outline> lines, double within) {
    Joined all;
    std::vector<bool> used(lines.size());
    Ends ends(within * 1.0001);
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (lines[i].empty())
            used[i] = true;
        else if (is_circle(lines[i])) {
            all.closed.push_back(std::move(lines[i]));
            used[i] = true;
        } else {
            ends.add(start_of(lines[i].front()), i);
            ends.add(end_of(lines[i].back()), i);
        }
    }
    const auto take = [&](std::size_t i) {
        used[i] = true;
        ends.remove(start_of(lines[i].front()), i);
        ends.remove(end_of(lines[i].back()), i);
    };
    // A run that closes with itself is whole: one that ends where another starts may not steal it.
    const auto closes = [&](const Outline &run) {
        return apart(start_of(run.front()), end_of(run.back())) <= within && (run.size() > 1 || box_of(run).width() + box_of(run).height() > 4 * within);
    };
    const auto close = [&](Outline run) {
        put_end(run.back(), start_of(run.front()));
        all.closed.push_back(std::move(run));
    };
    for (std::size_t i = 0; i < lines.size(); ++i)
        if (!used[i] && closes(lines[i])) {
            take(i);
            close(std::move(lines[i]));
        }
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (used[i])
            continue;
        take(i);
        auto run = std::move(lines[i]);
        // On from its end; when that is open, on from its start.
        for (int way = 0; way < 2 && !closes(run); ++way) {
            while (!closes(run)) {
                const auto here = end_of(run.back());
                std::optional<std::size_t> next;
                double best = within;
                ends.around(here, [&](std::size_t other) {
                    const double distance = std::min(apart(here, start_of(lines[other].front())), apart(here, end_of(lines[other].back())));
                    if (distance <= best) {
                        best = distance;
                        next = other;
                    }
                });
                if (!next)
                    break;
                take(*next);
                auto more = std::move(lines[*next]);
                if (apart(here, start_of(more.front())) > apart(here, end_of(more.back())))
                    more = reversed(more);
                put_end(run.back(), start_of(more.front()));
                run.insert(run.end(), more.begin(), more.end());
            }
            if (!closes(run))
                run = reversed(run); // the second time back to how it was drawn
        }
        if (closes(run))
            close(std::move(run));
        else
            all.open.push_back(std::move(run));
    }
    return all;
}

Unread &add_unread(std::vector<Unread> &to, std::string_view what, std::optional<kernel::Point2> at, bool area) {
    constexpr std::size_t MOST_KINDS = 30;
    const auto same = [&](std::string_view name) { return std::ranges::find_if(to, [&](const Unread &one) { return one.what == name && one.area == area; }); };
    auto found = same(what);
    if (found == to.end() && to.size() >= MOST_KINDS)
        found = same(what = "something else");
    if (found == to.end())
        return to.emplace_back(Unread{.what = std::string(what), .at = at, .area = area});
    ++found->count;
    return *found;
}
std::string named(const Unread &unread) { return unread.what + (unread.count > 1 ? " (" + std::to_string(unread.count) + ")" : ""); }

bool stretches(const Move &m) {
    // The longest and the shortest half of the ellipse that a circle becomes: the sum of their squares, and their product.
    constexpr double MOST = 1.01;
    return m.a * m.a + m.b * m.b + m.c * m.c + m.d * m.d > (MOST + 1 / MOST) * std::abs(m.a * m.d - m.b * m.c);
}

Refusal too_large_a_file() { return {"This file is too large: HackCAD reads drawings up to 50 MB."}; }
Refusal too_many_curves() { return {"This drawing is too large: HackCAD reads up to 100,000 lines and curves."}; }

namespace {

ReadRuns read_runs(std::string_view name, std::string_view bytes) {
    if (bytes.size() > MOST_DRAWING_BYTES)
        return too_large_a_file();
    const auto ends = [&](std::string_view ending) {
        return name.size() >= ending.size() &&
               std::ranges::equal(name.substr(name.size() - ending.size()), ending, [](char a, char b) { return (a >= 'A' && a <= 'Z' ? a + 32 : a) == b; });
    };
    if (!ends(".svg") && !ends(".dxf"))
        return Refusal{"HackCAD reads drawings from SVG and DXF files."};
    return ends(".svg") ? read_svg(bytes) : read_dxf(bytes);
}

const char *const TOO_LARGE_NUMBERS = "This file has numbers that are too large to be a drawing.";

} // namespace

std::variant<Painted, Refusal> read_painted(std::string_view name, std::string_view bytes) {
    auto read = read_runs(name, bytes);
    if (auto *refusal = std::get_if<Refusal>(&read))
        return std::move(*refusal);
    auto &runs = std::get<Runs>(read);
    if (runs.curves > MOST_CURVES)
        return too_many_curves();
    for (const auto &ink : runs.inks)
        if (!std::ranges::all_of(ink.lines, all_numbers) || !(ink.width < 1e6))
            return Refusal{TOO_LARGE_NUMBERS};
    return Painted{.inks = std::move(runs.inks), .has_units = runs.has_units, .texts = runs.texts, .unread = std::move(runs.unread)};
}

std::variant<Drawing, Refusal> read_drawing(std::string_view name, std::string_view bytes, std::vector<Ink> *inks) {
    auto read = read_runs(name, bytes);
    if (auto *refusal = std::get_if<Refusal>(&read))
        return std::move(*refusal);
    auto &runs = std::get<Runs>(read);
    Drawing drawing;
    drawing.has_units = runs.has_units;
    drawing.texts = runs.texts;
    drawing.unread = std::move(runs.unread);
    for (const auto &ink : runs.inks)
        if (ink.dot)
            add_unread(drawing.unread, "dot", box_of(ink.lines.front()).middle(), false);
    std::size_t curves = 0;
    const auto good = [&](const Outline &outline) {
        curves += outline.size();
        return all_numbers(outline);
    };
    for (std::size_t i = 0; i < runs.filled.size(); ++i) {
        std::vector<Outline> closed;
        for (auto &outline : runs.filled[i]) {
            if (!good(outline))
                return Refusal{TOO_LARGE_NUMBERS};
            const auto from = start_of(outline.front()), to = end_of(outline.back());
            if (!is_circle(outline)) { // a filled area is closed, whatever its line does
                if (apart(from, to) <= SAME_POINT)
                    put_end(outline.back(), from);
                else
                    outline.push_back(kernel::Line{to, from});
            }
            const auto box = box_of(outline);
            if (box.width() > SAME_POINT && box.height() > SAME_POINT)
                closed.push_back(std::move(outline));
        }
        for (auto &shape : grouped(std::move(closed), runs.rules[i]))
            drawing.filled.push_back(std::move(shape));
    }
    std::set<std::array<std::int64_t, 6>> seen;
    std::vector<Outline> lines;
    for (auto &run : runs.lines) {
        if (!good(run))
            return Refusal{TOO_LARGE_NUMBERS};
        // Each line once, and none that is only a point: some programs write both.
        Outline kept;
        for (auto &curve : run) {
            const auto box = box_of(curve);
            const bool fresh = std::max(box.width(), box.height()) > SAME_POINT && seen.insert(key_of(curve)).second;
            if (!fresh && !kept.empty() && std::max(box.width(), box.height()) > SAME_POINT)
                lines.push_back(std::exchange(kept, {}));
            if (fresh)
                kept.push_back(std::move(curve));
        }
        if (!kept.empty())
            lines.push_back(std::move(kept));
    }
    auto found = joined(std::move(lines), SAME_POINT);
    drawing.loops = std::move(found.closed);
    drawing.open = std::move(found.open);
    if (curves > MOST_CURVES)
        return too_many_curves();
    if (drawing.filled.empty() && drawing.loops.empty() && drawing.open.empty() && !drawing.unread.empty()) {
        std::string what;
        for (const auto &one : drawing.unread)
            what += (what.empty() ? "" : ", ") + named(one);
        const bool only_hidden = std::ranges::all_of(drawing.unread, [](const Unread &one) { return one.hidden; });
        return Refusal{"This file has no outlines that HackCAD reads. It has " + what + ". " + (only_hidden ? "Show it, or move it to the model space," : "Turn that into paths or lines") + " in the program that made it."};
    }
    if (drawing.filled.empty() && drawing.loops.empty() && drawing.open.empty())
        return Refusal{drawing.texts ? "This file has no outlines, only text. Turn the text into paths in the program that made it."
                                                    : "This file has no outlines: it is empty, or has only pictures."};
    if (inks)
        *inks = std::move(runs.inks);
    return drawing;
}

Shapes shapes_of(const Drawing &drawing, bool close_gaps) {
    auto shapes = drawing.filled;
    auto loops = drawing.loops;
    if (close_gaps)
        for (auto &closed : joined(drawing.open, SMALL_GAP).closed)
            loops.push_back(std::move(closed));
    for (auto &shape : grouped(std::move(loops), Inside::every_second))
        shapes.push_back(std::move(shape));
    return shapes;
}

Counted counted(const Drawing &drawing, bool close_gaps) {
    Counted count;
    for (const auto &shape : drawing.filled)
        count.closed += 1 + shape.holes.size();
    count.closed += drawing.loops.size();
    count.open_lines = drawing.open;
    if (close_gaps) {
        auto now = joined(drawing.open, SMALL_GAP);
        count.closed += now.closed.size();
        count.open_lines = std::move(now.open);
    }
    for (const auto &line : count.open_lines)
        count.open.emplace_back(start_of(line.front()), end_of(line.back()));
    return count;
}

Box box_of(const Drawing &drawing) {
    auto box = box_of(drawing.filled);
    for (const auto *lines : {&drawing.loops, &drawing.open})
        for (const auto &line : *lines)
            box.add(box_of(line));
    return box;
}

std::string kept_text(const Drawing &drawing) {
    const auto list = [](const std::vector<Outline> &outlines) {
        json::Array all;
        for (const auto &outline : outlines)
            all.push_back(outlines_json(outline));
        return json::Value{std::move(all)};
    };
    return json::write({json::Object{{"drawing", {1.0}}, {"filled", shapes_json(drawing.filled)}, {"loops", list(drawing.loops)}, {"open", list(drawing.open)}}});
}

std::optional<Drawing> drawing_from(std::string_view text) {
    const auto value = json::parse(text);
    if (!value || !value->member("drawing"))
        return std::nullopt;
    Drawing drawing;
    const auto *filled = value->member("filled");
    auto shapes = filled ? shapes_from(*filled) : std::nullopt;
    if (!shapes)
        return std::nullopt;
    drawing.filled = std::move(*shapes);
    for (const auto &[name, to] : {std::pair{"loops", &drawing.loops}, std::pair{"open", &drawing.open}}) {
        const auto *member = value->member(name);
        const auto *list = member ? member->as<json::Array>() : nullptr;
        if (!list)
            return std::nullopt;
        for (const auto &entry : *list) {
            auto outline = outline_from(entry);
            if (!outline)
                return std::nullopt;
            to->push_back(std::move(*outline));
        }
    }
    return drawing;
}

} // namespace core::artwork
