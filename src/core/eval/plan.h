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

    friend bool operator==(const Body &, const Body &) = default;
};

/** All bodies, in history order: a step can use only bodies that come before its own. */
struct Plan {
    std::vector<Body> bodies;

    friend bool operator==(const Plan &, const Plan &) = default;
};

/**
 * The plan of a model: the formulas are worked out, and everything that has no part in a shape is left out. Every
 * extrude is a body of its own until features can change a body (#29).
 * @param only the ID of the one body to look at; empty for all
 */
Plan plan_of(const core::Model &model, std::string_view only = {});

} // namespace eval
