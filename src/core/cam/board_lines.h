/**
 * @file
 * What the lines in the files of a board stand for when a file can be meant in two ways (R-CAM-036 C16): which edge of a wide ring is
 * the size of its hole. A member says it, and the board keeps it.
 */
#pragma once

#include "core/artwork/drawing.h"
#include "core/cam/board_layers.h"
#include "core/cam/milled_board.h"
#include "core/document.h"
#include "core/json.h"

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {

/** How wide the lines of a file are, found by where they start. */
class LineWidths {
  public:
    /** @param scale how much larger the board is than the file was read */
    LineWidths(const std::vector<artwork::Ink> &inks, double scale);
    /** Of the widest one that the pieces of an outline start with, in mm; 0 when they have none, and nothing when nobody knows how wide it is. */
    [[nodiscard]] std::optional<double> of(const kernel::Outline &outline) const;

  private:
    struct Line {
        double width = 0;
        bool known = true;
    };
    std::map<std::pair<long long, long long>, Line> starts_; ///< The widest in each small square.
};

/** A round hole as its file draws it. */
struct DrawnHole {
    cutting::Point at;
    double size = 0; ///< At the middle of its line.
    double line = 0; ///< How wide that is.
};
/**
 * Gives the holes the size that the member chose, and says which it is. With an answer from `as`, `inside`, `middle` or `outside`; any other
 * counts as none, and is asked for when the line is wide enough.
 * @return what to say about it, or to ask when its needs_lines is set; nothing when the lines are too thin to matter
 */
std::optional<LayerNote> size_holes(std::vector<DrawnHole> &holes, const std::string &as, Units units);

/** Adds what the newest board made from a file of the same name was told about its lines, where `layers` does not say it. */
void recall_lines(const Model &model, BoardLayers &layers);
/** What a board keeps for that; nothing when nothing was chosen. */
std::optional<json::Value> kept_lines(const ImportedBoard &board);

} // namespace core::cam
