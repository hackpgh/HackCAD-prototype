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
constexpr double WIDEST_PEN = 0.5; ///< Closed lines up to this width may be drawn around copper; a trace of a milled board is often wider, in mm.
constexpr double SAME = 0.01;     ///< Widths that differ less are one, in mm.
constexpr double SQUARE = 0.02;   ///< Starts in the same or the next square of this size are one: gaps up to half of it are closed, in mm.

std::string place(Point at, Units units) { return fine_length(at.x, units) + ", " + fine_length(at.y, units); }
/** A thin line under an uneven scale is thin all the same. */
bool is_known(const artwork::Ink &ink, double scale) {
    return ink.line == artwork::Ink::Line::even || (ink.line == artwork::Ink::Line::stretched && ink.width * scale <= THIN + 1e-9);
}
double rounded(double size) { return std::round(size * 1000) / 1000 + 0.0; }
std::pair<long long, long long> square_of(Point at) { return {std::llround(at.x / SQUARE), std::llround(at.y / SQUARE)}; } // the reader refuses numbers that are too large

} // namespace

LineWidths::LineWidths(const std::vector<artwork::Ink> &inks, double scale) {
    for (const auto &ink : inks)
        if (ink.width > 0 || ink.line != artwork::Ink::Line::even)
            for (const auto &line : ink.lines)
                if (!line.empty()) {
                    const auto at = artwork::start_of(line.front());
                    auto &here = starts_[square_of({at.x * scale, at.y * scale})];
                    here = {std::max(here.width, ink.width * scale), here.known && is_known(ink, scale)};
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

// trace: R-CAM-035.C16
ClosedLines closed_lines(const std::vector<artwork::Ink> &inks, double scale, const std::vector<DrawnHole> &holes) {
    ClosedLines found;
    std::vector<kernel::Outline> lines;
    for (const auto &ink : inks) {
        if (ink.paper)
            continue;
        if (ink.filled || ink.line == artwork::Ink::Line::changing)
            return {};
        const double width = ink.width * scale;
        if (width < COPPER_LINE - 1e-9)
            continue;
        found.least = lines.empty() ? width : std::min(found.least, width);
        found.most = std::max(found.most, width);
        for (const auto &line : ink.lines)
            if (!line.empty())
                lines.push_back(artwork::moved(line, {scale, 0, 0, scale, 0, 0}));
    }
    if (lines.empty())
        return {};
    const auto start = artwork::start_of(lines.front().front());
    found.at = {start.x, start.y};
    const auto all = artwork::joined(std::move(lines), artwork::SMALL_GAP);
    if (!all.open.empty())
        return {};
    found.count = all.closed.size();
    const bool only_pads = std::ranges::all_of(all.closed, [&](const kernel::Outline &line) {
        const auto box = artwork::box_of(line);
        const Point middle{box.middle().x, box.middle().y};
        const double inner = std::max(box.width(), box.height()) / 2 - found.least / 2;
        return std::ranges::any_of(holes, [&](const DrawnHole &hole) { return cutting::apart(hole.at, middle) < 0.1 && inner <= hole.size / 2 + 0.05; });
    });
    if (!only_pads)
        found.ambiguity = found.most <= WIDEST_PEN + 1e-9 && found.most - found.least < SAME ? Ambiguity::ask : Ambiguity::say;
    return found;
}

LayerNote closed_note(const std::string &layer, const std::string &name, const ClosedLines &lines, const std::string &as, Units units) {
    const bool one = lines.count == 1;
    const std::string wide = fine_length(lines.least, units) + (lines.most - lines.least < SAME ? "" : " to " + fine_length(lines.most, units)) + (one ? " wide, at " : " wide, the first at ") + place(lines.at, units);
    const std::string said = (one ? "The closed line of the " + name + " is" : "The " + std::to_string(lines.count) + " closed lines of the " + name + " are") + " read as ";
    LayerNote note{.layer = layer, .text = {}, .at = lines.at, .lines = as};
    if (as == "edges")
        note.text = said + "the edges of copper, up to the middle of the line: " + wide + ". If " + (one ? "it is a trace" : "they are traces") + ", choose so.";
    else if (as != "traces" && lines.ambiguity == Ambiguity::ask) {
        note.needs_lines = true;
        note.lines.clear();
        note.text = "The file of the " + name + " has nothing but closed lines, " + wide + ". They can be traces, or the edges of copper that is not filled. Choose which.";
    } else {
        note.lines = "traces";
        note.text = said + (one ? "a trace" : "traces") + ", " + wide + ". If " + (one ? "it is the edge" : "they are the edges") + " of copper that is not filled, choose so.";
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
