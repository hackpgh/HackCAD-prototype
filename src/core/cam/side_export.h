/**
 * @file
 * One side of a job as a drawing for other CAM software (R-CAM-019): the finished outlines as that side is seen from above, from the
 * zero of its setup, on layers that say what to do and how deep.
 */
#pragma once

#include "core/cam/job.h"
#include "core/cam/workpiece.h"
#include "core/cutting/layout.h"
#include "core/json.h"
#include "core/model.h"

#include <functional>
#include <string>
#include <vector>

namespace core::cam {

/** The drawing of a side, or in `problem` why there is none. */
struct SideDrawing {
    cutting::Laid laid = {};
    std::vector<std::string> notes = {}; ///< Operations that a drawing cannot show.
    std::string problem = {};
};

// trace: R-CAM-019.C4, R-CAM-019.C5
/** Adds the outlines of an operation on a layer, or returns where one of them is open. */
std::string add_outlines(cutting::Laid &laid, const std::string &operation, const std::string &layer, std::vector<cutting::Piece> pieces, Units units);

/** The outlines of all operations of a setup that are on, with the pin holes. */
SideDrawing side_drawing(const Model &model, const Job &job, const Setup &setup, const Workpiece &piece);

/** The view `side_export`: the text of the DXF or SVG file. */
json::Value side_export(const Model &model, const json::Value &args, const std::function<bool()> &stop);

} // namespace core::cam
