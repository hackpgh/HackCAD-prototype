/**
 * @file
 * The interface sketch of a joint (R-SKT-045): one sketch on the plane where the two parts of the joint meet, from which one part gets a
 * shape and the other the cut that it goes into.
 *
 * The sketch is one of the still part, with the attachment `{"joint": "mate-1", "middle": [u, v]}`. The two shapes are steps of the type
 * `interface`, one in each part, so that each part has it in its history. The one in the still part, the main step, has all settings; the
 * other one names it as `main` and has none of its own.
 */
#pragma once

#include "core/assembly/mate.h"
#include "core/kernel/face.h"
#include "core/model.h"

#include <memory>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace assembly {

/** Where the two parts of a joint meet, with every movement of the joint at 0. */
struct Meeting {
    kernel::Plane still, moving; ///< The same plane in the axes of either part; its normal looks out of the still part, into the moving one.
    std::string still_part, moving_part; ///< The IDs of the parts.
    std::string still_body, moving_body; ///< The bodies that have the two faces.
};

/** The plane where the parts of a joint meet, or in plain words why there is none. No shape is needed for it. */
std::variant<Meeting, std::string> meeting_of(const core::Model &model, const Mate &mate);

/** Where a sketch with an attachment to a joint lies, in the axes of the still part. */
std::variant<kernel::FlatFace, std::string> on_joint(const core::Model &model, const json::Value &attachment);
/** The plane moved to the `middle` of an attachment, along its own axes. */
kernel::Plane at_middle(kernel::Plane plane, const json::Value &attachment);

/** The joint that a sketch lies on; empty for none. */
std::string joint_of_sketch(const core::Feature &feature);
/** The interface sketch of a joint; null when it has none. */
std::shared_ptr<const core::Feature> sketch_of_joint(const core::Model &model, std::string_view mate);

/** The step with the settings of the interface that a step belongs to; null when it is no such step, or when that one is gone. */
std::shared_ptr<const core::Feature> main_step(const core::Model &model, const core::Feature &step);
/** The main step that is made from a sketch; null for none. */
std::shared_ptr<const core::Feature> main_of_sketch(const core::Model &model, std::string_view sketch);
/** The steps in the other part of a main step: one, or none when it is not there. */
std::vector<std::shared_ptr<const core::Feature>> other_steps(const core::Model &model, std::string_view main);
/** Of the two steps of an interface, that which cuts; null when it is not there. */
std::shared_ptr<const core::Feature> cutting_step(const core::Model &model, const core::Feature &main);

/** What the sketch and the steps of a joint are called. */
std::string interface_sketch_name(const std::string &joint);
std::string interface_step_name(const std::string &joint);

/**
 * To be called after every command, when the joints are settled: with a joint its interface sketch and both steps go, with the sketch the
 * steps, and with one step of the two the other. Names follow that of the joint, unless a member gave another one.
 */
void settle_interfaces(const core::Model &before, core::Model &after);

} // namespace assembly
