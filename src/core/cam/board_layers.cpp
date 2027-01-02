#include "core/cam/board_layers.h"

#include "core/artwork/drawing.h"
#include "core/artwork/outlines.h"
#include "core/cam/board_lines.h"
#include "core/cam/isolate.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <map>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;
using kernel::Outline;
using kernel::Point2;
using Points = std::vector<Point>;

constexpr double FINE = 0.002;      ///< How far a straight line may be from the curve it stands for, in mm.
constexpr double TOUCH = 0.001;     ///< Lines nearer than this touch, in mm.
constexpr double ROUND = 0.02;      ///< How much the radius of a round hole may differ around it, in mm.
constexpr double OUTSIDE = 0.1;     ///< How far copper may reach over the edge of the board, in mm.
constexpr double LARGEST = 1000;    ///< The longest side of a board, in mm.

std::string name_of(const std::string &layer) {
    return layer == "top" ? "top copper" : layer == "bottom" ? "bottom copper" : layer;
}

std::string length(double mm, Units units) { return fine_length(mm, units); }
std::string place(Point at, Units units) { return length(at.x, units) + ", " + length(at.y, units); }
std::string many(std::size_t count, const std::string &one, const std::string &more) { return count == 1 ? "1 " + one : std::to_string(count) + " " + more; }

Point as_point(const Point2 &point) { return {point.x, point.y}; }

/** Adds the points of a curve after its start. */
void follow(Points &points, const kernel::Curve &curve) {
    int count = 1;
    if (const auto *free = std::get_if<kernel::Bezier>(&curve)) {
        double bend = 0;
        for (std::size_t i = 0; i < 2; ++i)
            bend = std::max(bend, std::hypot(free->poles[i].x - 2 * free->poles[i + 1].x + free->poles[i + 2].x, free->poles[i].y - 2 * free->poles[i + 1].y + free->poles[i + 2].y));
        count = std::clamp(static_cast<int>(std::ceil(std::sqrt(6 * bend / (8 * FINE)) * 1.5)), 4, 400);
    } else if (!std::holds_alternative<kernel::Line>(curve)) {
        const auto *arc = std::get_if<kernel::Arc>(&curve);
        const auto turn = arc ? artwork::turn_of(*arc) : std::optional(artwork::turn_of(std::get<kernel::Circle>(curve)));
        if (turn && turn->radius > FINE)
            count = std::clamp(static_cast<int>(std::ceil(std::abs(turn->by) / (2 * std::acos(1 - FINE / turn->radius)))), 4, 2000);
    }
    for (int i = 1; i <= count; ++i)
        points.push_back(as_point(artwork::point_on(curve, static_cast<double>(i) / count)));
}

/** An outline as points; a closed one without its first point again at the end. */
Points points_of(const Outline &outline, bool closed) {
    Points all{as_point(artwork::start_of(outline.front()))};
    for (const auto &curve : outline)
        follow(all, curve);
    Points kept;
    for (const auto &point : all)
        if (kept.empty() || cutting::apart(kept.back(), point) > 1e-6)
            kept.push_back(point);
    while (closed && kept.size() > 1 && cutting::apart(kept.back(), kept.front()) <= 1e-4)
        kept.pop_back();
    return kept;
}

const kernel::Circle *circle_of(const Outline &outline) { return outline.size() == 1 ? std::get_if<kernel::Circle>(&outline.front()) : nullptr; }

/** Finds where closed lines cross each other or themselves. */
class Crossings {
  public:
    /** @param touching whether it counts already when they only touch */
    explicit Crossings(bool touching) : touching_(touching) {}
    void add(const Points &ring, std::size_t number) {
        for (std::size_t i = 0; i < ring.size(); ++i)
            edges_.push_back({ring[i], ring[(i + 1) % ring.size()], number, i, ring.size()});
    }
    /** Calls `take` with the two lines and the place, for each pair of edges that cross. */
    template <typename Take> void find(const Take &take) {
        std::ranges::sort(edges_, {}, [](const Edge &edge) { return std::min(edge.a.x, edge.b.x); });
        std::vector<const Edge *> open;
        for (const auto &edge : edges_) {
            const double left = std::min(edge.a.x, edge.b.x);
            std::erase_if(open, [&](const Edge *one) { return std::max(one->a.x, one->b.x) < left - TOUCH; });
            for (const auto *one : open)
                if (std::max(one->a.y, one->b.y) >= std::min(edge.a.y, edge.b.y) - TOUCH && std::max(edge.a.y, edge.b.y) >= std::min(one->a.y, one->b.y) - TOUCH && !beside(*one, edge))
                    if (const auto at = crossing(*one, edge))
                        take(one->ring, edge.ring, *at);
            open.push_back(&edge);
        }
    }

  private:
    struct Edge {
        Point a, b;
        std::size_t ring = 0, number = 0, of = 0;
    };
    static bool beside(const Edge &one, const Edge &other) {
        return one.ring == other.ring && ((one.number + 1) % one.of == other.number || (other.number + 1) % one.of == one.number);
    }
    [[nodiscard]] std::optional<Point> crossing(const Edge &one, const Edge &other) const {
        const auto off = [](Point a, Point b, Point p) { return cutting::cross(cutting::unit(b - a), p - a); };
        const double a = off(other.a, other.b, one.a), b = off(other.a, other.b, one.b), c = off(one.a, one.b, other.a), d = off(one.a, one.b, other.b);
        if (a * b < 0 && c * d < 0 && std::min({std::abs(a), std::abs(b), std::abs(c), std::abs(d)}) > (touching_ ? 0 : TOUCH))
            return one.a + (one.b - one.a) * (a / (a - b));
        if (touching_)
            for (const auto &[edge, p] : {std::pair{&one, other.a}, {&one, other.b}, {&other, one.a}, {&other, one.b}}) {
                const auto way = edge->b - edge->a;
                const double along = std::clamp(cutting::dot(p - edge->a, way) / std::max(cutting::dot(way, way), 1e-12), 0.0, 1.0);
                if (cutting::apart(edge->a + way * along, p) < TOUCH)
                    return p;
            }
        return {};
    }
    bool touching_;
    std::vector<Edge> edges_;
};

/** Reads one import: every step ends it with a LayerNote when it cannot go on. */
class Import {
  public:
    Import(const BoardLayers &layers, Units units) : layers_(layers), units_(units) {}

    std::variant<ImportedBoard, LayerNote> read() {
        if (!read_all())
            return why_;
        return std::move(result_);
    }

  private:
    bool no(const std::string &layer, std::string text, std::optional<Point> at = {}) {
        why_ = {.layer = layer, .text = std::move(text), .at = at};
        return false;
    }
    void say(const std::string &layer, std::string text, std::optional<Point> at = {}) { result_.notes.push_back({.layer = layer, .text = std::move(text), .at = at}); }

    bool read_all() {
        auto &board = result_.board;
        if (!layers_.top && !layers_.bottom)
            return no("", "Choose a file for the top copper, the bottom copper, or both.");
        if (!layers_.outline)
            return no("outline", "Choose the file with the outline of the board.");
        if (!(layers_.thickness >= 0.2 && layers_.thickness <= 10))
            return no("", "The board is from " + length(0.2, units_) + " to " + length(10, units_) + " thick.");
        if (!(layers_.copper >= 0.01 && layers_.copper <= 0.2) || layers_.copper > layers_.thickness / 4)
            return no("", "The copper is from " + length(0.01, units_) + " to " + length(0.2, units_) + " thick.");
        board.form.thickness = layers_.thickness;
        board.copper = layers_.copper;
        if (!outline() || (layers_.holes && !holes()) || (layers_.top && !copper("top", *layers_.top, board.top)) || (layers_.bottom && !copper("bottom", *layers_.bottom, board.bottom)))
            return false;
        if (!sizes_fit())
            return false;
        joined_sides();
        return true;
    }

    /** What the holes say about both sides together. */
    // trace: R-CAM-036.C10, R-CAM-036.C11
    void joined_sides() {
        const auto &board = result_.board;
        const Point corner{-board.form.shape.width / 2, -board.form.shape.height / 2};
        std::string places;
        std::vector<Point> bare;
        for (const auto &hole : board.form.holes) {
            const auto at = as_point(hole.shape.core.front());
            const auto meets = [&](const CopperShape &shape) { return distance_to(shape, at) < hole.shape.radius + 0.1; };
            if (std::ranges::none_of(board.top, meets) && std::ranges::none_of(board.bottom, meets))
                bare.push_back(at);
        }
        for (std::size_t i = 0; i < bare.size(); ++i)
            places += (i == 0 ? "" : i + 1 == bare.size() ? " and " : "; ") + place(bare[i] - corner, units_);
        if (!bare.empty())
            say("holes", many(bare.size(), "hole is", "holes are") + " without copper on either side: at " + places + " from the left front corner of the board. That is right for a hole for a screw. For the leg of a part, copper is missing in the files.", bare.front() + middle_);
        if (!board.top.empty() && !board.bottom.empty() && !board.form.holes.empty())
            say("", "The holes are not plated: nothing joins the top and the bottom. Solder a wire or the leg of the part on both sides of every hole that has to join them.");
    }

    /** How much larger the lines of a file are than they were read; nothing with why_ when only its reader knows the unit. */
    std::optional<double> scale_of(const std::string &layer, const LayerFile &file, bool has_units) {
        if (has_units)
            return 1;
        const bool svg = file.name.size() > 4 && (file.name.back() | 0x20) == 'g'; // read as 96 to the inch, a DXF file as mm
        const double pixel = svg ? 1 : 25.4 / 96;
        if (file.unit == "mm")
            return pixel * 96 / 25.4;
        if (file.unit == "in")
            return pixel * 96;
        if (file.unit == "px")
            return pixel;
        no(layer, "The file of the " + name_of(layer) + " does not say whether it is in mm or in inches. Choose which.");
        why_.needs_unit = true;
        return {};
    }

    bool fits(const std::string &layer, const LayerFile &file) {
        return file.text.size() <= MOST_LAYER_BYTES || no(layer, "The file of the " + name_of(layer) + " is too large: a layer has up to 10 MB.");
    }

    /** Names what a file has and HackCAD does not read. A layer of copper is refused when that may be an area. */
    // trace: R-CAM-035.C11
    bool all_read(const std::string &layer, const std::vector<artwork::Unread> &unread, double scale) {
        for (const auto &one : unread) {
            const auto at = one.at ? std::optional(as_point(*one.at) * scale) : std::nullopt;
            const auto what = artwork::named(one) + (at ? (one.count > 1 ? ", the first at " : " at ") + place(*at, units_) : "");
            if (one.area && (layer == "top" || layer == "bottom"))
                return no(layer, "The file of the " + name_of(layer) + " has something that HackCAD does not read, and it may be copper: " + what + ". Turn it into filled paths or lines in the program that made the file.", at);
            say(layer, "Not read in the file of the " + name_of(layer) + ": " + what + ". Look whether the board needs it.", at);
        }
        return true;
    }

    /** The closed lines of the outline or the holes; refuses open ones by their place. */
    std::optional<artwork::Shapes> closed(const std::string &layer, const LayerFile &file, std::optional<LineWidths> *widths = nullptr) {
        if (!fits(layer, file))
            return {};
        std::vector<artwork::Ink> inks;
        auto read = artwork::read_drawing(file.name, file.text, widths ? &inks : nullptr);
        if (const auto *refusal = std::get_if<Refusal>(&read)) {
            no(layer, "The file of the " + name_of(layer) + " cannot be read. " + refusal->reason);
            return {};
        }
        const auto &drawing = std::get<artwork::Drawing>(read);
        const auto scale = scale_of(layer, file, drawing.has_units);
        if (!scale)
            return {};
        if (widths)
            widths->emplace(inks, *scale);
        all_read(layer, drawing.unread, *scale);
        if (drawing.texts)
            say(layer, many(drawing.texts, "text is", "texts are") + " left out.");
        if (const auto left = artwork::counted(drawing, true); !left.open.empty()) {
            open(layer, left.open_lines, *scale);
            return {};
        }
        return artwork::moved(artwork::shapes_of(drawing, true), {*scale, 0, 0, *scale, 0, 0});
    }

    /** Refuses a layer for the line whose ends are nearest to each other. */
    // trace: R-CAM-035.C2
    bool open(const std::string &layer, const std::vector<Outline> &lines, double scale) {
        // An end belongs to the end that is nearest to it, on whichever line.
        std::vector<Point> ends;
        for (const auto &line : lines)
            for (const auto &end : {artwork::start_of(line.front()), artwork::end_of(line.back())})
                ends.push_back(as_point(end) * scale);
        double best = 1e300;
        Point at = ends.front();
        for (std::size_t i = 0; i < ends.size() && ends.size() < 4000; ++i)
            for (std::size_t j = i + 1; j < ends.size(); ++j)
                if (const double gap = cutting::apart(ends[i], ends[j]); gap < best) {
                    best = gap;
                    at = (ends[i] + ends[j]) * 0.5;
                }
        const std::string gap = best < 1e300 ? " A gap of " + length(best, units_) + " is at " + place(at, units_) + "." : " One end is at " + place(at, units_) + ".";
        return no(layer, "The " + name_of(layer) + (layer == "outline" ? " is not closed." : layer == "holes" ? " have a line that is not closed." : " has a line without a width that is not closed, so nobody knows which side of it is copper.") + gap +
                      " Close it in the program that made the file.",
                  at);
    }

    /** Whether no line of a layer crosses another or itself. */
    bool apart(const std::string &layer, const std::vector<Points> &rings, const std::string &what) {
        Crossings crossings(true);
        for (std::size_t i = 0; i < rings.size(); ++i)
            crossings.add(rings[i], i);
        std::optional<Point> at;
        crossings.find([&](std::size_t, std::size_t, Point here) { at = at ? at : here; });
        return !at || no(layer, what + " at " + place(*at, units_) + ".", at);
    }

    bool outline() {
        const auto shapes = closed("outline", *layers_.outline);
        if (!shapes)
            return false;
        std::vector<Points> rings;
        for (const auto &shape : *shapes) {
            rings.push_back(points_of(shape.outer, true));
            for (const auto &hole : shape.holes)
                rings.push_back(points_of(hole, true));
        }
        if (!apart("outline", rings, "The outline of the board crosses or touches itself"))
            return false;
        if (shapes->size() != 1) {
            const auto second = shapes->size() > 1 ? artwork::box_of((*shapes)[1].outer).middle() : Point2{};
            return no("outline", shapes->empty() ? "The file of the outline has no closed line." : "The file of the outline has " + std::to_string(shapes->size()) + " outlines beside each other. Keep the one of this board.",
                      shapes->empty() ? std::nullopt : std::optional(as_point(second)));
        }
        const auto box = artwork::box_of(shapes->front().outer);
        if (box.width() < 2 || box.height() < 2 || box.width() > LARGEST || box.height() > LARGEST)
            return no("outline", "The outline is " + length(box.width(), units_) + " by " + length(box.height(), units_) + ". That is no size for a board: look at the unit of the file.");
        middle_ = as_point(box.middle());
        auto &shape = result_.board.form.shape;
        shape.width = box.width();
        shape.height = box.height();
        shape.outer = rim(shapes->front().outer, "edge-");
        outer_ = std::move(rings.front());
        for (std::size_t i = 0; i < shapes->front().holes.size(); ++i) {
            shape.cut_outs.push_back(rim(shapes->front().holes[i], "cut-" + std::to_string(i + 1) + "-edge-"));
            inner_.push_back(std::move(rings[i + 1]));
        }
        return true;
    }

    [[nodiscard]] electronics::Rim rim(const Outline &line, const std::string &names) const {
        electronics::Rim rim{.line = artwork::moved(artwork::area_of(line) < 0 ? artwork::reversed(line) : line, {.e = -middle_.x, .f = -middle_.y}), .names = {}};
        for (std::size_t i = 0; i < rim.line.size(); ++i)
            rim.names.push_back(names + std::to_string(i + 1));
        rim.corners = artwork::points_of(rim.line, 128);
        return rim;
    }

    /** How far a point is inside the board; below 0 outside of it. */
    [[nodiscard]] double depth_of(Point at) const {
        double edge = 1e300;
        const auto near_ring = [&](const Points &ring) {
            for (std::size_t i = 0; i < ring.size(); ++i) {
                const auto way = ring[(i + 1) % ring.size()] - ring[i];
                const double along = std::clamp(cutting::dot(at - ring[i], way) / std::max(cutting::dot(way, way), 1e-12), 0.0, 1.0);
                edge = std::min(edge, cutting::apart(ring[i] + way * along, at));
            }
        };
        near_ring(outer_);
        bool in = cutting::inside(outer_, at);
        for (const auto &ring : inner_) {
            near_ring(ring);
            in = in && !cutting::inside(ring, at);
        }
        return in ? edge : -edge;
    }

    /** The round holes of their file; refuses any other. */
    bool holes_drawn(const artwork::Shapes &shapes, const LineWidths &widths) {
        std::vector<const Outline *> lines;
        for (const auto &shape : shapes) {
            lines.push_back(&shape.outer);
            for (const auto &hole : shape.holes)
                lines.push_back(&hole);
        }
        for (const auto *line : lines) {
            DrawnHole hole{as_point(artwork::box_of(*line).middle()), artwork::box_of(*line).width()};
            if (const auto *circle = circle_of(*line))
                hole = {as_point(circle->centre), 2 * circle->radius};
            else {
                double least = 1e300, most = 0;
                for (const auto &p : points_of(*line, true)) {
                    least = std::min(least, cutting::apart(p, hole.at));
                    most = std::max(most, cutting::apart(p, hole.at));
                }
                if (line->size() < 2 || most - least > ROUND || least < 0.75 * most)
                    return no("holes", "The hole at " + place(hole.at, units_) + " is not round, and a drill only makes round holes. Put a slot into the file of the outline.", hole.at);
                hole.size = 2 * most;
            }
            hole.size = std::round(hole.size * 1000) / 1000;
            const auto width = widths.of(*line);
            if (!width)
                return no("holes", "The line around the hole at " + place(hole.at, units_) + " is not equally wide everywhere, or its width is not clear, so nobody knows how large the hole is. Draw it with a thin line.", hole.at);
            hole.line = *width;
            drawn_.push_back(hole);
        }
        return true;
    }

    /** Reads what the lines of a layer stand for: says it and keeps what was chosen, or asks. */
    bool lines_told(const LayerFile &file, LayerNote note) {
        if (note.needs_lines) {
            why_ = std::move(note);
            return false;
        }
        if (note.lines == file.lines)
            result_.chosen.push_back({note.layer, file.name, file.lines});
        result_.notes.push_back(std::move(note));
        return true;
    }

    bool holes() {
        std::optional<LineWidths> widths;
        const auto shapes = closed("holes", *layers_.holes, &widths);
        if (!shapes || !holes_drawn(*shapes, *widths))
            return false;
        // trace: R-CAM-036.C16
        if (auto note = size_holes(drawn_, layers_.holes->lines, units_); note && !lines_told(*layers_.holes, std::move(*note)))
            return false;
        std::vector<DrawnHole> found;
        for (const auto &hole : drawn_) {
            if (hole.size < 0.1)
                return no("holes", "The hole at " + place(hole.at, units_) + " is only " + length(hole.size, units_) + " wide. Look at the unit of the file.", hole.at);
            if (std::ranges::any_of(found, [&](const DrawnHole &one) { return cutting::apart(one.at, hole.at) < 0.005 && std::abs(one.size - hole.size) < 0.005; }))
                continue; // drawn twice
            for (const auto &one : found)
                if (cutting::apart(one.at, hole.at) < (one.size + hole.size) / 2)
                    return no("holes", "Two holes cut into each other at " + place(hole.at, units_) + ".", hole.at);
            if (depth_of(hole.at) < hole.size / 2)
                return no("holes", "The hole at " + place(hole.at, units_) + " is not inside the outline of the board. Save all layers with the same origin.", hole.at);
            found.push_back(hole);
        }
        for (const auto &hole : found) {
            const auto at = seen(hole.at, false);
            result_.board.form.holes.push_back({"drill-" + std::to_string(result_.board.form.holes.size() + 1), {.core = {{at.x, at.y}}, .radius = hole.size / 2}});
        }
        if (found.empty())
            say("holes", "The file of the holes has none.");
        return true;
    }

    /** A point of a file on the board. */
    [[nodiscard]] Point seen(Point at, bool from_below) const {
        const auto whole = [](double value) { return std::round(value * 1000) / 1000 + 0.0; };
        return {whole(from_below ? middle_.x - at.x : at.x - middle_.x), whole(at.y - middle_.y)};
    }

    /** The holes as the file of a layer of copper has them. */
    [[nodiscard]] std::vector<DrawnHole> holes_in(const std::string &layer) const {
        auto holes = drawn_;
        if (layer == "bottom" && layers_.bottom_from_below)
            for (auto &hole : holes)
                hole.at.x = 2 * middle_.x - hole.at.x;
        return holes;
    }

    /** Why nobody knows how wide a line is; nothing when its number says it. */
    // trace: R-CAM-035.C11
    static const char *fault_of(const artwork::Ink &ink, double width) {
        using enum artwork::Ink::Line;
        if (ink.line == changing)
            return " is not equally wide everywhere, and HackCAD does not read that.";
        if (ink.line == screen_wide)
            return " is as wide as the screen says (non-scaling-stroke), so nobody knows its width on the board.";
        return ink.line == stretched && width >= COPPER_LINE ? " is stretched, so that it is wider one way than the other, and HackCAD does not read that." : nullptr;
    }

    bool copper(const std::string &layer, const LayerFile &file, Copper &out) {
        if (!fits(layer, file))
            return false;
        auto read = artwork::read_painted(file.name, file.text);
        if (const auto *refusal = std::get_if<Refusal>(&read))
            return no(layer, "The file of the " + name_of(layer) + " cannot be read. " + refusal->reason);
        const auto &painted = std::get<artwork::Painted>(read);
        const auto scale = scale_of(layer, file, painted.has_units);
        if (!scale)
            return false;
        if (!all_read(layer, painted.unread, *scale))
            return false;
        shapes_.clear();
        const bool are_edges = file.lines == "edges";
        // trace: R-CAM-035.C16
        const auto lines_found = closed_lines(painted.inks, *scale, holes_in(layer));
        if (lines_found.ambiguity != Ambiguity::none && !lines_told(file, closed_note(layer, name_of(layer), lines_found, file.lines, units_)))
            return false;
        const bool has_edges = lines_found.ambiguity != Ambiguity::none && are_edges;
        std::vector<Outline> bare;
        std::size_t white = 0, faint = 0;
        std::vector<std::string> colours;
        std::set<std::string> known_colours;
        for (const auto &ink : painted.inks) {
            std::vector<Outline> lines;
            for (const auto &line : ink.lines)
                if (!line.empty())
                    lines.push_back(artwork::moved(line, {*scale, 0, 0, *scale, 0, 0}));
            const double width = ink.width * *scale;
            if (const auto *fault = fault_of(ink, width); fault && !lines.empty()) {
                const auto at = as_point(artwork::start_of(lines.front().front()));
                return no(layer, "A line of the " + name_of(layer) + " at " + place(at, units_) + fault + " Turn it into a filled path in the program that made the file.", at);
            }
            if (ink.paper) {
                auto before = std::exchange(shapes_, {});
                if (ink.filled && !area(layer, lines, ink.rule, width / 2))
                    return false;
                for (const auto &line : lines)
                    if (!ink.filled && width > 0)
                        trace(line, width / 2, ink.end, ink.round_corners);
                const auto paper = std::exchange(shapes_, std::move(before));
                if (!beside_copper(layer, paper))
                    return false;
                ++white;
                continue;
            }
            faint += ink.faint;
            if (!ink.colour.empty() && known_colours.insert(ink.colour).second)
                colours.push_back(ink.colour);
            if (ink.filled) {
                if (!area(layer, lines, ink.rule, width / 2))
                    return false;
            } else if (width >= COPPER_LINE - 1e-9 && !has_edges)
                for (const auto &line : lines)
                    trace(line, width / 2, ink.end, ink.round_corners);
            else
                std::ranges::move(lines, std::back_inserter(bare));
        }
        if (!bare.empty() && !contours(layer, std::move(bare), has_edges))
            return false;
        if (shapes_.empty())
            return no(layer, "The file of the " + name_of(layer) + " has no copper.");
        if (white)
            say(layer, many(white, "white shape is", "white shapes are") + " left out: white counts as no copper.");
        // trace: R-CAM-035.C12
        if (colours.size() > 1) {
            constexpr std::size_t MOST_NAMED = 5;
            std::string names;
            for (std::size_t i = 0; i < std::min(colours.size(), MOST_NAMED); ++i)
                names += (i ? ", " : "") + colours[i];
            say(layer, "The file of the " + name_of(layer) + " has " + std::to_string(colours.size()) + " colours: " + names + (colours.size() > MOST_NAMED ? " and more" : "") +
                           ". All of them count as copper. If one of them is the background or a gap between copper, cut it out of the copper in the program that made the file.");
        }
        if (faint)
            say(layer, many(faint, "shape is", "shapes are") + " half transparent, and counts as copper like the others.");
        if (painted.texts)
            say(layer, many(painted.texts, "text is", "texts are") + " left out. Turn text into paths in the program that made the file to have it in copper.");
        for (const auto &shape : shapes_)
            for (const auto &line : shape.lines)
                for (const auto &p : line) {
                    const auto on = layer == "bottom" && layers_.bottom_from_below ? Point{2 * middle_.x - p.x, p.y} : p;
                    if (depth_of(on) < shape.radius - OUTSIDE && !cutting::inside(outer_, on))
                        return no(layer, "The " + name_of(layer) + " reaches over the edge of the board at " + place(p, units_) + ". Save all layers with the same origin, and leave out frames and marks beside the board.", p);
                }
        const bool from_below = layer == "bottom" && layers_.bottom_from_below;
        out = shapes_;
        for (auto &shape : out)
            for (auto &line : shape.lines)
                for (auto &p : line)
                    p = seen(p, from_below);
        pads(layer, out);
        return true;
    }

    /** Refuses white that lies on copper painted before it: what it takes away would be cut as copper. The mark for a drill in a pad is none. */
    // trace: R-CAM-035.C12
    bool beside_copper(const std::string &layer, const Copper &paper) {
        const bool from_below = layer == "bottom" && layers_.bottom_from_below;
        for (const auto &white : paper) {
            const auto box = box_around(white);
            const auto here = white.lines.front().front();
            const bool disc = !white.area && white.lines.size() == 1 && white.lines.front().size() == 1;
            const auto at_hole = [&](const auto &hole) {
                return cutting::apart(as_point(hole.shape.core.front()), seen(here, from_below)) < 0.1 && white.radius <= hole.shape.radius + 0.1;
            };
            const auto pad = [&](const CopperShape &shape) {
                return !shape.area && shape.lines.front().size() == 1 && cutting::apart(shape.lines.front().front(), here) < 0.05 && white.radius < shape.radius;
            };
            if (disc && (std::ranges::any_of(result_.board.form.holes, at_hole) || std::ranges::any_of(shapes_, pad)))
                continue;
            for (const auto &shape : shapes_) {
                const auto other = box_around(shape);
                if (box.low.x > other.high.x || box.low.y > other.high.y || other.low.x > box.high.x || other.low.y > box.high.y || nets_of({white, shape}) != std::vector<std::size_t>{0, 0})
                    continue;
                // A point that both have, as good as their corners tell.
                Point at = here;
                for (const auto &[from, on] : {std::pair{&shape, &white}, {&white, &shape}})
                    for (const auto &line : from->lines)
                        for (const auto &p : line)
                            at = distance_to(*on, p) <= 0 ? p : at;
                return no(layer, "The file of the " + name_of(layer) + " has something white on top of copper at " + place(at, units_) + ". HackCAD does not take white away from copper, so it would stay. " +
                                     (disc && !layers_.holes ? "If it marks a drill, choose the file of the holes too. Otherwise cut" : "Cut") + " the shape out of the copper in the program that made the file.", at);
            }
        }
        return true;
    }

    static cutting::Box box_around(const CopperShape &shape) {
        auto box = cutting::box_of(shape.lines.front());
        box.low = box.low - Point{shape.radius, shape.radius};
        box.high = box.high + Point{shape.radius, shape.radius};
        return box;
    }

    /** Says so when most holes miss the copper: then a file is mirrored or shifted. */
    void pads(const std::string &layer, const Copper &copper) {
        const auto &holes = result_.board.form.holes;
        std::size_t on = 0, mirrored = 0;
        for (const auto &hole : holes) {
            const Point at = as_point(hole.shape.core.front());
            const auto meets = [&](Point p) { return std::ranges::any_of(copper, [&](const CopperShape &shape) { return distance_to(shape, p) < hole.shape.radius + 0.3; }); };
            on += meets(at);
            mirrored += meets({-at.x, at.y});
        }
        // trace: R-CAM-036.C3
        if (layer == "bottom" && on == mirrored && (on > 0 || holes.empty()))
            return say(layer, std::string(holes.empty() ? "Without holes" : "The holes fit this file both ways, so") + " HackCAD cannot tell whether it shows the bottom from above or from below. Compare the picture with your board before you cut: a mirrored bottom is waste.");
        if (holes.empty() || (mirrored <= on && on > 0 && (holes.size() < 3 || 2 * on >= holes.size())))
            return;
        const auto all = std::to_string(holes.size());
        const auto few = on > 0 ? "Only " + std::to_string(on) + " of " + all + " holes are" : holes.size() > 1 ? "None of the " + all + " holes is" : std::string("The only hole is not");
        say(layer, few + " at the " + name_of(layer) + "." +
                       (mirrored > on ? layer == "bottom" ? " It fits better the other way round: change how the file shows the bottom." : " It looks as if this file is mirrored." : " Look whether all files belong to the same board."));
    }

    static void add_disc(Copper &to, Point at, double radius) { to.push_back({.lines = {{at}}, .radius = radius}); }

    /** A filled element. */
    bool area(const std::string &layer, std::vector<Outline> lines, artwork::Inside rule, double radius) {
        std::vector<Outline> kept;
        std::vector<Points> rings;
        for (auto &line : lines) {
            const auto from = artwork::start_of(line.front()), to = artwork::end_of(line.back());
            if (!circle_of(line) && std::hypot(from.x - to.x, from.y - to.y) > 1e-6)
                line.push_back(kernel::Line{to, from}); // a filled area is closed, whatever its line does
            const auto box = artwork::box_of(line);
            if (box.width() < 1e-4 || box.height() < 1e-4)
                continue;
            rings.push_back(points_of(line, true));
            kept.push_back(std::move(line));
        }
        Crossings crossings(false);
        for (std::size_t i = 0; i < rings.size(); ++i)
            if (!circle_of(kept[i]) || kept.size() > 1)
                crossings.add(rings[i], i);
        std::optional<Point> at;
        crossings.find([&](std::size_t, std::size_t, Point here) { at = at ? at : here; });
        if (at)
            return no(layer, "An area of the " + name_of(layer) + " crosses itself at " + place(*at, units_) + ", so nobody knows what of it is copper. Join its parts in the program that made the file.", at);
        for (const auto &shape : artwork::grouped(std::move(kept), rule))
            add_shape(shape, radius);
        return true;
    }

    void add_shape(const kernel::Profile &shape, double radius) {
        if (const auto *circle = circle_of(shape.outer); circle && shape.holes.empty())
            return add_disc(shapes_, as_point(circle->centre), circle->radius + radius);
        CopperShape copper{.lines = {points_of(shape.outer, true)}, .radius = radius, .area = true};
        for (const auto &hole : shape.holes)
            copper.lines.push_back(points_of(hole, true));
        shapes_.push_back(std::move(copper));
    }

    /** A line that is as wide as its copper. */
    void trace(const Outline &line, double radius, artwork::Ink::End end, bool round_corners) {
        const auto from = artwork::start_of(line.front()), to = artwork::end_of(line.back());
        const bool closed = circle_of(line) || (line.size() > 1 && std::hypot(from.x - to.x, from.y - to.y) <= 1e-4);
        auto points = points_of(line, closed);
        if (points.size() < 2) {
            if (end == artwork::Ink::End::round)
                add_disc(shapes_, points.front(), radius);
            else if (const auto at = points.front(); end == artwork::Ink::End::square)
                shapes_.push_back({.lines = {{at + Point{-radius, -radius}, at + Point{radius, -radius}, at + Point{radius, radius}, at + Point{-radius, radius}}}, .area = true});
            return;
        }
        if (!round_corners)
            for (std::size_t i = closed ? 0 : 1; i + (closed ? 0 : 1) < points.size(); ++i)
                corner(points[(i + points.size() - 1) % points.size()], points[i], points[(i + 1) % points.size()], radius);
        if (closed)
            points.push_back(points.front());
        else if (end != artwork::Ink::End::round) {
            // The first and the last stretch end straight; what is between them is round where it meets them.
            const double more = end == artwork::Ink::End::square ? radius : 0;
            const auto stretch = [&](Point a, Point b, double before, double after) {
                const auto way = cutting::unit(b - a), out = cutting::right(way) * radius;
                const auto start = a - way * before, stop = b + way * after;
                shapes_.push_back({.lines = {{start + out, stop + out, stop - out, start - out}}, .area = true});
            };
            stretch(points[0], points[1], more, points.size() == 2 ? more : 0);
            if (points.size() == 2)
                return;
            stretch(points[points.size() - 2], points.back(), 0, more);
            points = Points(points.begin() + 1, points.end() - 1);
        }
        shapes_.push_back({.lines = {std::move(points)}, .radius = radius});
    }

    /** What a pointed corner of a line has more than a round one. */
    void corner(Point before, Point at, Point after, double radius) {
        const auto in = cutting::unit(at - before), out = cutting::unit(after - at);
        const double turn = cutting::cross(in, out), along = cutting::dot(in, out);
        constexpr double LIMIT = 4; // of the length of the point, as SVG has it
        const double half = std::sqrt(std::max(0.0, (1 + along) / 2));
        if (std::abs(turn) < 0.1 || half * LIMIT < 1)
            return;
        const double side = turn > 0 ? 1 : -1; // the point is on the outer side
        const auto one = cutting::right(in) * (side * radius), other = cutting::right(out) * (side * radius);
        const auto tip = cutting::unit(one + other) * (radius / half);
        shapes_.push_back({.lines = {{at, at + one, at + tip, at + other}}, .area = true});
    }

    /** Closed lines without a width: the edges of copper, whose holes are lines inside them. */
    bool contours(const std::string &layer, std::vector<Outline> bare, bool chosen) {
        auto joined = artwork::joined(std::move(bare), artwork::SMALL_GAP);
        if (!joined.open.empty())
            return open(layer, joined.open, 1);
        struct Loop {
            Outline line;
            Points ring;
            cutting::Box box;
            double area = 0;
            std::vector<std::size_t> around = {}; ///< The loops it lies in.
        };
        std::vector<Loop> loops;
        for (auto &line : joined.closed) {
            auto ring = points_of(line, true);
            Loop loop{.line = std::move(line), .ring = ring, .box = cutting::box_of(ring), .area = std::abs(cutting::area(ring))};
            const auto same = [&](const Loop &one) {
                return std::abs(one.area - loop.area) < 1e-3 && cutting::apart(one.box.low, loop.box.low) < 1e-3 && cutting::apart(one.box.high, loop.box.high) < 1e-3;
            };
            if (loop.area > 1e-6 && std::ranges::none_of(loops, same))
                loops.push_back(std::move(loop));
        }
        Crossings crossings(false);
        for (std::size_t i = 0; i < loops.size(); ++i)
            crossings.add(loops[i].ring, i);
        std::map<std::pair<std::size_t, std::size_t>, Point> cross;
        crossings.find([&](std::size_t one, std::size_t other, Point at) { cross.emplace(std::minmax(one, other), at); });
        for (std::size_t i = 0; i < loops.size(); ++i)
            for (std::size_t j = 0; j < loops.size(); ++j) {
                const auto &in = loops[i].box, &out = loops[j].box;
                if (i == j || in.low.x < out.low.x - TOUCH || in.low.y < out.low.y - TOUCH || in.high.x > out.high.x + TOUCH || in.high.y > out.high.y + TOUCH || loops[j].area < loops[i].area ||
                    cross.contains(std::minmax(i, j)))
                    continue;
                const auto inside = std::ranges::count_if(loops[i].ring, [&](Point p) { return cutting::inside(loops[j].ring, p); });
                if (2 * static_cast<std::size_t>(inside) > loops[i].ring.size())
                    loops[i].around.push_back(j);
            }
        const auto free = [&](std::size_t loop) { return loops[loop].around.size() % 2 == 1; };
        for (const auto &[pair, at] : cross)
            if (pair.first == pair.second || free(pair.first) || free(pair.second))
                return no(layer, "Lines of the " + name_of(layer) + " cross at " + place(at, units_) + ", so nobody knows what is copper there. Join the shapes in the program that made the file.", at);
        std::size_t holes = 0;
        for (std::size_t i = 0; i < loops.size(); ++i) {
            if (free(i)) {
                ++holes;
                continue;
            }
            kernel::Profile shape{.outer = loops[i].line, .holes = {}, .plane = {}};
            for (std::size_t j = 0; j < loops.size(); ++j)
                if (free(j) && *std::ranges::min_element(loops[j].around, {}, [&](std::size_t one) { return loops[one].area; }) == i)
                    shape.holes.push_back(loops[j].line);
            add_shape(shape, 0);
        }
        say(layer, (chosen ? "The lines are" : "The lines have no width, so they are") + std::string(" read as the edges of copper: ") + many(loops.size() - holes, "area", "areas") + (holes ? ", and " + many(holes, "line inside an area is", "lines inside areas are") + " read as free of copper." : "."));
        return true;
    }

    /** The last look at the whole. */
    bool sizes_fit() {
        std::size_t points = 0;
        for (const auto *side : {&result_.board.top, &result_.board.bottom})
            for (const auto &shape : *side)
                for (const auto &line : shape.lines)
                    points += line.size();
        return points <= 300'000 || no("", "This board has too much detail: its copper has " + std::to_string(points) + " points, and HackCAD works with up to 300,000.");
    }

    const BoardLayers &layers_;
    Units units_;
    ImportedBoard result_;
    LayerNote why_;
    Point middle_;               ///< Of the outline, in the files.
    Points outer_;               ///< In the files.
    std::vector<Points> inner_;
    std::vector<DrawnHole> drawn_; ///< In the files.
    Copper shapes_;              ///< Of the layer that is read, in the file.
};

} // namespace

std::variant<ImportedBoard, LayerNote> import_board(const BoardLayers &layers, Units units) { return Import(layers, units).read(); }

std::vector<std::pair<double, std::size_t>> hole_sizes(const MilledBoard &board) {
    std::map<long, std::size_t> sizes; // in steps of 0.01 mm
    for (const auto &hole : board.form.holes)
        ++sizes[std::lround(200 * hole.shape.radius)];
    std::vector<std::pair<double, std::size_t>> all;
    for (const auto &[size, count] : sizes)
        all.emplace_back(static_cast<double>(size) / 100, count);
    return all;
}

} // namespace core::cam
