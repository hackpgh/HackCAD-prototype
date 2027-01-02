#include "core/cam/board_lines.h"

#include "core/artwork/outlines.h"
#include "core/cam/isolate.h"
#include "core/drawing/change_sheet.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;

constexpr double THIN = 0.05;     ///< A line up to this width around a hole changes no drill: a bit may differ as much from its hole (R-CAM-036 C4), in mm.
constexpr double WIDE = 0.1;      ///< A wider one is no pen for an edge, and the member is asked, in mm.
constexpr double SAME = 0.01;     ///< Widths that differ less are one, in mm.
constexpr double SQUARE = 0.02;   ///< Starts in the same or the next square of this size are one: gaps up to half of it are closed, in mm.

std::string place(Point at, Units units) { return fine_length(at.x, units) + ", " + fine_length(at.y, units); }
double rounded(double size) { return std::round(size * 1000) / 1000 + 0.0; }
std::pair<long long, long long> square_of(Point at) { return {std::llround(at.x / SQUARE), std::llround(at.y / SQUARE)}; } // the reader refuses numbers that are too large

} // namespace

LineWidths::LineWidths(const std::vector<artwork::Ink> &inks, double scale) {
    for (const auto &ink : inks)
        if (ink.width > 0 || ink.uneven)
            for (const auto &line : ink.lines)
                if (!line.empty()) {
                    const auto at = artwork::start_of(line.front());
                    auto &here = starts_[square_of({at.x * scale, at.y * scale})];
                    here = {std::max(here.width, ink.width * scale), here.known && !ink.uneven};
                }
}

std::optional<double> LineWidths::of(const kernel::Outline &outline) const {
    double widest = 0;
    for (const auto &curve : outline) {
        const auto at = artwork::start_of(curve);
        const auto [x, y] = square_of({at.x, at.y});
        for (const long long dx : {-1, 0, 1})
            for (const long long dy : {-1, 0, 1})
                if (const auto found = starts_.find({x + dx, y + dy}); found != starts_.end()) {
                    if (!found->second.known)
                        return {};
                    widest = std::max(widest, found->second.width);
                }
    }
    return widest;
}

// trace: R-CAM-036.C16
std::optional<LayerNote> size_holes(std::vector<DrawnHole> &holes, const std::string &as, Units units) {
    std::size_t count = 0;
    double widest = 0;
    const DrawnHole *first = nullptr;
    for (const auto &hole : holes)
        if (hole.line > THIN + 1e-9) {
            ++count;
            widest = std::max(widest, hole.line);
            first = first ? first : &hole;
        }
    if (!first)
        return {};
    const bool chosen = as == "inside" || as == "middle" || as == "outside";
    const auto at = first->at;
    const auto edge = [&](double by) { return fine_length(std::max(0.0, rounded(first->size + by * first->line)), units); };
    const std::string inside = edge(-1), middle = edge(0), outside = edge(1);
    const std::string several = count > 1 ? std::to_string(count) + " holes are drawn as rings" : std::string("A hole is drawn as a ring");
    LayerNote note{.layer = "holes", .text = {}, .at = at};
    if (!chosen && widest > WIDE + 1e-9) {
        note.text = several + " with a wide line, " + (count > 1 ? "the first at " : "at ") + place(at, units) + ": " + inside + " inside the line, " + middle + " at its middle, " + outside +
                    " outside. Choose which of them is the size of the hole.";
        note.needs_lines = true;
        return note;
    }
    const double by = as == "inside" ? -1 : as == "outside" ? 1 : 0;
    note.lines = chosen ? as : "middle";
    const std::string taken = by < 0 ? "inside the line: " + inside + ". It is " + middle + " at the middle of the line and " + outside + " outside."
                              : by > 0 ? "outside the line: " + outside + ". It is " + middle + " at the middle of the line and " + inside + " inside."
                                       : "at the middle of the line: " + middle + ". It is " + inside + " inside the line and " + outside + " outside.";
    note.text = several + ", " + (count > 1 ? "the first at " : "at ") + place(at, units) + ". The size is taken " + taken;
    for (auto &hole : holes)
        if (hole.line > THIN + 1e-9) {
            hole.size = rounded(hole.size + by * hole.line);
            if (hole.size < SAME) {
                note.at = hole.at;
                note.text = "The line around the hole at " + place(hole.at, units) + " is as wide as the hole, so nothing is left inside of it. Choose the middle of the line or its outside.";
                note.needs_lines = true;
                return note;
            }
        }
    return note;
}

// trace: R-CAM-036.C17
void recall_lines(const Model &model, BoardLayers &layers) {
    for (const auto &[name, layer] : {std::pair{"top", &layers.top}, {"bottom", &layers.bottom}, {"holes", &layers.holes}}) {
        if (!*layer || !(*layer)->lines.empty())
            continue;
        for (const auto &part : model.parts)
            for (const auto &feature : part->features) {
                const auto kept = feature->type == MILLED_BOARD ? feature->params.find("lines") : feature->params.end();
                const auto *told = kept == feature->params.end() ? nullptr : kept->second.member(name);
                if (told && drawing::text_in(*told, "file") == (*layer)->name)
                    (*layer)->lines = drawing::text_in(*told, "as"); // the newest comes last
            }
    }
}

std::optional<json::Value> kept_lines(const ImportedBoard &board) {
    json::Object all;
    for (const auto &[layer, file, as] : board.chosen)
        all.emplace(layer, json::Value{json::Object{{"file", json::Value{file}}, {"as", json::Value{as}}}});
    return all.empty() ? std::nullopt : std::optional(json::Value{std::move(all)});
}

} // namespace core::cam
