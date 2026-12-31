/**
 * @file
 * The rules that every CSV file of HackCAD is written by (RFC 4180): the cut list (R-WOOD-016 C6), the bill of materials
 * (R-ASM-010 C7, C8), the wiring list (R-ELEC-031).
 */
#pragma once

#include <string>
#include <vector>

namespace core::csv {

/** A field. A text that a spreadsheet would work out as a formula gets an apostrophe before it. */
std::string field(std::string text);

/** A line of fields that are ready, ended with CR LF. */
std::string line(const std::vector<std::string> &fields);

} // namespace core::csv
