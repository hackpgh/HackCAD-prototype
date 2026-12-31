/**
 * @file
 * The built-in tutorials (R-APP-021, R-APP-022): what a member is asked to do step by step, and how far a project is with it. A
 * tutorial is a file in data/tutorials: texts, the control of each action, the conditions on the document that finish a step and the
 * commands that do the step for somebody who skips it. No step is code, so a test can play the same files that members see.
 */
#pragma once

#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"
#include "core/refusal.h"

#include <cstddef>
#include <set>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core {

/** A tutorial that was read and checked. */
struct Tutorial {
    std::string id, name;
    std::string type;    ///< The project type it is for.
    json::Object source; ///< The file; `steps` has at least one step, each as read_tutorial() wants it.
    const json::Array &steps() const { return *source.at("steps").as<json::Array>(); }
};

/** What a document cannot tell about a tutorial. */
struct TutorialMarks {
    std::set<std::string> made;    ///< The kinds of file that were written since it began, such as `stl`.
    std::set<std::size_t> skipped; ///< The steps, from 1, that were skipped although no command can do them.
};

/** The names that a tutorial can point at. The shell knows where each is (tutorial_controls.cpp), which a test compares. */
const std::vector<std::string_view> &tutorial_controls();

/** Reads a tutorial; one with a control or a condition that is not known is refused with the number of the step and the name (R-APP-021 C7). */
std::variant<Tutorial, Refusal> read_tutorial(std::string_view text);

/** Those in data/tutorials, one for each project type (R-APP-022 C1), in the order of their IDs. */
const std::vector<Tutorial> &tutorials();

/**
 * How far a model is with a tutorial: `steps` and `current` of `view:tutorial` in hc_schema.json. A step is done when its conditions hold,
 * whatever made them hold, and open again when they do not (C2). The steps are looked at in their order up to the first open one.
 */
json::Object progress_of(const Tutorial &tutorial, const Model &model, const TutorialMarks &marks = {});

/** The views `tutorials` and `tutorial`. */
std::vector<NamedView> tutorial_views();

} // namespace core
