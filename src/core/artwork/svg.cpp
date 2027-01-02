/**
 * @file
 * Outlines of SVG 1.1 and 2 files (R-FEAT-027 C1, C2, C7): shapes, paths, groups, transforms, simple style sheets, and copies of what is in
 * the same file. Scripts, pictures, links and entities are not even looked at.
 */
#include "core/artwork/colour.h"
#include "core/artwork/drawing.h"
#include "core/artwork/numbers.h"
#include "core/exchange/xml_tags.h"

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

using exchange::Tags;
using kernel::Bezier;
using kernel::Line;
using kernel::Outline;
using kernel::Point2;

namespace {

constexpr double UNIT = 25.4 / 96;                  ///< One unit without a name, in mm (C2).
constexpr std::size_t MOST_NESTED = 500;            ///< Groups in groups.
constexpr int MOST_COPIES_IN_COPIES = 8;            ///< `use` of a `use`.
constexpr std::size_t MOST_TAGS = 5'000'000;        ///< Tags looked at, copies counted each time.
constexpr std::size_t MOST_RULES = 20'000;          ///< Rules of style sheets.
constexpr std::size_t MOST_WORK = 200'000'000;      ///< Letters looked at, those of copies and rules each time they are used.
constexpr std::size_t WORK_OF_A_SEARCH = 64;        ///< Finding or using one rule, in letters.
constexpr std::size_t WORK_OF_AN_ATTRIBUTE = 16;    ///< Stepping over it for each one that is looked for, in letters.

std::string_view trimmed(std::string_view text) {
    const auto from = text.find_first_not_of(" \t\r\n");
    return from == std::string_view::npos ? std::string_view{} : text.substr(from, text.find_last_not_of(" \t\r\n") - from + 1);
}

/** Steps over spaces and commas. */
void skip(std::string_view &text) { text.remove_prefix(std::min(text.find_first_not_of(" \t\r\n,"), text.size())); }

std::optional<double> next_number(std::string_view &text) {
    skip(text);
    return take_number(text);
}

std::vector<double> numbers_in(std::string_view text) {
    std::vector<double> all;
    while (const auto value = next_number(text))
        all.push_back(*value);
    return all;
}

/** A length in units of the file, of which 96 are an inch, and whether it names a unit of the real world. */
struct Length {
    double value = 0;
    bool real = false;
};
std::optional<Length> length_of(std::string_view text) {
    text = trimmed(text);
    const auto value = take_number(text);
    if (!value)
        return std::nullopt;
    static const std::map<std::string_view, double> UNITS{{"mm", 96 / 25.4}, {"cm", 960 / 25.4}, {"in", 96}, {"pt", 96.0 / 72}, {"pc", 16}, {"Q", 24 / 25.4}};
    if (text.empty() || text == "px")
        return Length{*value, false};
    if (const auto unit = UNITS.find(text); unit != UNITS.end())
        return Length{*value * unit->second, true};
    return std::nullopt; // % and em
}
double number_of(std::string_view text, double otherwise = 0) {
    const auto length = length_of(text);
    return length ? length->value : otherwise;
}

/** How an element is drawn, as far as it matters here. */
struct Style {
    bool filled = true, stroked = false, shown = true;
    Inside rule = Inside::any_direction;
    double width = 1; ///< Of the line, before the element is moved.
    Ink::End end = Ink::End::flat;
    bool round_corners = false;
    double fill_alpha = 1, line_alpha = 1;         ///< `fill-opacity` and `stroke-opacity`.
    std::string_view fill = "black", line = "black", colour = "black"; ///< As the file writes them; the last is `currentColor`.
    bool dashed = false, marked = false, faint = false;
    bool clipped = false, masked = false, filtered = false; ///< By this element itself.
    bool away = false, clear = false;                       ///< `display: none`, and no opacity at all.
    bool screen_wide = false;                               ///< Its line keeps its width on the screen, whatever scale it is under.
    unsigned held = 0;                                      ///< Properties that an `!important` set, by their place in PROPERTIES.
};
constexpr std::array<std::string_view, 21> PROPERTIES{"color", "fill", "stroke", "stroke-width", "stroke-linecap", "stroke-linejoin", "fill-rule", "visibility", "display", "opacity", "fill-opacity", "stroke-opacity",
                                                      "stroke-dasharray", "marker", "marker-start", "marker-mid", "marker-end", "clip-path", "mask", "filter", "vector-effect"};

/** The name in `url(#name)`, `url` for something in another file, and nothing for a colour. */
std::string_view id_of(std::string_view paint) {
    if (!paint.starts_with("url("))
        return {};
    auto name = paint.substr(4, paint.find(')') - 4);
    const auto from = name.find('#');
    if (from == std::string_view::npos)
        return "url";
    name.remove_prefix(from + 1);
    return name.substr(0, name.find_first_of("\"' \t"));
}

/** Whether a text is a word of CSS, in which large and small letters are the same. */
bool is_word(std::string_view text, std::string_view word) {
    return std::ranges::equal(text, word, [](char a, char b) { return (a >= 'A' && a <= 'Z' ? a + 32 : a) == b; });
}

/** A piece of a file to be shown: not long, and nothing in it but plain letters. */
std::string quoted(std::string_view text) {
    constexpr std::size_t MOST = 60;
    std::string all(text.substr(0, MOST));
    std::ranges::replace_if(all, [](char c) { return c < ' ' || c > '~'; }, '?');
    return '"' + all + (text.size() > MOST ? "...\"" : "\"");
}

/** What a shape is painted with. */
struct Paint {
    std::optional<Colour> colour; ///< Nothing for a gradient, a pattern and what is not understood.
    std::string_view id;          ///< What it is painted with instead of a colour.
    [[nodiscard]] bool is_white() const { return colour && colour->rgb == 0xffffff; }
    [[nodiscard]] double alpha() const { return colour ? colour->alpha : 1; }
    [[nodiscard]] std::string name() const { return colour ? text_of(*colour) : id.empty() ? "" : "gradient"; }
};
Paint paint_of(std::string_view text, const Style &style) {
    const auto id = id_of(text);
    return {id.empty() ? colour_of(is_word(text, "currentcolor") ? style.colour : text) : std::nullopt, id};
}

void set(Style &style, std::string_view name, std::string_view value) {
    const auto mark = value.find('!');
    const bool important = mark != std::string_view::npos && is_word(trimmed(value.substr(mark + 1)), "important");
    value = trimmed(value.substr(0, mark));
    const auto property = std::ranges::find(PROPERTIES, name);
    if (value.empty() || property == PROPERTIES.end())
        return;
    const unsigned bit = 1U << static_cast<unsigned>(property - PROPERTIES.begin());
    if ((style.held & bit) && !important)
        return;
    style.held |= important ? bit : 0;
    if (value == "inherit")
        return;
    if (name == "fill") {
        style.filled = !is_word(value, "none");
        style.fill = value;
    } else if (name == "stroke") {
        style.stroked = !is_word(value, "none");
        style.line = value;
    } else if (name == "color") {
        if (!is_word(value, "currentcolor"))
            style.colour = value;
    } else if (name == "stroke-width")
        style.width = std::max(0.0, number_of(value, style.width));
    else if (name == "stroke-linecap")
        style.end = value == "round" ? Ink::End::round : value == "square" ? Ink::End::square : Ink::End::flat;
    else if (name == "stroke-linejoin")
        style.round_corners = value != "miter";
    else if (name == "fill-rule")
        style.rule = value == "evenodd" ? Inside::every_second : Inside::any_direction;
    else if (name == "visibility")
        style.shown = value == "visible";
    else if (name == "display")
        style.away = value == "none";
    else if (name == "opacity") {
        style.clear = alpha_of(value) == 0;
        style.faint = style.faint || alpha_of(value) < 1;
    } else if (name == "fill-opacity")
        style.fill_alpha = alpha_of(value);
    else if (name == "stroke-opacity")
        style.line_alpha = alpha_of(value);
    else if (name == "stroke-dasharray")
        style.dashed = std::ranges::any_of(numbers_in(value), [](double length) { return length > 0; });
    else if (name.starts_with("marker"))
        style.marked = value != "none";
    else if (name == "clip-path")
        style.clipped = value != "none";
    else if (name == "mask")
        style.masked = value != "none";
    else if (name == "filter")
        style.filtered = value != "none";
    else if (name == "vector-effect")
        style.screen_wide = value.find("non-scaling-stroke") != std::string_view::npos;
}

void set_all(Style &style, std::string_view declarations) {
    while (!declarations.empty()) {
        const auto end = std::min(declarations.find(';'), declarations.size());
        const auto one = declarations.substr(0, end);
        if (const auto colon = one.find(':'); colon != std::string_view::npos)
            set(style, trimmed(one.substr(0, colon)), one.substr(colon + 1));
        declarations.remove_prefix(std::min(end + 1, declarations.size()));
    }
}

Move transform_of(std::string_view text) {
    Move all;
    while (true) {
        skip(text);
        const auto open = text.find('('), close = text.find(')');
        if (open == std::string_view::npos || close == std::string_view::npos || close < open)
            return all;
        const auto name = trimmed(text.substr(0, open));
        auto n = numbers_in(text.substr(open + 1, close - open - 1));
        text.remove_prefix(close + 1);
        const auto count = n.size();
        n.resize(std::max<std::size_t>(count, 6));
        Move one;
        if (name == "matrix" && count == 6)
            one = {n[0], n[1], n[2], n[3], n[4], n[5]};
        else if (name == "translate")
            one = {1, 0, 0, 1, n[0], n[1]};
        else if (name == "scale")
            one = {n[0], 0, 0, count > 1 ? n[1] : n[0], 0, 0};
        else if (name == "rotate")
            one = turned(n[0], {n[1], n[2]}).after({1, 0, 0, 1, -n[1], -n[2]});
        else if (name == "skewX")
            one.c = std::tan(n[0] * std::numbers::pi / 180);
        else if (name == "skewY")
            one.b = std::tan(n[0] * std::numbers::pi / 180);
        all = all.after(one);
    }
}

/** From the units of a view box to a place of a width and height. */
Move view_move(const Tags &tag, double width, double height) {
    const auto box = numbers_in(tag.value("viewBox"));
    if (box.size() != 4 || box[2] <= 0 || box[3] <= 0)
        return {};
    double x = width / box[2], y = height / box[3];
    if (const auto keep = tag.value("preserveAspectRatio"); !trimmed(keep).starts_with("none"))
        x = y = keep.find("slice") != std::string_view::npos ? std::max(x, y) : std::min(x, y);
    return {x, 0, 0, y, (width - box[2] * x) / 2 - box[0] * x, (height - box[3] * y) / 2 - box[1] * y};
}

/** The lines of one element in its own units. */
class Pen {
  public:
    void to(const Point2 &point) {
        if (point.x != at.x || point.y != at.y)
            run_.push_back(Line{at, point});
        else
            stayed_ = true;
        at = point;
    }
    void curve(const Point2 &a, const Point2 &b, const Point2 &end) {
        run_.push_back(Bezier{{at, a, b, end}});
        at = end;
    }
    /** An arc of an ellipse, by the end it runs to, as section F.6 of SVG 1.1 works it out. */
    void arc(double rx, double ry, double degrees, bool large, bool sweep, const Point2 &end) {
        rx = std::abs(rx);
        ry = std::abs(ry);
        if (rx == 0 || ry == 0 || (end.x == at.x && end.y == at.y))
            return to(end);
        const double angle = degrees * std::numbers::pi / 180, c = std::cos(angle), s = std::sin(angle);
        const double dx = (at.x - end.x) / 2, dy = (at.y - end.y) / 2;
        const double x = (c * dx + s * dy) / rx, y = (-s * dx + c * dy) / ry; // half the chord on a circle of radius 1
        const double half = x * x + y * y;
        const double grown = std::max(1.0, std::sqrt(half));
        rx *= grown;
        ry *= grown;
        const double unit = half / (grown * grown);
        const double off = std::sqrt(std::max(0.0, (1 - unit) / unit)) * (large == sweep ? -1 : 1);
        const double cx = off * y / grown, cy = -off * x / grown;
        const double from = std::atan2(y / grown - cy, x / grown - cx), until = std::atan2(-y / grown - cy, -x / grown - cx);
        double by = until - from;
        if (sweep && by < 0)
            by += 2 * std::numbers::pi;
        if (!sweep && by > 0)
            by -= 2 * std::numbers::pi;
        const Move move{rx * c, rx * s, -ry * s, ry * c, (at.x + end.x) / 2 + rx * c * cx - ry * s * cy, (at.y + end.y) / 2 + rx * s * cx + ry * c * cy};
        add_moved(run_, as_curve({{0, 0}, 1, from, by}), move);
        at = end;
    }
    void circle(const Move &move) {
        end();
        add_moved(run_, kernel::Circle{{0, 0}, 1}, move);
        end();
    }
    void start(const Point2 &point) {
        end();
        at = first = point;
    }
    void close() {
        to(first);
        end();
    }
    void end() {
        if (!run_.empty())
            runs.push_back(std::exchange(run_, {}));
        else if (stayed_)
            dots.push_back(at);
        stayed_ = false;
    }
    [[nodiscard]] std::size_t size() const { return run_.size(); }
    Point2 at, first;
    std::vector<Outline> runs;
    std::vector<Point2> dots; ///< Lines without length, of which only the ends are seen.
    bool damaged = false;     ///< Whether it ended at a mistake, and not at the end of its text.

  private:
    Outline run_;
    bool stayed_ = false;
};

/** The path data of section 8.3. At a mistake the path ends there, as browsers do it, and is damaged. */
void path(Pen &pen, std::string_view text) {
    if (trimmed(text) == "none")
        return;
    char command = 0, before = 0;
    Point2 control; // of the curve before, for S and T
    std::size_t curves = 0;
    while (curves++ <= MOST_CURVES + 1) {
        skip(text);
        pen.damaged = !text.empty();
        if (text.empty())
            break;
        const bool letter = (text[0] >= 'a' && text[0] <= 'z') || (text[0] >= 'A' && text[0] <= 'Z');
        if (letter) {
            command = text[0];
            text.remove_prefix(1);
        } else if (command == 'M' || command == 'm')
            command = command == 'M' ? 'L' : 'l';
        else if (command == 0 || command == 'z' || command == 'Z')
            break;
        const bool relative = command >= 'a';
        const char kind = relative ? command : static_cast<char>(command + 32);
        const Point2 origin = relative ? pen.at : Point2{};
        std::array<double, 7> n{};
        static const std::map<char, std::size_t> COUNTS{{'m', 2}, {'l', 2}, {'h', 1}, {'v', 1}, {'c', 6}, {'s', 4}, {'q', 4}, {'t', 2}, {'a', 7}, {'z', 0}};
        const auto count = COUNTS.find(kind);
        if (count == COUNTS.end() || (before == 0 && kind != 'm'))
            break;
        bool whole = true;
        for (std::size_t i = 0; i < count->second && whole; ++i) {
            if (kind == 'a' && (i == 3 || i == 4)) { // flags may stand without a space
                skip(text);
                whole = !text.empty() && (text[0] == '0' || text[0] == '1');
                if (whole) {
                    n[i] = text[0] - '0';
                    text.remove_prefix(1);
                }
            } else if (const auto value = next_number(text))
                n[i] = *value;
            else
                whole = false;
        }
        if (!whole)
            break;
        const auto point = [&](std::size_t i) { return Point2{origin.x + n[i], origin.y + n[i + 1]}; };
        const auto mirrored = [&](bool like) { return like ? Point2{2 * pen.at.x - control.x, 2 * pen.at.y - control.y} : pen.at; };
        const auto square = [&](const Point2 &by, const Point2 &end) { // a curve with one control point
            const auto from = pen.at;
            pen.curve({from.x + (by.x - from.x) * 2 / 3, from.y + (by.y - from.y) * 2 / 3}, {end.x + (by.x - end.x) * 2 / 3, end.y + (by.y - end.y) * 2 / 3}, end);
            control = by;
        };
        switch (kind) {
        case 'm': pen.start(point(0)); break;
        case 'l': pen.to(point(0)); break;
        case 'h': pen.to({origin.x + n[0], pen.at.y}); break;
        case 'v': pen.to({pen.at.x, origin.y + n[0]}); break;
        case 'c':
            control = point(2);
            pen.curve(point(0), control, point(4));
            break;
        case 's': {
            const auto a = mirrored(before == 'c' || before == 's');
            control = point(0);
            pen.curve(a, control, point(2));
            break;
        }
        case 'q': square(point(0), point(2)); break;
        case 't': square(mirrored(before == 'q' || before == 't'), point(0)); break;
        case 'a': pen.arc(n[0], n[1], n[2], n[3] != 0, n[4] != 0, point(5)); break;
        default: pen.close(); break;
        }
        before = kind;
    }
    pen.end();
}

/** The lines of a shape; nothing for another element. */
bool draw(Pen &pen, const Tags &tag) {
    const auto name = tag.name();
    const auto n = [&](std::string_view value) { return number_of(tag.value(value)); };
    if (name == "path")
        path(pen, tag.value("d"));
    else if (name == "line") {
        pen.start({n("x1"), n("y1")});
        pen.to({n("x2"), n("y2")});
        pen.end();
    } else if (name == "polyline" || name == "polygon") {
        auto points = tag.value("points");
        for (bool first = true;; first = false) {
            const auto x = next_number(points), y = x ? next_number(points) : std::nullopt;
            if (!y || pen.size() > MOST_CURVES) {
                pen.damaged = x || !points.empty();
                break;
            }
            first ? pen.start({*x, *y}) : pen.to({*x, *y});
        }
        name == "polygon" ? pen.close() : pen.end();
    } else if (name == "circle" || name == "ellipse") {
        const double rx = name == "circle" ? n("r") : n("rx"), ry = name == "circle" ? rx : n("ry");
        if (rx > 0 && ry > 0)
            pen.circle({rx, 0, 0, ry, n("cx"), n("cy")});
    } else if (name == "rect") {
        const double x = n("x"), y = n("y"), w = n("width"), h = n("height");
        if (w <= 0 || h <= 0)
            return true;
        double rx = number_of(tag.value("rx"), -1), ry = number_of(tag.value("ry"), -1);
        rx = rx < 0 ? std::max(ry, 0.0) : rx;
        ry = ry < 0 ? rx : ry;
        rx = std::min(rx, w / 2);
        ry = std::min(ry, h / 2);
        pen.start({x + rx, y});
        pen.to({x + w - rx, y});
        pen.arc(rx, ry, 0, false, true, {x + w, y + ry});
        pen.to({x + w, y + h - ry});
        pen.arc(rx, ry, 0, false, true, {x + w - rx, y + h});
        pen.to({x + rx, y + h});
        pen.arc(rx, ry, 0, false, true, {x, y + h - ry});
        pen.to({x, y + ry});
        pen.arc(rx, ry, 0, false, true, {x + rx, y});
        pen.close();
    } else
        return false;
    return true;
}

class Reader {
  public:
    explicit Reader(std::string_view text) : text_(text) {}

    ReadRuns read() {
        Tags root(text_);
        if (!root.next() || root.name() != "svg" || root.closes())
            return Refusal{"This is not an SVG file, or it is damaged."};
        sheets_outside();
        if (auto why = prepare())
            return std::move(*why);
        const auto width = length_of(root.value("width")), height = length_of(root.value("height"));
        const auto box = numbers_in(root.value("viewBox"));
        const bool boxed = box.size() == 4 && box[2] > 0 && box[3] > 0;
        runs_.has_units = width ? width->real : height && height->real;
        // One of the two alone, or neither, goes with the shape of the view box.
        double w = boxed ? box[2] : 100, h = boxed ? box[3] : 100;
        if (width && height && width->value > 0 && height->value > 0) {
            w = width->value;
            h = height->value;
        } else if (width && width->value > 0) {
            h *= width->value / w;
            w = width->value;
        } else if (height && height->value > 0) {
            w *= height->value / h;
            h = height->value;
        }
        const Move to_mm{UNIT, 0, 0, -UNIT, 0, 0};
        if (auto why = walk(root, {to_mm.after(view_move(root, w, h)), {}}, 0))
            return std::move(*why);
        if (work_ > MOST_WORK) // reached at the last element, whose style is not complete
            return too_much_work();
        return std::move(runs_);
    }

  private:
    struct State {
        Move move;
        Style style;
        bool clipped = false, masked = false, filtered = false; ///< By an element around it.
    };

    /** Names style sheets in other files, which stand before the drawing. */
    // trace: R-FEAT-027.C11
    void sheets_outside() {
        auto rest = text_;
        for (auto at = rest.find('<'); at != std::string_view::npos; at = rest.find('<')) {
            rest.remove_prefix(at);
            const bool comment = rest.starts_with("<!--");
            if (!comment && !rest.starts_with("<?") && !rest.starts_with("<!"))
                return;
            if (rest.starts_with("<?xml-stylesheet"))
                add_unread(runs_.unread, "xml-stylesheet", {}, true);
            rest.remove_prefix(std::min(comment ? rest.find("-->") : rest.starts_with("<?") ? rest.find("?>") : 2, rest.size()));
        }
    }

    /** The names and the style sheets of the whole file. */
    std::optional<Refusal> prepare() {
        Tags tags(text_);
        std::size_t depth = 0;
        while (tags.next()) {
            if (tags.closes()) {
                if (depth == 0)
                    return Refusal{"This SVG file is damaged: an element ends that never started."};
                --depth;
                continue;
            }
            if (const auto id = tags.value("id"); !id.empty())
                ids_.emplace(id, tags);
            if (tags.name() == "style" && !tags.is_whole()) {
                const auto sheet = tags.rest().substr(0, tags.rest().find("</"));
                if (!may_look_at(sheet.size()))
                    return too_much_work();
                rules(sheet);
            }
            if (!tags.is_whole() && ++depth > MOST_NESTED)
                return Refusal{"This SVG file has too many groups inside each other."};
        }
        if (tags.damaged() || depth)
            return Refusal{"This SVG file is damaged: it ends too early."};
        return std::nullopt;
    }

    /** Whether a rule names one element, class or ID, which is all that is understood. */
    static bool is_simple(std::string_view selector) {
        return selector.find_first_of(" \t\r\n<>+~:[]{}*@&") == std::string_view::npos && selector.find_first_of(".#", 1) == std::string_view::npos;
    }
    static bool is_about_paint(std::string_view declarations) {
        static constexpr std::array<std::string_view, 10> PAINT{"fill", "stroke", "opacity", "color", "display", "visibility", "clip-path", "mask", "marker", "vector-effect"};
        return std::ranges::any_of(PAINT, [&](std::string_view name) { return declarations.find(name) != std::string_view::npos; });
    }

    /** `.a, path { fill: none }`: names of elements, classes and IDs, each alone. */
    void rules(std::string_view sheet) {
        if (sheet.find("@import") != std::string_view::npos)
            add_unread(runs_.unread, "@import", {}, true);
        while (rules_.size() < MOST_RULES) {
            const auto open = sheet.find('{'), close = sheet.find('}');
            if (open == std::string_view::npos)
                return;
            if (close == std::string_view::npos || close < open) {
                add_unread(runs_.unread, "damaged style sheet", {}, true);
                return;
            }
            auto names = sheet.substr(0, open);
            if (const auto data = names.rfind("CDATA["); data != std::string_view::npos)
                names.remove_prefix(data + 6);
            if (const auto comment = names.rfind("*/"); comment != std::string_view::npos)
                names.remove_prefix(comment + 2);
            const auto declarations = sheet.substr(open + 1, close - open - 1);
            const bool is_plain = declarations.find("/*") == std::string_view::npos;
            while (!names.empty() && rules_.size() < MOST_RULES) {
                const auto end = std::min(names.find(','), names.size());
                const auto one = trimmed(names.substr(0, end));
                rules_.emplace(one, declarations);
                if (!(is_simple(one) && is_plain) && is_about_paint(declarations))
                    add_unread(runs_.unread, "rule of a style sheet " + quoted(one), {}, true);
                names.remove_prefix(std::min(end + 1, names.size()));
            }
            sheet.remove_prefix(close + 1);
        }
        if (sheet.find('{') != std::string_view::npos)
            add_unread(runs_.unread, "rules of style sheets after the first 20,000", {}, true);
    }

    /** Counts the work for some letters more; false when it is too much. */
    bool may_look_at(std::size_t letters) {
        work_ += letters;
        return work_ <= MOST_WORK;
    }
    static Refusal too_much_work() { return {"This drawing takes too long to read: its style sheet is too large, or it repeats its parts too often."}; }

    void apply(Style &style, const std::string &selector) {
        const auto [from, to] = rules_.equal_range(selector);
        bool may = may_look_at(WORK_OF_A_SEARCH);
        for (auto rule = from; rule != to && may; ++rule) {
            may = may_look_at(WORK_OF_A_SEARCH + rule->second.size());
            set_all(style, rule->second);
        }
    }

    /** The style of an element inside another; false when it is not shown at all. */
    bool styled(Style &style, const Tags &tag) {
        style.clipped = style.masked = style.filtered = style.away = style.clear = style.screen_wide = false;
        for (const auto name : PROPERTIES)
            set(style, name, tag.value(name));
        style.held = 0; // what is around it does not hold here, and an attribute is never important
        if (!rules_.empty()) {
            apply(style, std::string(tag.name()));
            auto classes = trimmed(tag.value("class"));
            while (!classes.empty() && work_ <= MOST_WORK) {
                const auto end = std::min(classes.find_first_of(" \t\r\n"), classes.size());
                apply(style, "." + std::string(classes.substr(0, end)));
                classes = trimmed(classes.substr(end));
            }
            if (const auto id = tag.value("id"); !id.empty())
                apply(style, "#" + std::string(id));
        }
        set_all(style, tag.value("style"));
        return !style.away && !style.clear;
    }

    /** Reads the element that `tags` is at, with all in it. */
    std::optional<Refusal> walk(Tags tags, const State &outside, int copies) {
        static const std::set<std::string_view> LEFT_OUT{"defs",   "symbol", "clipPath", "mask",          "pattern", "marker", "metadata", "script",
                                                         "style",  "title",  "desc",     "foreignObject", "filter",  "text",   "image",    "linearGradient",
                                                         "radialGradient", "flowRoot"};
        std::vector<State> open{outside};
        std::size_t left_out = 0; // how deep in an element that is not drawn
        bool first = true;
        std::size_t letters = tags.attributes().size();
        const auto next = [&] {
            const auto before = tags.rest().size();
            const bool found = tags.next();
            letters = before - tags.rest().size();
            return found;
        };
        do {
            if (!may_look_at(letters + WORK_OF_AN_ATTRIBUTE * static_cast<std::size_t>(std::ranges::count(tags.attributes(), '='))))
                return too_much_work();
            if (++tags_ > MOST_TAGS)
                return Refusal{"This drawing is too large: it repeats its parts too often."};
            if (tags.closes()) {
                if (left_out)
                    --left_out;
                else
                    open.pop_back();
                continue;
            }
            const bool inside = !tags.is_whole();
            if (left_out) {
                left_out += inside;
                continue;
            }
            runs_.texts += tags.name() == "text" || tags.name() == "flowRoot";
            State here = open.back();
            const bool asked = first && copies > 0; // a symbol is drawn where it is used
            if ((LEFT_OUT.contains(tags.name()) && !(asked && tags.name() == "symbol")) || !styled(here.style, tags)) {
                if (const bool image = tags.name() == "image"; (image || tags.name() == "foreignObject") && styled(here.style, tags) && here.style.shown)
                    add_unread(runs_.unread, tags.name(), here.move.after(transform_of(tags.value("transform"))).of({number_of(tags.value("x")), number_of(tags.value("y"))}), image);
                left_out += inside;
                first = false;
                continue;
            }
            here.move = here.move.after(transform_of(tags.value("transform")));
            if (tags.name() == "svg" && !(first && copies == 0)) {
                const auto box = numbers_in(tags.value("viewBox"));
                const double w = number_of(tags.value("width"), box.size() == 4 ? box[2] : 0), h = number_of(tags.value("height"), box.size() == 4 ? box[3] : 0);
                here.move = here.move.after({1, 0, 0, 1, number_of(tags.value("x")), number_of(tags.value("y"))}).after(view_move(tags, w, h));
            }
            first = false;
            here.clipped |= here.style.clipped;
            here.masked |= here.style.masked;
            here.filtered |= here.style.filtered;
            if (tags.name() == "use") {
                if (auto why = copy(tags, here, copies))
                    return why;
            } else if (here.style.shown) {
                Pen pen;
                if (draw(pen, tags))
                    take(pen, here);
                if (runs_.curves > MOST_CURVES)
                    return too_many_curves();
            }
            if (inside)
                open.push_back(here);
        } while (open.size() + left_out > 1 && next());
        return std::nullopt;
    }

    std::optional<Refusal> copy(const Tags &tag, State here, int copies) {
        const auto link = tag.value("href");
        const auto target = link.starts_with('#') ? ids_.find(link.substr(1)) : ids_.end();
        if (target == ids_.end()) {
            if (here.style.shown)
                add_unread(runs_.unread, "copy of something outside the file", here.move.of({number_of(tag.value("x")), number_of(tag.value("y"))}), true);
            return std::nullopt;
        }
        if (copies >= MOST_COPIES_IN_COPIES)
            return Refusal{"This SVG file has too many copies inside each other."};
        here.move = here.move.after({1, 0, 0, 1, number_of(tag.value("x")), number_of(tag.value("y"))});
        if (target->second.name() == "symbol") {
            const auto box = numbers_in(target->second.value("viewBox"));
            if (box.size() == 4)
                here.move = here.move.after(view_move(target->second, number_of(tag.value("width"), box[2]), number_of(tag.value("height"), box[3])));
        }
        return walk(target->second, here, copies + 1);
    }

    /** Names what an element has that HackCAD does not draw. */
    void unread(const State &here, const Paint *fill, const Paint *line, const Point2 &at) {
        const auto &style = here.style;
        // A gradient paints everything; a pattern does not.
        const auto pattern = [&](const Paint *paint) {
            const auto found = paint ? ids_.find(paint->id) : ids_.end();
            return paint && !paint->id.empty() && (found == ids_.end() || !found->second.name().ends_with("Gradient"));
        };
        const auto add = [&](bool has, std::string_view what, bool area) {
            if (has)
                add_unread(runs_.unread, what, at, area);
        };
        add(here.clipped, "clip path", true);
        add(here.masked, "mask", true);
        add(here.filtered, "filter", false);
        add(pattern(fill) || pattern(line), "pattern", true);
        for (const auto &[paint, text] : {std::pair{fill, style.fill}, {line, style.line}})
            if (paint && !paint->colour && paint->id.empty())
                add(true, "colour " + quoted(is_word(text, "currentcolor") ? style.colour : text), true);
        add(style.marked, "marker", true);
        add(style.dashed && line, "dashed line", true);
    }

    void take(const Pen &pen, const State &here) {
        std::vector<Outline> all;
        for (const auto &line : pen.runs) {
            all.push_back(moved(line, here.move));
            runs_.curves += all.back().size();
        }
        const auto &style = here.style;
        const auto fill = paint_of(style.fill, style), line = paint_of(style.line, style);
        const double fill_alpha = style.fill_alpha * fill.alpha(), line_alpha = style.line_alpha * line.alpha();
        const bool filled = style.filled && fill_alpha > 0, stroked = style.stroked && line_alpha > 0;
        const double width = stroked ? style.width * here.move.scale() : 0;
        const bool faint = style.faint || (filled && fill_alpha < 1) || (stroked && line_alpha < 1);
        if (pen.damaged && (filled || stroked))
            add_unread(runs_.unread, "damaged path", here.move.of(pen.at), true);
        if (width > 0 && style.end != Ink::End::flat)
            for (const auto &dot : pen.dots)
                end_of_nothing(dot, here, line, faint);
        if (all.empty())
            return;
        if (filled || stroked)
            unread(here, filled ? &fill : nullptr, width > 0 ? &line : nullptr, start_of(all.front().front()));
        const auto &first = filled ? fill : line;
        const auto line_as = width > 0 ? line_of(here) : Ink::Line::even;
        const Ink ink{.lines = all, .filled = filled, .rule = style.rule, .width = width, .end = style.end, .round_corners = style.round_corners, .paper = first.is_white(), .colour = first.name(), .line = line_as, .faint = faint};
        if (filled && width > 0 && fill.name() != line.name()) { // two colours: first the area, then its line
            runs_.inks.push_back(ink);
            runs_.inks.back().width = 0;
            runs_.inks.push_back(ink);
            runs_.inks.back().filled = false;
            runs_.inks.back().paper = line.is_white();
            runs_.inks.back().colour = line.name();
        } else if (filled || width > 0)
            runs_.inks.push_back(ink);
        if (filled) {
            runs_.filled.push_back(std::move(all));
            runs_.rules.push_back(style.rule);
        } else if (stroked)
            std::ranges::move(all, std::back_inserter(runs_.lines));
    }

    /** Whether the line of an element is as wide as its number and its scale say. */
    // trace: R-CAM-035.C11
    static Ink::Line line_of(const State &here) {
        if (here.style.screen_wide && std::abs(here.move.scale() / UNIT - 1) > 0.01)
            return Ink::Line::screen_wide;
        return stretches(here.move) ? Ink::Line::stretched : Ink::Line::even;
    }

    /** A line without length has a round or a square end, and that is all of it. */
    void end_of_nothing(const Point2 &at, const State &here, const Paint &line, bool faint) {
        const double half = here.style.width / 2;
        Outline shape;
        if (here.style.end == Ink::End::round)
            shape.push_back(kernel::Circle{at, half});
        else {
            const std::array<Point2, 4> corners{{{at.x - half, at.y - half}, {at.x + half, at.y - half}, {at.x + half, at.y + half}, {at.x - half, at.y + half}}};
            for (std::size_t i = 0; i < corners.size(); ++i)
                shape.push_back(Line{corners[i], corners[(i + 1) % corners.size()]});
        }
        shape = moved(shape, here.move);
        runs_.curves += shape.size();
        unread(here, nullptr, &line, here.move.of(at));
        runs_.inks.push_back({.lines = {std::move(shape)}, .filled = true, .paper = line.is_white(), .colour = line.name(), .line = line_of(here) == Ink::Line::screen_wide ? Ink::Line::screen_wide : Ink::Line::even, .faint = faint, .dot = true});
    }

    std::string_view text_;
    std::map<std::string_view, Tags> ids_;
    std::multimap<std::string, std::string_view> rules_;
    Runs runs_;
    std::size_t tags_ = 0, work_ = 0;
};

} // namespace

ReadRuns read_svg(std::string_view bytes) {
    if (bytes.starts_with("\x1f\x8b"))
        return Refusal{"This SVG file is compressed. Save it as a plain SVG file."};
    if (bytes.starts_with("\xff\xfe") || bytes.starts_with("\xfe\xff"))
        return Refusal{"This SVG file is written in UTF-16. Save it as UTF-8."};
    return Reader(bytes).read();
}

} // namespace core::artwork
