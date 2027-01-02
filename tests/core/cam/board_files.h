// Boards as other programs save them, one file for each layer, written by the tests' own code (R-CAM-035).
#pragma once

#include "core/cam/copper.h"
#include "core/json.h"

#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace board_files {

using core::cam::Copper;
using core::cam::CopperShape;
using Spot = core::cutting::Point;
using Line = std::vector<Spot>;

struct Hole {
    Spot at;
    double size = 1;
};
/** A board from 0,0 to its size, everything seen from above. */
struct Layers {
    double width = 40, height = 30;
    std::optional<Copper> top = {}, bottom = {};
    std::vector<Hole> holes = {};
    std::optional<std::vector<Line>> outline = {}; ///< Instead of a rectangle; the ends of a line are not joined.
};

inline CopperShape trace(Line line, double width) { return {.lines = {std::move(line)}, .radius = width / 2}; }
inline CopperShape pad(Spot at, double width) { return {.lines = {{at}}, .radius = width / 2}; }
inline CopperShape field(std::vector<Line> lines) { return {.lines = std::move(lines), .area = true}; }

inline std::string digits(double value) {
    std::array<char, 40> text{};
    std::snprintf(text.data(), text.size(), "%.6f", value);
    return text.data();
}

inline std::vector<Line> edges(const Layers &board) {
    return board.outline.value_or(std::vector<Line>{{{0, 0}, {board.width, 0}, {board.width, board.height}, {0, board.height}, {0, 0}}});
}

/** An SVG file: y runs down there. */
class Svg {
  public:
    /** @param unit `mm`, `in`, or nothing for a file that does not say it, whose numbers are mm */
    explicit Svg(const Layers &board, const std::string &unit = "mm") : high_(board.height), scale_(unit == "in" ? 1 / 25.4 : 1) {
        const auto wide = digits(board.width * scale_), high = digits(board.height * scale_);
        text_ = "<svg xmlns=\"http://www.w3.org/2000/svg\" " + (unit.empty() ? "" : "width=\"" + wide + unit + "\" height=\"" + high + unit + "\" viewBox=\"0 0 " + wide + " " + high + "\"") + ">\n";
    }
    void copper(const Copper &all) {
        for (const auto &shape : all) {
            if (shape.area)
                text_ += "<path fill=\"#c83434\" fill-rule=\"evenodd\"" + (shape.radius > 0 ? " stroke=\"#c83434\" stroke-linejoin=\"round\" stroke-width=\"" + digits(2 * shape.radius * scale_) + "\"" : std::string(" stroke=\"none\"")) + " d=\"" + way(shape.lines, true) + "\"/>\n";
            else if (shape.lines.front().size() == 1)
                circle(shape.lines.front().front(), shape.radius, "fill=\"#c83434\"");
            else
                text_ += "<path fill=\"none\" stroke=\"#c83434\" stroke-linecap=\"round\" stroke-linejoin=\"round\" stroke-width=\"" + digits(2 * shape.radius * scale_) + "\" d=\"" + way(shape.lines, false) + "\"/>\n";
        }
    }
    void holes(const std::vector<Hole> &all) {
        for (const auto &one : all)
            circle(one.at, one.size / 2, "fill=\"none\" stroke=\"black\" stroke-width=\"" + digits(0.05 * scale_) + "\"");
    }
    void lines(const std::vector<Line> &all) { text_ += "<path fill=\"none\" stroke=\"black\" stroke-width=\"" + digits(0.05 * scale_) + "\" d=\"" + way(all, false) + "\"/>\n"; }
    [[nodiscard]] std::string done() const { return text_ + "</svg>\n"; }

  private:
    [[nodiscard]] std::string spot(Spot p) const { return digits(p.x * scale_) + " " + digits((high_ - p.y) * scale_); }
    void circle(Spot at, double radius, const std::string &look) {
        text_ += "<circle cx=\"" + digits(at.x * scale_) + "\" cy=\"" + digits((high_ - at.y) * scale_) + "\" r=\"" + digits(radius * scale_) + "\" " + look + "/>\n";
    }
    [[nodiscard]] std::string way(const std::vector<Line> &all, bool closed) const {
        std::string text;
        for (const auto &line : all) {
            for (std::size_t i = 0; i < line.size(); ++i)
                text += (i ? "L" : "M") + spot(line[i]);
            text += closed ? "Z" : "";
        }
        return text;
    }
    double high_, scale_;
    std::string text_;
};

/** A DXF file: traces as wide polylines, round pads as rings without a hole, areas as closed lines. */
class Dxf {
  public:
    explicit Dxf(const std::string &unit = "mm") : scale_(unit == "in" ? 1 / 25.4 : 1) {
        text_ = "0\nSECTION\n2\nHEADER\n" + (unit.empty() ? std::string() : "9\n$INSUNITS\n70\n" + std::string(unit == "in" ? "1" : "4") + "\n") + "0\nENDSEC\n0\nSECTION\n2\nENTITIES\n";
    }
    void copper(const Copper &all) {
        for (const auto &shape : all) {
            if (shape.area) {
                for (const auto &line : shape.lines)
                    polyline(line, true, 0);
                continue;
            }
            for (const auto &at : shape.lines.front())
                disc(at, shape.radius);
            if (shape.lines.front().size() > 1)
                polyline(shape.lines.front(), false, 2 * shape.radius);
        }
    }
    void holes(const std::vector<Hole> &all) {
        for (const auto &one : all)
            text_ += "0\nCIRCLE\n8\n0\n10\n" + digits(one.at.x * scale_) + "\n20\n" + digits(one.at.y * scale_) + "\n40\n" + digits(one.size / 2 * scale_) + "\n";
    }
    void lines(const std::vector<Line> &all) {
        for (const auto &line : all)
            polyline(line, false, 0);
    }
    [[nodiscard]] std::string done() const { return text_ + "0\nENDSEC\n0\nEOF\n"; }

  private:
    void polyline(const Line &line, bool closed, double width, double bulge = 0) {
        text_ += "0\nLWPOLYLINE\n8\n0\n90\n" + std::to_string(line.size()) + "\n70\n" + (closed ? "1" : "0") + "\n" + (width > 0 ? "43\n" + digits(width * scale_) + "\n" : "");
        for (const auto &p : line)
            text_ += "10\n" + digits(p.x * scale_) + "\n20\n" + digits(p.y * scale_) + "\n" + (bulge != 0 ? "42\n" + digits(bulge) + "\n" : "");
    }
    void disc(Spot at, double radius) { polyline({{at.x - radius / 2, at.y}, {at.x + radius / 2, at.y}}, true, radius, 1); }
    double scale_;
    std::string text_;
};

/** A layer as the commands take it. */
inline json::Value file(const std::string &name, std::string text, const std::string &unit = {}) {
    json::Object object{{"name", {name}}, {"text", {std::move(text)}}};
    if (!unit.empty())
        object.emplace("unit", json::Value{unit});
    return {std::move(object)};
}

/** All layers, as the arguments of `import_board`. */
inline json::Object files(const Layers &board, const std::string &kind = "svg", const std::string &unit = "mm") {
    json::Object args;
    const auto add = [&](const char *layer, const auto &draw) {
        if (kind == "svg") {
            Svg svg(board, unit);
            draw(svg);
            args.emplace(layer, file(std::string(layer) + ".svg", svg.done()));
        } else {
            Dxf dxf(unit);
            draw(dxf);
            args.emplace(layer, file(std::string(layer) + ".dxf", dxf.done()));
        }
    };
    if (board.top)
        add("top", [&](auto &out) { out.copper(*board.top); });
    if (board.bottom)
        add("bottom", [&](auto &out) { out.copper(*board.bottom); });
    if (!board.holes.empty())
        add("holes", [&](auto &out) { out.holes(board.holes); });
    add("outline", [&](auto &out) { out.lines(edges(board)); });
    return args;
}

} // namespace board_files
