/**
 * @file
 * Writes the moves of a job as G-code (R-CAM-024, R-CAM-026). It decides nothing about whether a job may be cut, and what it writes counts
 * only after `gcode_reader.h` has read it back.
 */
#pragma once

#include "core/cam/gcode_course.h"

#include <string>
#include <vector>

namespace core::cam {

/** How far straight pieces may lie beside an arc that a machine cannot go round, in mm: within the 0.005 of R-CAM-024 C17. */
inline constexpr double PIECES_BESIDE = 0.004;

/** One file, with the lines that say what it is on top. */
std::string write_gcode(const Course &course, const FilePart &part, const std::vector<std::string> &heading);

} // namespace core::cam
