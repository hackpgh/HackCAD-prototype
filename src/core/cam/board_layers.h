/**
 * @file
 * A board from the layers that another program drew (R-CAM-035 C1, C2): the copper of one or both sides, the holes and the outline, each
 * from its own SVG or DXF file. What cannot be read for certain is refused with the layer and the place, and what is left out is said.
 */
#pragma once

#include "core/cam/milled_board.h"
#include "core/document.h"
#include "core/json.h"

#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::cam {

/** Lines at least as wide as this are copper as they are drawn, in mm; narrower ones are the outline of copper. */
inline constexpr double COPPER_LINE = 0.1;
/** The largest file of a layer, in bytes. */
inline constexpr std::size_t MOST_LAYER_BYTES = 10'000'000;

/** One file. */
struct LayerFile {
    std::string name; ///< With its ending, which tells how to read it.
    std::string text;
    std::string unit = {}; ///< What 1 stands for when the file does not say it: `mm`, `in`, or `px` for 1/96 in.
    std::string lines = {}; ///< What its lines stand for when that is not clear (board_lines.h), as a member chose it.
};

/** What a board is imported from. */
struct BoardLayers {
    std::optional<LayerFile> top = {}, bottom = {}, holes = {}, outline = {};
    double thickness = 1.6, copper = COPPER_THICKNESS;
    bool bottom_from_below = false; ///< Whether the file of the bottom copper shows it as one sees it when the board is turned over.
};

/** Something to know about a layer, or why it cannot be used. */
struct LayerNote {
    std::string layer; ///< `top`, `bottom`, `holes` or `outline`; empty when it is about none of them.
    std::string text;
    std::optional<cutting::Point> at = {}; ///< Where, in mm in the file.
    bool needs_unit = false;               ///< Whether only the unit of the file is missing.
    bool needs_lines = false;              ///< Whether a member has to choose what the lines of the file stand for.
    std::string lines = {};                ///< What they were taken for, when that could be chosen differently.
};

/** What a member chose for the lines of a file that could be meant in two ways. */
struct ChosenLines {
    std::string layer, file, as;
};

/** The board, with what was left out or looks odd; or why there is none. */
struct ImportedBoard {
    MilledBoard board;
    std::vector<LayerNote> notes;
    std::vector<ChosenLines> chosen = {};
};
// trace: R-CAM-035.C1, R-CAM-035.C2
std::variant<ImportedBoard, LayerNote> import_board(const BoardLayers &layers, Units units);

/** The holes of a board by their size, the smallest first: diameter in mm and how many. */
std::vector<std::pair<double, std::size_t>> hole_sizes(const MilledBoard &board);

} // namespace core::cam
