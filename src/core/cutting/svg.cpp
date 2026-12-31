/**
 * @file
 * SVG text (R-XCH-011): SVG 1.1, one unit 1 mm, y up turned to the y down of SVG; arcs and circles kept, other curves as cubic ones.
 */
#include "core/cutting/writers.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string>
#include <vector>

namespace core::cutting {
namespace {

constexpr double SMALLEST_SIZE = 0.01; ///< Of the page, so that a single straight line is still shown.

/** Writes the path data of contours, turning y down. */
class PathData {
public:
    explicit PathData(double height) : height_(height) {}

    void contour(const Contour &contour) {
        if (contour.pieces.empty())
            return;
        move(contour.pieces.front().from);
        for (const auto &piece : contour.pieces)
            add(piece);
        if (contour.closed)
            text_ += " Z";
    }

    const std::string &text() const { return text_; }

private:
    std::string xy(Point p) const { return decimal(p.x) + " " + decimal(height_ - p.y); }

    void move(Point p) { text_ += (text_.empty() ? "M " : " M ") + xy(p); }

    void add(const Piece &piece) {
        switch (piece.form) {
        case Form::line:
            text_ += " L " + xy(piece.to);
            break;
        case Form::arc: {
            // An arc of more than half a turn is written as two: the large-arc flag of SVG is then never needed.
            const int parts = std::abs(piece.sweep) > std::numbers::pi + 1e-9 ? 2 : 1;
            for (int i = 1; i <= parts; ++i) {
                const Point to = i == parts ? piece.to : at(piece, static_cast<double>(i) / parts);
                // Counter-clockwise seen with y up is counter-clockwise on the page too, which SVG calls sweep 0.
                const bool large = std::abs(piece.sweep) / parts > std::numbers::pi;
                text_ += " A " + decimal(piece.radius) + " " + decimal(piece.radius) + " 0 " + (large ? "1 " : "0 ") +
                         (piece.sweep > 0 ? "0 " : "1 ") + xy(to);
            }
            break;
        }
        case Form::ellipse:
            for (const auto &part : cubics(piece))
                add(part);
            break;
        case Form::cubic:
            text_ += " C " + xy(piece.c1) + " " + xy(piece.c2) + " " + xy(piece.to);
            break;
        }
    }

    double height_;
    std::string text_;
};

std::string group_start(const Layer &layer, bool filled) {
    if (filled)
        return "  <g id=\"" + layer.name + "\" fill=\"" + layer.colour + "\" fill-rule=\"evenodd\" stroke=\"none\">\n";
    return "  <g id=\"" + layer.name + "\" fill=\"none\" stroke=\"" + layer.colour + "\" stroke-width=\"" + decimal(layer.width) + "\">\n";
}

/** A circle, when the contour is one. */
bool circle(const Contour &contour, double height, std::string &out) {
    if (contour.pieces.size() != 1 || contour.pieces.front().form != Form::arc || !whole(contour.pieces.front()))
        return false;
    const auto &piece = contour.pieces.front();
    out += "    <circle cx=\"" + decimal(piece.centre.x) + "\" cy=\"" + decimal(height - piece.centre.y) + "\" r=\"" + decimal(piece.radius) +
           "\"/>\n";
    return true;
}

/** Group IDs are XML names: characters that are not are turned into "_". */
std::string id_of(const std::string &name) {
    std::string result;
    for (const char c : name)
        result += std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' || c == '.' ? c : '_';
    if (result.empty() || !std::isalpha(static_cast<unsigned char>(result.front())))
        result.insert(result.begin(), '_');
    return result;
}

/** A contour as lines, in the group that is open. */
void outline(const Contour &contour, double height, std::string &out) {
    if (circle(contour, height, out))
        return;
    PathData line(height);
    line.contour(contour);
    out += "    <path d=\"" + line.text() + "\"/>\n";
}

/** The groups of a file with layers of its own, around the origin of its lines (R-CAM-019 C1, C2). */
std::string own_groups(const Laid &laid) {
    std::string out;
    for (std::size_t first = 0; first < laid.own.size(); ++first) {
        const auto same = [&](const Layer &one) { return one.name == laid.own[first].name; };
        if (std::find_if(laid.own.begin(), laid.own.end(), same) != laid.own.begin() + static_cast<std::ptrdiff_t>(first))
            continue;
        auto layer = laid.own[first];
        layer.name = id_of(layer.name);
        out += group_start(layer, false);
        for (std::size_t i = first; i < laid.own.size(); ++i)
            if (same(laid.own[i]))
                outline(laid.contours[i], 0, out);
        out += "  </g>\n";
    }
    return out;
}

} // namespace

std::string svg_text(const Laid &laid, const CutProfile &profile) {
    const double width = std::max(laid.width, SMALLEST_SIZE), height = std::max(laid.height, SMALLEST_SIZE);
    std::string out = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\"?>\n"
                      "<svg xmlns=\"http://www.w3.org/2000/svg\" version=\"1.1\" width=\"" +
                      decimal(width) + "mm\" height=\"" + decimal(height) + "mm\" viewBox=\"" +
                      (laid.own.empty() ? "0 0" : decimal(laid.low.x) + " " + decimal(-laid.low.y - height)) + " " + decimal(width) + " " + decimal(height) +
                      "\">\n";
    if (!laid.own.empty())
        return out + own_groups(laid) + "</svg>\n";
    std::vector<std::string> written;
    for (const auto operation : {Operation::cut, Operation::score, Operation::engrave}) {
        auto layer = layer_of(profile, operation);
        layer.name = id_of(layer.name);
        // Two operations on one layer share its group.
        if (std::find(written.begin(), written.end(), layer.name) != written.end())
            continue;
        std::vector<std::size_t> mine;
        for (std::size_t i = 0; i < laid.contours.size(); ++i)
            if (id_of(layer_of(profile, laid.operations[i]).name) == layer.name)
                mine.push_back(i);
        if (mine.empty())
            continue;
        written.push_back(layer.name);
        const bool engraved = operation == Operation::engrave;
        out += group_start(layer, engraved);
        PathData areas(height);
        for (const auto i : mine) {
            const auto &contour = laid.contours[i];
            const bool area = laid.operations[i] == Operation::engrave && contour.closed;
            if (area) {
                areas.contour(contour);
                continue;
            }
            if (laid.operations[i] == Operation::engrave || engraved) {
                const auto &own = layer_of(profile, laid.operations[i]);
                PathData line(height);
                line.contour(contour);
                out += "    <path fill=\"none\" stroke=\"" + own.colour + "\" stroke-width=\"" + decimal(own.width) + "\" d=\"" + line.text() +
                       "\"/>\n";
                continue;
            }
            outline(contour, height, out);
        }
        if (!areas.text().empty()) {
            const auto &own = profile.engrave;
            out += engraved ? "    <path d=\"" + areas.text() + "\"/>\n"
                            : "    <path fill=\"" + own.colour + "\" fill-rule=\"evenodd\" stroke=\"none\" d=\"" + areas.text() + "\"/>\n";
        }
        out += "  </g>\n";
    }
    out += "</svg>\n";
    return out;
}

} // namespace core::cutting
