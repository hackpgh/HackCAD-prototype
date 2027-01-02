/**
 * @file
 * Outlines of DXF files (R-FEAT-027 C1, C2, C7): the lines and curves of the model space, blocks included, by the DXF reference of
 * AutoCAD. Text files only.
 */
#include "core/artwork/colour.h"
#include "core/artwork/drawing.h"
#include "core/artwork/numbers.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <map>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::artwork {

using kernel::Bezier;
using kernel::Outline;
using kernel::Point2;

namespace {

constexpr int MOST_BLOCKS_IN_BLOCKS = 8;
constexpr std::size_t MOST_PAIRS = 50'000'000; ///< Lines looked at, those of blocks counted each time.
constexpr double RADIANS = std::numbers::pi / 180;

/** One value with its code. */
struct Pair {
    int code = -1;
    std::string_view value;
};

/** Goes through a DXF text. */
class Pairs {
  public:
    explicit Pairs(std::string_view text) : rest_(text) {}
    /** Steps to the next pair; false at the end or at a code that is not a number. */
    bool next() {
        std::string_view code;
        if (!line(code) || !line(pair_.value))
            return false;
        const auto number = whole_number(code);
        damaged_ = !number || *number != std::floor(*number) || std::abs(*number) > 10'000;
        pair_.code = damaged_ ? -1 : static_cast<int>(*number);
        return !damaged_;
    }
    [[nodiscard]] const Pair &now() const { return pair_; }
    [[nodiscard]] bool is(int code, std::string_view value) const { return pair_.code == code && pair_.value == value; }
    [[nodiscard]] bool damaged() const { return damaged_; }

  private:
    bool line(std::string_view &to) {
        if (rest_.empty())
            return false;
        const auto end = std::min(rest_.find('\n'), rest_.size());
        to = rest_.substr(0, end);
        rest_.remove_prefix(std::min(end + 1, rest_.size()));
        const auto from = to.find_first_not_of(" \t\r");
        to = from == std::string_view::npos ? std::string_view{} : to.substr(from, to.find_last_not_of(" \t\r") - from + 1);
        return true;
    }
    std::string_view rest_;
    Pair pair_;
    bool damaged_ = false;
};

/** An entity with its values. */
struct Item {
    std::string_view type;
    std::vector<Pair> values;

    [[nodiscard]] std::string_view text(int code) const {
        const auto found = std::ranges::find(values, code, &Pair::code);
        return found == values.end() ? std::string_view{} : found->value;
    }
    [[nodiscard]] double number(int code, double otherwise = 0) const { return whole_number(text(code)).value_or(otherwise); }
    [[nodiscard]] int flags(int code) const { return static_cast<int>(std::clamp(number(code), -1e6, 1e6)); }
    [[nodiscard]] Point2 point(int code) const { return {number(code), number(code + 10)}; }
    [[nodiscard]] std::vector<double> all(int code) const {
        std::vector<double> found;
        for (const auto &pair : values)
            if (pair.code == code)
                found.push_back(whole_number(pair.value).value_or(0));
        return found;
    }
    /** Points of a list, each begun by its x. */
    [[nodiscard]] std::vector<Point2> points(int code) const {
        std::vector<Point2> found;
        for (const auto &pair : values)
            if (pair.code == code)
                found.push_back({whole_number(pair.value).value_or(0), 0});
            else if (pair.code == code + 10 && !found.empty())
                found.back().y = whole_number(pair.value).value_or(0);
        return found;
    }
};

struct Corner {
    Point2 at;
    double bulge = 0; ///< The tangent of a quarter of the angle of the arc to the next corner.
};

Outline polyline(const std::vector<Corner> &corners, bool closed) {
    Outline line;
    for (std::size_t i = 0; i + (closed ? 0 : 1) < corners.size(); ++i) {
        const auto &a = corners[i].at, &b = corners[(i + 1) % corners.size()].at;
        const double bulge = corners[i].bulge, x = b.x - a.x, y = b.y - a.y;
        if (x == 0 && y == 0)
            continue;
        if (std::abs(bulge) < 1e-9)
            line.push_back(kernel::Line{a, b});
        else
            line.push_back(kernel::Arc{a, {(a.x + b.x) / 2 + y * bulge / 2, (a.y + b.y) / 2 - x * bulge / 2}, b});
    }
    return line;
}

/** A point with its weight multiplied in. */
struct Weighted {
    double x = 0, y = 0, w = 0;
};
Weighted between(const Weighted &a, const Weighted &b, double t) {
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.w + (b.w - a.w) * t};
}
Point2 flat(const Weighted &p) { return {p.x / p.w, p.y / p.w}; }

/** A curve of knots, cut at them into free curves: exact up to the third degree. */
class Spline {
  public:
    Spline(std::size_t degree, std::vector<double> knots, std::vector<Weighted> poles) : degree_(degree), knots_(std::move(knots)), poles_(std::move(poles)) {}

    [[nodiscard]] Outline pieces() const {
        Outline line;
        for (std::size_t span = degree_; span < poles_.size(); ++span) {
            const double a = knots_[span], b = knots_[span + 1];
            if (b - a <= 1e-12 * std::max(1.0, std::abs(b)))
                continue;
            if (degree_ <= 3)
                line.push_back(exact(span, a, b));
            else
                for (int i = 0; i < 8; ++i)
                    line.push_back(close(span, a + (b - a) * i / 8, a + (b - a) * (i + 1) / 8));
        }
        return line;
    }

  private:
    /** The blossom: `ends` of the parameters are b and the others a. */
    [[nodiscard]] Weighted blossom(std::size_t span, double a, double b, std::size_t ends) const {
        std::vector<Weighted> points(poles_.begin() + static_cast<std::ptrdiff_t>(span - degree_), poles_.begin() + static_cast<std::ptrdiff_t>(span + 1));
        for (std::size_t r = 1; r <= degree_; ++r) {
            const double t = r <= ends ? b : a;
            for (std::size_t j = degree_; j >= r; --j) {
                const double low = knots_[span - degree_ + j], high = knots_[span + 1 + j - r];
                points[j] = between(points[j - 1], points[j], high > low ? (t - low) / (high - low) : 0);
            }
        }
        return points[degree_];
    }
    [[nodiscard]] kernel::Curve exact(std::size_t span, double a, double b) const {
        std::array<Weighted, 4> p{};
        for (std::size_t i = 0; i <= degree_; ++i)
            p[i] = blossom(span, a, b, i);
        if (degree_ == 1)
            return kernel::Line{flat(p[0]), flat(p[1])};
        if (degree_ == 2)
            p = {p[0], between(p[0], p[1], 2.0 / 3), between(p[1], p[2], 1.0 / 3), p[2]};
        return Bezier{{flat(p[0]), flat(p[1]), flat(p[2]), flat(p[3])}, {p[0].w, p[1].w, p[2].w, p[3].w}};
    }
    /** A free curve with the ends and the directions of a short part. */
    [[nodiscard]] kernel::Curve close(std::size_t span, double a, double b) const {
        const auto start = blossom(span, a, b, 0), end = blossom(span, a, b, degree_);
        const auto after = blossom(span, a, b, 1), before = blossom(span, a, b, degree_ - 1);
        const auto third = [&](const Weighted &at, const Weighted &next) { // a third of the way along the direction at a point
            const auto p = flat(at);
            const double n = static_cast<double>(degree_) / 3 / at.w;
            return Point2{p.x + n * (next.x - at.x - (next.w - at.w) * p.x), p.y + n * (next.y - at.y - (next.w - at.w) * p.y)};
        };
        return Bezier{{flat(start), third(start, after), third(end, before), flat(end)}};
    }

    std::size_t degree_;
    std::vector<double> knots_;
    std::vector<Weighted> poles_;
};

/** A smooth curve through points, for files that keep nothing else. */
Outline through(const std::vector<Point2> &p) {
    const auto n = p.size();
    if (n < 2)
        return {};
    std::vector<double> h(n - 1);
    for (std::size_t i = 0; i + 1 < n; ++i)
        h[i] = std::max(std::hypot(p[i + 1].x - p[i].x, p[i + 1].y - p[i].y), 1e-9);
    // The slopes of the natural cubic: second derivatives agree at each point and are 0 at the ends.
    std::vector<double> middle(n, 2), upper(n, 0);
    std::vector<Point2> slope(n);
    const auto step = [&](std::size_t i) { return Point2{(p[i + 1].x - p[i].x) / h[i], (p[i + 1].y - p[i].y) / h[i]}; };
    upper[0] = 1;
    slope[0] = {3 * step(0).x, 3 * step(0).y};
    for (std::size_t i = 1; i < n; ++i) {
        const bool last = i + 1 == n;
        const double lower = last ? 1 : h[i] / (h[i - 1] + h[i]);
        upper[i] = last ? 0 : 1 - lower;
        const auto a = step(i - 1), b = last ? Point2{} : step(i);
        slope[i] = {3 * (lower * a.x + upper[i] * b.x), 3 * (lower * a.y + upper[i] * b.y)};
        const double factor = lower / middle[i - 1];
        middle[i] -= factor * upper[i - 1];
        slope[i] = {slope[i].x - factor * slope[i - 1].x, slope[i].y - factor * slope[i - 1].y};
    }
    for (std::size_t i = n; i-- > 0;) {
        const auto after = i + 1 < n ? slope[i + 1] : Point2{};
        slope[i] = {(slope[i].x - upper[i] * after.x) / middle[i], (slope[i].y - upper[i] * after.y) / middle[i]};
    }
    Outline line;
    for (std::size_t i = 0; i + 1 < n; ++i)
        line.push_back(Bezier{{p[i],
                               {p[i].x + slope[i].x * h[i] / 3, p[i].y + slope[i].y * h[i] / 3},
                               {p[i + 1].x - slope[i + 1].x * h[i] / 3, p[i + 1].y - slope[i + 1].y * h[i] / 3},
                               p[i + 1]}});
    return line;
}

class Reader {
  public:
    explicit Reader(std::string_view text) : text_(text) {}

    ReadRuns read() {
        Pairs pairs(text_);
        std::string_view section;
        std::optional<Pairs> entities;
        bool ended = false;
        while (pairs.next()) {
            if (pairs.is(0, "EOF") || pairs.is(0, "SECTION"))
                layer(pairs.now()); // a table without an end keeps its last layer
            if (pairs.is(0, "EOF")) {
                ended = true;
                break;
            }
            if (pairs.is(0, "SECTION")) {
                if (!pairs.next())
                    break;
                section = pairs.now().value;
                if (section == "ENTITIES")
                    entities = pairs;
            } else if (section == "HEADER" && pairs.is(9, "$INSUNITS")) {
                if (pairs.next())
                    units(static_cast<int>(std::clamp(whole_number(pairs.now().value).value_or(0), 0.0, 100.0)));
            } else if (section == "TABLES")
                layer(pairs.now());
            else if (section == "BLOCKS" && pairs.is(0, "BLOCK")) {
                Item head;
                Pairs start = pairs;
                while (pairs.next() && pairs.now().code != 0) {
                    head.values.push_back(pairs.now());
                    start = pairs;
                }
                blocks_.emplace(head.text(2), Block{start, head.point(10), (head.flags(70) & (4 | 8)) != 0});
                if (pairs.is(0, "BLOCK") || pairs.is(0, "ENDSEC"))
                    section = {};
            }
        }
        if (pairs.damaged() || !ended)
            return Refusal{entities || !section.empty() ? "This DXF file is damaged or ends too early." : "This is not a DXF file, or it is damaged."};
        if (entities)
            if (auto why = walk(*entities, {unit_, 0, 0, unit_, 0, 0}, 0))
                return std::move(*why);
        return std::move(runs_);
    }

  private:
    struct Block {
        Pairs start;
        Point2 base;
        bool elsewhere = false; ///< Its content is in another file.
    };
    struct Layer {
        std::string_view name;
        bool hidden = false;
        std::string colour, rgb;
    };
    /** What an INSERT gives to the entities of its block that leave their colour to it. */
    struct Around {
        std::string colour, layer;
    };

    void units(int code) {
        static const std::map<int, double> UNITS{{1, 25.4}, {2, 304.8},    {4, 1},      {5, 10},   {6, 1000},
                                                 {8, 25.4e-6}, {9, 0.0254}, {10, 914.4}, {13, 1e-3}, {14, 100}};
        const auto unit = UNITS.find(code);
        runs_.has_units = unit != UNITS.end();
        unit_ = runs_.has_units ? unit->second : 1;
    }

    /** Layers that are switched off or frozen are not drawn. Their codes come in any order, so a layer is kept at its end. */
    void layer(const Pair &pair) {
        if (pair.code == 0) {
            if (layer_) {
                if (layer_->hidden)
                    hidden_.insert(layer_->name);
                colours_.emplace(layer_->name, layer_->rgb.empty() ? layer_->colour : layer_->rgb);
            }
            layer_.reset();
            if (pair.value == "LAYER")
                layer_.emplace();
        } else if (!layer_)
            return;
        else if (pair.code == 2)
            layer_->name = pair.value;
        else if (pair.code == 62) {
            layer_->hidden |= pair.value.starts_with('-');
            layer_->colour = numbered(pair.value);
        } else if (pair.code == 420)
            layer_->rgb = mixed(pair.value);
        else if (pair.code == 70)
            layer_->hidden |= static_cast<int>(std::clamp(whole_number(pair.value).value_or(0), -1e6, 1e6)) % 2 == 1;
    }

    /** A colour by its number, which each program may show a little differently. */
    static std::string numbered(std::string_view value) { return "colour " + std::to_string(static_cast<int>(std::abs(std::clamp(whole_number(value).value_or(0), -1e6, 1e6)))); }
    /** A colour by its red, green and blue. */
    static std::string mixed(std::string_view value) { return text_of({.rgb = static_cast<unsigned>(std::clamp(whole_number(value).value_or(0), 0.0, 16'777'215.0))}); }

    /** How an entity is painted: by itself, by its layer or by the INSERT around it. Empty when the file does not say it. */
    // trace: R-CAM-035.C12
    [[nodiscard]] std::string colour_of(const Item &item) const {
        if (const auto rgb = item.text(420); !rgb.empty())
            return mixed(rgb);
        const auto number = item.text(62);
        const int colour = number.empty() ? 256 : item.flags(62);
        if (colour == 0)
            return around_.colour;
        if (colour != 256)
            return numbered(number);
        return layer_colour(item);
    }
    [[nodiscard]] std::string layer_colour(const Item &item) const {
        const auto layer = item.text(8);
        if (is_in_block_ && layer == "0")
            return around_.layer;
        const auto found = colours_.find(layer);
        return found == colours_.end() ? std::string() : found->second;
    }

    /** Reads entities up to the end of the section or block. */
    std::optional<Refusal> walk(Pairs pairs, const Move &move, int depth) {
        Item item;
        std::vector<Corner> corners; // of a POLYLINE, whose VERTEX entities follow it
        std::optional<Item> line;
        const auto finish = [&]() -> std::optional<Refusal> {
            if (item.type == "VERTEX" && line) {
                if (!(item.flags(70) & 16)) // not a point that only pulls the curve
                    corners.push_back({item.point(10), item.number(42)});
                std::ranges::copy_if(item.values, std::back_inserter(line->values), [](const auto &pair) { return pair.code == 40 || pair.code == 41; }); // its width there
                return std::nullopt;
            }
            if (line && !item.type.empty()) {
                if (!shown(*line))
                    hidden(*line, move, corners.empty() ? std::nullopt : std::optional(corners.front().at));
                else if (line->flags(70) & (16 | 64))
                    unread("POLYLINE as a mesh", *line, move, true, corners.empty() ? Point2{} : corners.front().at);
                else {
                    colour_ = colour_of(*line);
                    take(polyline(std::exchange(corners, {}), line->flags(70) & 1), *line, move);
                }
                line.reset();
                corners.clear();
            }
            if (item.type == "POLYLINE") {
                line = item;
                return std::nullopt;
            }
            return entity(item, move, depth);
        };
        while (pairs.next()) {
            if (++pairs_ > MOST_PAIRS)
                return Refusal{"This drawing is too large: it repeats its parts too often."};
            if (pairs.now().code != 0) {
                item.values.push_back(pairs.now());
                continue;
            }
            if (auto why = finish())
                return why;
            if (runs_.curves > MOST_CURVES)
                return too_many_curves();
            item.type = pairs.now().value;
            item.values.clear();
            if (item.type == "ENDSEC" || item.type == "ENDBLK")
                break;
        }
        return std::nullopt;
    }

    [[nodiscard]] bool shown(const Item &item) const { return item.flags(60) != 1 && item.flags(67) != 1 && item.text(8) != "DEFPOINTS" && !hidden_.contains(item.text(8)); }

    /** Flat entities may be drawn from below, which mirrors them; others in space are left out. */
    static std::optional<Move> seen(const Item &item) {
        if (std::abs(item.number(210)) > 1e-6 || std::abs(item.number(220)) > 1e-6)
            return std::nullopt;
        return Move{item.number(230, 1) < 0 ? -1.0 : 1.0, 0, 0, 1, 0, 0};
    }

    /** Names an entity that is not read as it is drawn. @param area whether it may be one @param at a point of it, when its first is none */
    Unread &unread(std::string what, const Item &item, const Move &move, bool area, std::optional<Point2> at = {}) {
        const auto first = at ? *at : item.point(10);
        return add_unread(runs_.unread, what.substr(0, 60), move.after(seen(item).value_or(Move{})).of(first), area);
    }
    static bool is_nothing(const Item &item) {
        static const std::set<std::string_view> NOTHING{"SEQEND", "VERTEX", "VIEWPORT", "ENDSEC", "ENDBLK", "BLOCK"}; // no drawing of their own
        return NOTHING.contains(item.type);
    }
    /** A point of an entity that does not begin with one. */
    static std::optional<Point2> place_of(const Item &item) {
        const auto points = item.points(10);
        const bool raised = item.type == "HATCH" || item.type == "MPOLYGON"; // their first point is only a height
        return raised && points.size() > 1 ? std::optional(points[1]) : std::nullopt;
    }

    /** Names what the file has and does not show. */
    // trace: R-FEAT-027.C11
    void hidden(const Item &item, const Move &move, std::optional<Point2> at = {}) {
        const bool marks = item.type == "POINT" && item.text(8) == "DEFPOINTS"; // those of dimensions
        const bool unseen = item.type == "ATTDEF" || (item.type == "ATTRIB" && (item.flags(70) & 1));
        if (is_nothing(item) || marks || unseen)
            return;
        const std::string type(item.type.substr(0, 40));
        unread(item.flags(67) == 1 ? type + " on a paper layout" : "hidden " + type, item, move, false, at ? at : place_of(item)).hidden = true;
    }

    /** What HackCAD has no outline for. */
    void other(const Item &item, const Move &move, int depth) {
        // Words, measures and marks: lines or letters, but never copper.
        static const std::set<std::string_view> MARKS{"DIMENSION", "ARC_DIMENSION", "LARGE_RADIAL_DIMENSION", "LEADER", "MLEADER", "MULTILEADER", "TOLERANCE", "POINT", "RAY", "XLINE", "LIGHT", "ACAD_TABLE"};
        if (is_nothing(item))
            return;
        if (item.type == "ATTRIB" || item.type == "ATTDEF") { // an ATTDEF in a block is only the place of the ATTRIB
            runs_.texts += (item.flags(70) & 1) == 0 && (item.type == "ATTRIB" || depth == 0);
            return;
        }
        unread(std::string(item.type), item, move, !MARKS.contains(item.type), place_of(item));
    }

    /** A filled shape with three or four corners, of which the last two are the wrong way round. */
    void solid(const Item &item, const Move &move) {
        const auto side = seen(item);
        if (!side)
            return static_cast<void>(unread(std::string(item.type) + " that is not flat", item, move, true));
        const auto third = item.point(12), fourth = item.all(13).empty() ? third : item.point(13);
        const auto line = moved(polyline({{item.point(10)}, {item.point(11)}, {fourth}, {third}}, true), move.after(*side));
        if (line.empty())
            return;
        runs_.curves += line.size();
        runs_.inks.push_back({.lines = {line}, .filled = true, .colour = colour_});
        runs_.filled.push_back({line});
        runs_.rules.push_back(Inside::any_direction);
    }

    /** The width of a polyline that has one and the same everywhere; nothing when it changes. */
    static std::optional<double> width_of(const Item &item) {
        if (item.type != "LWPOLYLINE" && item.type != "POLYLINE")
            return 0;
        double all = item.type == "LWPOLYLINE" ? item.number(43) : item.number(40);
        bool first = true;
        for (const auto &pair : item.values)
            if (pair.code == 40 || pair.code == 41) {
                const double width = whole_number(pair.value).value_or(0);
                if (!std::exchange(first, false) && width != all)
                    return std::nullopt;
                all = width;
            }
        return all;
    }

    void take(const Outline &line, const Item &item, const Move &move) {
        if (line.empty())
            return;
        const auto side = seen(item);
        if (!side)
            return static_cast<void>(unread(std::string(item.type) + " that is not flat", item, move, true));
        const auto width = width_of(item);
        put(line, move.after(*side), width.value_or(0));
        if (!width)
            runs_.inks.back().line = Ink::Line::changing;
    }
    /** @param width of the line before it is moved; 0 when it has none */
    void put(const Outline &line, const Move &move, double width = 0) {
        runs_.lines.push_back(moved(line, move));
        runs_.inks.push_back({.lines = {runs_.lines.back()}, .width = width > 0 ? width * move.scale() : 0, .colour = colour_, .line = width > 0 && stretches(move) ? Ink::Line::stretched : Ink::Line::even});
        runs_.curves += runs_.lines.back().size();
    }

    std::optional<Refusal> entity(const Item &item, const Move &move, int depth) {
        if (item.type.empty())
            return std::nullopt;
        if (!shown(item)) {
            hidden(item, move);
            return std::nullopt;
        }
        colour_ = colour_of(item);
        if (item.type == "LINE") {
            if (const auto a = item.point(10), b = item.point(11); a.x != b.x || a.y != b.y)
                put({kernel::Line{a, b}}, move);
        } else if (item.type == "CIRCLE" || item.type == "ARC") {
            const double radius = item.number(40);
            double by = 360;
            if (item.type == "ARC") {
                by = std::fmod(item.number(51) - item.number(50), 360);
                by = by <= 0 ? by + 360 : by;
            }
            if (radius > 0)
                take({as_curve({item.point(10), radius, item.number(50) * RADIANS, by * RADIANS})}, item, move);
        } else if (item.type == "ELLIPSE")
            ellipse(item, move);
        else if (item.type == "LWPOLYLINE") {
            std::vector<Corner> corners;
            for (const auto &pair : item.values) {
                const double value = whole_number(pair.value).value_or(0);
                if (pair.code == 10)
                    corners.push_back({{value, 0}, 0});
                else if (pair.code == 20 && !corners.empty())
                    corners.back().at.y = value;
                else if (pair.code == 42 && !corners.empty())
                    corners.back().bulge = value;
            }
            take(polyline(corners, item.flags(70) & 1), item, move);
        } else if (item.type == "SPLINE")
            return spline(item, move);
        else if (item.type == "INSERT")
            return block(item, move, depth);
        else if (item.type == "TEXT" || item.type == "MTEXT")
            ++runs_.texts;
        else if (item.type == "SOLID" || item.type == "TRACE")
            solid(item, move);
        else
            other(item, move, depth);
        return std::nullopt;
    }

    void ellipse(const Item &item, const Move &move) {
        const auto centre = item.point(10), major = item.point(11);
        const double ratio = item.number(40), side = item.number(230, 1) < 0 ? -1 : 1;
        if (!(ratio > 0) || (major.x == 0 && major.y == 0))
            return;
        if (!seen(item))
            return static_cast<void>(unread("ELLIPSE that is not flat", item, move, true));
        const double from = item.number(41);
        double by = std::fmod(item.number(42, 2 * std::numbers::pi) - from, 2 * std::numbers::pi);
        if (by <= 1e-9)
            by += 2 * std::numbers::pi;
        put({as_curve({{0, 0}, 1, from, by})}, move.after({major.x, major.y, -major.y * ratio * side, major.x * ratio * side, centre.x, centre.y}));
    }

    std::optional<Refusal> spline(const Item &item, const Move &move) {
        const auto points = item.points(10);
        if (points.empty()) {
            if (const auto line = through(item.points(11)); !line.empty())
                put(line, move);
            return std::nullopt;
        }
        const auto knots = item.all(40), weights = item.all(41);
        const double degree = item.number(71, 3);
        const auto fault = Refusal{"This DXF file is damaged: one of its curves cannot be read."};
        if (!(degree >= 1 && degree <= 15) || points.size() <= static_cast<std::size_t>(degree) || knots.size() != points.size() + static_cast<std::size_t>(degree) + 1 ||
            !std::ranges::is_sorted(knots) || (!weights.empty() && weights.size() != points.size()))
            return fault;
        std::vector<Weighted> poles;
        for (std::size_t i = 0; i < points.size(); ++i) {
            const double w = weights.empty() ? 1 : weights[i];
            if (!(w > 0))
                return fault;
            poles.push_back({points[i].x * w, points[i].y * w, w});
        }
        if (const auto line = Spline(static_cast<std::size_t>(degree), knots, std::move(poles)).pieces(); !line.empty())
            put(line, move);
        return std::nullopt;
    }

    std::optional<Refusal> block(const Item &item, const Move &move, int depth) {
        const auto found = blocks_.find(item.text(2));
        const auto side = seen(item);
        if (found == blocks_.end() || found->second.elsewhere || !side) {
            unread(side ? "INSERT of a missing block" : "INSERT that is not flat", item, move, true);
            return std::nullopt;
        }
        if (depth >= MOST_BLOCKS_IN_BLOCKS)
            return Refusal{"This DXF file has too many blocks inside each other."};
        const auto turn = move.after(*side).after(turned(item.number(50), item.point(10)));
        const Move own{item.number(41, 1), 0, 0, item.number(42, 1), 0, 0};
        const auto outside = std::exchange(around_, {colour_, layer_colour(item)});
        const bool was_in_block = std::exchange(is_in_block_, true);
        const int columns = std::max(item.flags(70), 1), rows = std::max(item.flags(71), 1);
        for (int row = 0; row < rows; ++row)
            for (int column = 0; column < columns; ++column) {
                if (++copies_ > MOST_CURVES)
                    return too_many_curves();
                const auto here = turn.after({1, 0, 0, 1, column * item.number(44), row * item.number(45)}).after(own);
                if (auto why = walk(found->second.start, here.after({1, 0, 0, 1, -found->second.base.x, -found->second.base.y}), depth + 1))
                    return why;
            }
        around_ = outside;
        is_in_block_ = was_in_block;
        return std::nullopt;
    }

    std::string_view text_;
    std::map<std::string_view, Block> blocks_;
    std::set<std::string_view> hidden_;
    std::map<std::string_view, std::string> colours_; ///< Of the layers.
    Around around_;
    std::string colour_; ///< Of the entity that is read.
    bool is_in_block_ = false;
    std::optional<Layer> layer_;
    double unit_ = 1;
    Runs runs_{.filled = {}, .rules = {}, .lines = {}, .inks = {}, .has_units = false};
    std::size_t pairs_ = 0, copies_ = 0;
};

} // namespace

ReadRuns read_dxf(std::string_view bytes) {
    if (bytes.starts_with("AutoCAD Binary DXF"))
        return Refusal{"This DXF file is binary. Save it as an ASCII DXF file."};
    if (bytes.starts_with("\xef\xbb\xbf"))
        bytes.remove_prefix(3);
    return Reader(bytes).read();
}

} // namespace core::artwork
