/**
 * @file
 * The steps of the extrude and of push-pull (R-FEAT-001 to R-FEAT-003), and what plan_of() takes from their features.
 * Only steps.cpp, which lists them in registry(), and the tests use this.
 *
 * An extrude of a sketch has the regions it extrudes in Step::references as `regions`, worked out from the sketch when
 * the plan is made, and the plane of the sketch as `plane`, or the face it lies on as `sketchFace` with the body that
 * has it as `sketchBody`, which is found when the step is computed. A block, as files before sketches have them, has
 * `width` and `depth` instead.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"
#include "core/features/extrude.h"
#include "core/features/fits.h"
#include "core/features/joint.h"
#include "core/json.h"
#include "core/naming/reference.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace eval::model_steps {

/** The extrude: of a block, or of regions of a sketch, on its own or joined, cut or intersected with a body. */
kernel::Result<Solid> extrude(const Inputs &inputs);

/** Takes the regions, the plane, the settings and the bodies of an extrude from its feature. */
void read_extrude(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** A body of its own for a new body; onto the body it works on for Join, Cut and Intersect. */
void place_extrude(Plan &plan, Step step, std::string_view part);

/** Push-pull: the picked faces move along their normals by `distance`. */
kernel::Result<Solid> push_pull(const Inputs &inputs);

/** Takes the faces of a push-pull and the body that has them. */
void read_push_pull(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

// Shared with the steps of revolve, sweep and loft (model_shapes.cpp, model_shape_reads.cpp).

/** A reference of the step; empty when it has none. */
std::string reference(const Step &step, const std::string &name);
/** A value of the step, or `otherwise`. */
double value(const Step &step, const std::string &name, double otherwise = 0);
/** The numbers of a list in JSON, as many as wanted; empty when it is not that. */
std::vector<double> numbers_of(const json::Value *value, std::size_t count);
/**
 * The shape of a body that the step names: the one it works on, or one of those it uses; null when it has none. With
 * `after`, a step of Step::after, the body as that step left it (Inputs::left) instead; null when the step does not name it.
 */
const Solid *solid_of(const Inputs &inputs, const std::string &body, const std::string &after = {});
/** The numbers of a face of a body by its name. */
kernel::Result<std::vector<std::uint32_t>> face_of(const Solid &solid, const std::string &path, naming::Takes takes);
/** The plane of the sketch of the step: of the face it lies on, or the one it was given. */
kernel::Result<kernel::Plane> plane_of(const Inputs &inputs);
/** The tool with the body it works on, as `references["operation"]` says. */
kernel::Result<Solid> combined(const Inputs &inputs, const features::Named &tool);
/** The body with the tool cut from it, its faces named after both. */
kernel::Result<Solid> cut_by(const Solid &body, const features::Named &tool);

/** The plane moved along its normal. */
kernel::Plane moved_by(const kernel::Plane &plane, double by);

// Small vector arithmetic of the steps that place copies of a shape (mirrors, patterns).
double dot(const kernel::Vec3 &a, const kernel::Vec3 &b);
kernel::Vec3 times(const kernel::Vec3 &v, double by);
kernel::Vec3 plus(const kernel::Vec3 &a, const kernel::Vec3 &b);
kernel::Vec3 minus(const kernel::Vec3 &a, const kernel::Vec3 &b);

/** Joins `one` into the running `all` (the first becomes it) and carries the face names over; a failure of the join. */
std::optional<kernel::Failure> join_into(std::optional<features::Named> &all, features::Named one);
/** Joins every piece to `all`, each with the names that the step gives its faces; the first failure. */
std::optional<kernel::Failure> join_pieces(std::optional<features::Named> &all, const std::vector<features::joint::Piece> &pieces, const std::string &step);
/** Puts the gap of `fit` for the part into the step's values["gap"], unless the step has one. */
void default_gap(Step &step, const core::Model &model, std::string_view part, features::Fit fit);

/** A text setting of a feature; null when it has none. */
const std::string *text_of(const json::Object &params, std::string_view name);
/** Gives the step a problem, unless it has one. */
void refuse(Step &step, kernel::Error error, std::string reason);
/** The regions of a sketch by their names, as references["regions"] has them; null, and a problem, when one is not there. */
json::Value regions_json(Step &step, const core::Feature &drawing, const json::Array &names);
/** The regions of the sketch that the feature names in `regions`, into references["regions"]. */
void take_regions(Step &step, const core::Feature &feature, const core::Feature &drawing);
/** A list of numbers in JSON. */
json::Value numbers(std::initializer_list<double> list);
/** The sketch a feature names, or null and a problem. */
std::shared_ptr<const core::Feature> drawing_of(Step &step, const core::Model &model, const std::string *id);
/** Where a sketch lies, into references under a prefix, and the body of its face into `uses`. */
void take_plane_as(Step &step, const core::Model &model, const Plan &plan, const core::Feature &drawing, const std::string &prefix);
/** The sketch the feature names in `sketch`, its regions and where it lies (take_plane_as() with no prefix); null, and a
 *  problem, when there is no such sketch. */
std::shared_ptr<const core::Feature> take_drawing_regions(Step &step, const core::Feature &feature, const core::Model &model,
                                                          const Plan &plan);
/** The body that Join, Cut and Intersect work on, into references["body"]: as the feature names it, else the one the
 *  sketch lies on (`sketchBody`), else the last body of the part. */
std::string take_body(Step &step, const json::Object &params, const Plan &plan, std::string_view part);
/** The last body of a part in the plan; empty when it has none yet. */
std::string last_body(const Plan &plan, std::string_view part);
/**
 * Where the sketch lies, into references: `plane`, or `sketchFace` and `sketchBody`, with `sketchAfter`, the last step of
 * that body before the sketch, which goes into Step::after too: the face is found as that step left it (R-SKT-006 C1).
 */
void take_plane(Step &step, const core::Model &model, const Plan &plan, const core::Feature &drawing);
/**
 * The last step of a body that comes before a feature in their part: the body as the feature found its faces or edges. Empty
 * when the body is in another part, or has no such step.
 */
std::string last_before(const Plan &plan, const core::Model &model, const std::string &body, const core::Feature &drawing);
/** Adds a body that the step takes a face from to `uses`, unless it is the one it works on. */
void use(Step &step, const Plan &plan, const std::string &body);

/** The regions of `references["regions"]` on a plane, as the extrude takes them. */
std::vector<features::Region> regions_from(const std::string &text, const kernel::Plane &plane);

} // namespace eval::model_steps
