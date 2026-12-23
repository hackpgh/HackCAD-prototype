/**
 * @file
 * Which 3MF files an export writes and what is in each (R-XCH-004, R-XCH-005): the slots of the bodies and the plates come
 * from the document, as the Print tab left them, and the triangles from the export.
 */
#pragma once

#include "core/exchange/shapes.h"
#include "core/exchange/three_mf_write.h"
#include "core/json.h"
#include "core/model.h"

#include <map>
#include <string>
#include <vector>

namespace core::exchange {

/** What the document says about printing the bodies, read once when the export is made. */
struct PrintMarks {
    json::Value slots;  ///< The view `slot_map`.
    json::Value plates; ///< The view `print_plates`.
    std::vector<std::string> chosen; ///< The bodies whose slot was chosen; the others have slot 1 without a choice (UC-EXPORT-03 X2).
    double bed_x = 0, bed_y = 0;     ///< Of the chosen printer; 0 without one.
};

/** Reads them; this takes a while, for the faces of the bodies are found by their names. */
PrintMarks print_marks(const Model &model);

/** A file to write. */
struct ThreeMfFile {
    std::string name;                  ///< Without its ending.
    std::vector<const Ready *> bodies; ///< What is in it, each once.
    ThreeMf content;
};

/** The files, and what to tell about them as messages (R-APP-027 C2). */
struct ThreeMfPlan {
    std::vector<ThreeMfFile> files;
    json::Array notes;
};

/**
 * The files of `bodies` for `slicer` (R-XCH-005 C1, C2): on their plates when the plates are up to date, else side by
 * side; Bambu Studio gets one file with every plate, PrusaSlicer one for each plate, `‹project›-plate-‹n›`.
 */
ThreeMfPlan plan_3mf(const PrintMarks &marks, const std::vector<const Ready *> &bodies, Slicer slicer, const std::string &project);

} // namespace core::exchange
