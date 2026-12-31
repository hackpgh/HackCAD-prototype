/**
 * @file
 * Reads a written file as a controller does and compares it with the simulated moves, before anybody gets it (R-CAM-024 C18, C19). It shares
 * no code with `gcode_writer.h` but the description of the job.
 */
#pragma once

#include "core/cam/gcode_course.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace core::cam {

/** How far a written move may be from the simulated one, in mm. */
inline constexpr double READ_BACK = 0.01;

/** What is wrong with a written file. */
struct Fault {
    std::size_t line = 0; ///< From 1.
    std::string text;
};

/** The first line that does something else than the simulation showed, or that breaks a rule; nothing when there is none. */
std::optional<Fault> read_back(const Course &course, const FilePart &part, std::string_view text);

} // namespace core::cam
