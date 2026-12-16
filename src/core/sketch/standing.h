/**
 * @file
 * What a sketch still needs, in words: the status text of SCR-SKETCH-01 (R-SKT-021).
 */
#pragma once

#include "core/sketch/figures.h"
#include "core/sketch/solver.h"
#include "core/sketch/words.h"

#include <string>

namespace sketch {

/** A quantity by its word, such as `width`. */
std::string word_of(Quantity what, const Words &words = english());

/**
 * One sentence, such as `3 things free: width, height, position`, `Fully defined` or `Two rules disagree`; empty for a sketch
 * without geometry of its own. The shape is named where there are several, and where a word alone would stand for two things.
 */
std::string standing(const Report &report, const std::vector<Figure> &figures, const Names &names, const Words &words = english());

} // namespace sketch
