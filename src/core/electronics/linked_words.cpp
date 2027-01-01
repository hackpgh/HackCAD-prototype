/**
 * @file
 * What a linked board says about what it did not take from its file (R-ELEC-020 C1, C3).
 */
#include "core/electronics/linked.h"

#include <array>
#include <cmath>
#include <string>
#include <string_view>

namespace core::electronics {
namespace {

/** A kind of thing that was not read: `%n` is its name or part, `%c` how many there are, `%p` its place. */
struct Words {
    std::string_view kind, one, many;
};
constexpr std::array<Words, 33> WORDS{{
    {"outline_open", "A line on the outline layer is not closed and was left out; it ends %p.", ""},
    {"outline_outside", "A closed line outside the outline was left out %p. A project has one board from one file.", ""},
    {"outline_inside", "A closed line inside a cut-out was left out %p.", ""},
    {"outline_crossing", "A cut-out crosses another line or itself %p and was left out.", ""},
    {"edge_item", "%n on the outline layer was left out %p; only lines, arcs, circles, rectangles, areas and free curves are read there.", ""},
    {"holes_not_cut", "", "%c small holes of pads are not cut into the 3D board; the board would be slow."},
    {"vias_not_cut", "One via is not cut into the 3D board.", "%c vias are not cut into the 3D board."},
    {"layer_unknown", "Something on the layer %n was left out; the file does not list that layer.", ""},
    {"layers_assumed", "The file lists no copper layers. Two are assumed.", ""},
    {"thickness_assumed", "The file has no thickness. 1.6 mm is assumed.", ""},
    {"model_missing", "The 3D model of %n was not found. A block stands for it.", ""},
    {"model_outside", "The 3D model of %n lies outside the folder of the board and of KiCad, so it was not opened. A block stands for it.", ""},
    {"model_format", "The 3D model of %n is no STEP file. A block stands for it.", ""},
    {"model_large", "The 3D model of %n is too large. A block stands for it.", ""},
    {"model_damaged", "The 3D model of %n cannot be read. A block stands for it.", ""},
    {"model_many", "The 3D model of %n was not read, because the board has too many different ones. A block stands for it.", ""},
    {"model_embedded", "The 3D model of %n is kept inside the board file, which HackCAD does not read. A block stands for it.", ""},
    {"model_scaled", "The 3D model of %n is scaled in KiCad; here it has its own size.", ""},
    {"part_without_outline", "%n was left out %p: it has no courtyard, no pads and no drawing of its body.", ""},
    {"zone", "One copper area is not shown.", "%c copper areas are not shown."},
    {"via_inside", "A via that does not go through the whole board was left out %p.", ""},
    {"track_inside", "One trace on an inner layer is not shown.", "%c traces on inner layers are not shown."},
    {"tracks_many", "", "The board has %c traces and vias, which is too many. None of them was read."},
    {"copper_drawing", "One drawing on a copper layer is not shown.", "%c drawings on copper layers are not shown."},
    {"drawing", "One text or drawing beside the outline is not shown.", "%c texts and drawings beside the outline are not shown."},
    {"pad_simpler", "One pad with a form of its own is shown as a rectangle.", "%c pads with a form of their own are shown as rectangles."},
    {"pad_without_copper", "One opening for solder paste is not shown.", "%c openings for solder paste are not shown."},
    {"item_unknown", "HackCAD does not know what \"%n\" in the file is, and left it out.", ""},
    {"more", "One more thing was left out.", "%c more things were left out."},
    {"step_hole_blind", "A hole that does not go through the board was left out %p.", ""},
    {"step_body_open", "%n is no closed body and was left out.", ""},
    {"step_outline_simpler", "An edge of the board is an unusual curve and was taken as short straight pieces.", ""},
    {"step_edges_sloped", "The board has other edges above than below. Those above were taken.", ""},
}};

void replace(std::string &text, std::string_view what, const std::string &by) {
    if (const auto at = text.find(what); at != std::string::npos)
        text.replace(at, what.size(), by);
}

/** A number with at most two decimals. */
std::string shown(double value) {
    const auto hundredths = std::llround(std::abs(value) * 100);
    auto text = std::to_string(hundredths / 100);
    if (const auto rest = hundredths % 100; rest != 0) {
        text += "." + std::to_string(rest / 10);
        if (rest % 10 != 0)
            text += std::to_string(rest % 10);
    }
    return (value < 0 && hundredths != 0 ? "-" : "") + text;
}

} // namespace

std::string place_in_file(kernel::Point2 at) { return "x " + shown(at.x) + ", y " + shown(-at.y) + " mm"; }

std::string sentence(const LeftOut &one, const Linked &link) {
    for (const auto &words : WORDS) {
        if (words.kind != one.kind)
            continue;
        std::string text(one.count == 1 && !words.one.empty() ? words.one : words.many.empty() ? words.one : words.many);
        const bool is_kicad = link.format == "kicad_pcb";
        const auto place = one.at ? "at " + place_in_file(is_kicad ? kernel::Point2{one.at->x + link.origin.x, one.at->y + link.origin.y} : kernel::Point2{one.at->x, -one.at->y}) : std::string();
        replace(text, one.at ? "%p" : " %p", place);
        replace(text, "%c", std::to_string(one.count));
        replace(text, "%n", one.name.empty() ? std::string("a part") : one.name); // last, for it comes from the file
        if (one.line > 0 && one.count == 1)
            text.insert(text.size() - 1, " (line " + std::to_string(one.line) + ")");
        return text;
    }
    return "Something was left out: " + one.kind + ".";
}

} // namespace core::electronics
