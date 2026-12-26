/**
 * @file
 * The two ways in which other shapes come into the open sketch.
 */
#pragma once

/** What to do with a sketch or the shape of a library part in the open sketch, R-SKT-040, R-LIB-019. */
enum class OverlayUse {
    add,      ///< Its shapes are copied into the open sketch.
    reference ///< It is shown to line up with, and is never part of the open sketch.
};
