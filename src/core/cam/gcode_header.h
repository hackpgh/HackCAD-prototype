/**
 * @file
 * The lines on top of a file that say what it is, for whoever stands at the machine (R-CAM-025 C7).
 */
#pragma once

#include "core/cam/gcode_course.h"
#include "core/cam/job.h"

#include <cstddef>
#include <string>
#include <vector>

namespace core::cam {

/** What a file says of where it comes from. */
struct Written {
    std::string project = {}, date = {}, version = {};
};

/** Whether the machine finds the height of every bit by itself after the first one (R-CAM-026 C8). */
bool measures_bits(const Machine &machine);

/** Where the zero is, such as `top, front-left corner`; the height is that of the blank as it lies. */
std::string zero_text(const Zero &zero);

/** The size of a blank as it is drawn, such as `21 x 15 x 0.75 in`. */
std::string blank_text(const Program &program);

/** A bit with its number, such as `T3 1/8 flat`. */
std::string bit_text(const Planned &operation);

/** Adds a plain text in as many lines as it takes, each a comment of its own. */
void say(std::vector<std::string> &lines, const std::string &text);

/** What HackCAD cannot know, in sentences: it is in every file, on the sheet and in the dialog, so that nobody takes a file for checked. */
std::vector<std::string> not_checked();

/** The heading of one of the files of a job, in lines of comments. */
std::vector<std::string> heading_of(const Course &course, const Job &job, const std::vector<FilePart> &parts, std::size_t place, const Written &written);

} // namespace core::cam
