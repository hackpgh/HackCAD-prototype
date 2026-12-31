/**
 * @file
 * What a cutting file will have (R-XCH-010 C2, C6; R-XCH-012 C2 to C7): the contours that are not left out, after kerf
 * compensation, with the lower left corner of all of them at 0,0; and what is wrong before it can be written.
 */
#pragma once

#include "core/cutting/kerf.h"
#include "core/cutting/profile.h"

#include <cstddef>
#include <string>
#include <vector>

namespace core::cutting {

/** A contour that kerf compensation spoils (R-XCH-012 C6). */
struct Trouble {
    std::size_t contour = 0;
    bool vanished = false; ///< Else it crosses itself.
    double width = 0;      ///< Of the narrowest place, in mm.
};

/** What the contour check finds (DLG-EXPORT-02 E7, S1, S5). */
struct Check {
    int closed = 0, open = 0;     ///< Of the contours that are not left out.
    std::vector<Gap> gaps;        ///< Between those, nearest first.
    Overlaps overlaps;
    std::vector<Trouble> troubles;
    std::vector<Kerfed> kerfed;   ///< Of every contour, as it will be cut; as it is when it is not cut.
};

/** Checks the contours with their operations; a missing operation is the proposed one. */
Check check(const Flat &flat, const std::vector<Operation> &operations, double kerf);

/** What is written: contours and their operations, moved so that the lower left corner is at 0,0, and their size. */
struct Laid {
    std::vector<Contour> contours;
    std::vector<Operation> operations;
    double width = 0, height = 0;
    std::vector<Layer> own = {}; ///< The layer of each contour, where a file does not go by the profile (R-CAM-019 C2); then the origin stays where it is.
    Point low = {};              ///< The lower left corner of such a file.
};

/** The contours of a check that are not left out, laid at 0,0. */
Laid lay_out(const Flat &flat, const std::vector<Operation> &operations, const Check &checked);

/** A number for a file: at most six decimals, without zeros at the end and never "-0", whatever the language of the computer. */
std::string decimal(double value);

} // namespace core::cutting
