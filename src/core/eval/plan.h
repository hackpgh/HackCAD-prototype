/**
 * @file
 * From a document to the steps that make its bodies.
 */
#pragma once

#include "core/eval/steps.h"
#include "core/model.h"

#include <string>
#include <string_view>
#include <vector>

namespace eval {

/** A body and the steps that make it, each from what the one before it made. */
struct Body {
    std::string id;   ///< That of the feature it starts with.
    std::string part; ///< The ID of its part.
    std::vector<Step> steps;
    std::string merged_into = {}; ///< The body that a step of it was combined into, which it is then part of (R-FEAT-035 C3).
    std::string name = {};        ///< As a split names its halves, such as `Front shell` (R-FEAT-022 C2); empty for none.
    std::string material = {};    ///< As a diffuser gives it, such as `Translucent white` (R-FEAT-033 C3); empty for the standard one.

    friend bool operator==(const Body &, const Body &) = default;
};

/** All bodies, in history order: a step can use only bodies that come before its own. */
struct Plan {
    std::vector<Body> bodies;

    friend bool operator==(const Plan &, const Plan &) = default;
};

/**
 * Whether a step was added to a body by the feature of another one: the holes for the copies of a library part in a body that
 * they touch (R-LIB-015). It has the ID of the pattern or mirror, whose own step is on the body of the copies.
 */
bool is_added(const Step &step);

/** Places a step as a body of its own, which starts with it: a Place for StepType. */
void own_body(Plan &plan, Step step, std::string_view part);

/**
 * Places a step onto the body that `references["body"]` names, after its steps: a Place for StepType. When there is no such
 * body before it, the step makes a body of its own that says so.
 */
void onto_body(Plan &plan, Step step, std::string_view part);

/**
 * Moves the bodies that a step on `into` uses before it, where they come after it and do not use it themselves: they are
 * computed first, as a combine (R-FEAT-035) and a socket or a hole for a part (R-FEAT-023, R-FEAT-024) need.
 */
void put_before(Plan &plan, const std::string &into, const std::vector<std::string> &others);

/** onto_body(), then put_before() with the bodies the step uses: a Place for StepType. */
void onto_body_after_uses(Plan &plan, Step step, std::string_view part);

/**
 * Works out a length of another feature into a step, as plan_of() does with those of its own: for a step whose settings a step in another
 * part has. A problem goes into the step.
 */
void take_length(Step &step, const core::Model &model, const core::Feature &feature, const core::Part &part, const std::string &name);

/** The body of a plan with an ID; null when there is none. */
const Body *body_in(const Plan &plan, std::string_view id);

/**
 * The plan of a model: the formulas are worked out, and everything that has no part in a shape is left out. A feature
 * makes a step when its type is in registry(); the type says which of its settings are worked out and where the step goes.
 * @param only the ID of the one body to look at, with the bodies it uses; empty for all
 */
Plan plan_of(const core::Model &model, std::string_view only = {});

/** The body that now holds what a body had: itself, or that into which it was combined. */
std::string holder(const Plan &plan, std::string id);

} // namespace eval
