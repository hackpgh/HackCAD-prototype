/**
 * @file
 * Project ▸ From part (R-SKT-037): the named features of a part, and all edges of one projected into a sketch, or taken out
 * again, in one step.
 */
#pragma once

#include "core/attach/body.h"
#include "core/model.h"
#include "core/queries.h"
#include "core/session.h"
#include "core/sketch/commands.h"

#include <cstdint>
#include <string>
#include <vector>

namespace core::attach {

/** A feature of a part that the list Project ▸ From part offers. */
struct NamedFeature {
    std::string id;    ///< Such as `extrude-2`.
    std::string label; ///< Its name, with how many there are of it when more than one, such as `Mounting holes (4)`.
};

/**
 * The named features of a part that a sketch can take, in the order of the part (C2): its holes, slots and patterns, and the
 * steps that the member gave a name of their own. Sketches, planes, steps switched off or behind the rollback bar and steps made
 * from the sketch itself are left out.
 */
std::vector<NamedFeature> named_features(const Model &model, const Part &part, const std::string &sketch);

/** The name a step gets when nobody names it, such as `Extrude 2` for `extrude-2`. */
std::string automatic_name(const Feature &feature);

/** The edges of one body that a feature made, by their numbers in the mesh, from 1. */
struct FeatureEdges {
    std::string body;
    std::vector<std::uint32_t> numbers;
};

/**
 * The edges that a feature made, in each body it is a step of: those whose later face, by the step that named it, is its own,
 * so that the rim of a hole is the hole's and not the block's. No seams.
 */
std::vector<FeatureEdges> edges_of_feature(const Model &model, const std::string &feature, const Bodies &bodies);

/** `project_feature`. */
std::vector<Command> named_feature_commands();

/** The view `named_features`: the parts, and the named features of one with whether the sketch has them (R-SKT-037 C1 to C3). */
json::Value read_named_features(const Session &session, const json::Value &args);

/** The view `feature_edges`: where the edges of a feature are, to light them up (C4). */
json::Value read_feature_edges(const Session &session, const json::Value &args);

} // namespace core::attach
