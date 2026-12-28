/**
 * @file
 * The sizes that drive a part, with the places in space that they measure, for bringing them into a drawing (R-DRW-005): the
 * rules of its sketches and the settings of its other steps.
 */
#pragma once

#include "core/attach/body.h"
#include "core/drawing/dimension.h"
#include "core/eval/plan.h"
#include "core/kernel/hidden_lines.h"
#include "core/model.h"

#include <optional>
#include <string>
#include <vector>

namespace core::drawing {

/** What a size measures, in space. */
struct InSpace {
    std::vector<kernel::Vec3> first = {}, second = {}; ///< As in Measured.
    kernel::Vec3 way = {};           ///< Of a length: the way it is measured, of length 1.
    kernel::Vec3 centre = {};        ///< Of a circle or an angle.
    kernel::Vec3 normal = {};        ///< Square to its circle or its angle, of length 1.
    double radius = 0;
    kernel::Vec3 from = {};          ///< Of an arc: from its centre to where it starts, counter-clockwise about the normal.
    double sweep = 0;           ///< How far it goes; a full circle has 2 pi.
};

/** A size of a part. */
struct ModelSize {
    Source source;
    std::string name;              ///< Such as `Extrude 1 · distance`.
    Measured plain;                ///< Its form, its value and what else its label says; no places.
    std::optional<InSpace> shape;  ///< What it measures; nothing when a drawing cannot show it.
    std::string reason = {};       ///< Then: why not.
    bool machined = false;         ///< Measured to a face marked as machined, which goes first when space is short (C5).
};

/** Which sketches count: those that a step uses, or also those that nothing uses yet. */
enum class Sketches { used, all };

/**
 * The sizes of the steps of a part that are built, or only those of one step. References leave no trace here (C6). Bodies are
 * asked for the faces that holes and rounded edges made.
 */
std::vector<ModelSize> sizes_of(const Model &model, const eval::Plan &plan, const attach::Bodies &bodies, const Part &part,
                                const std::string &only = {}, Sketches sketches = Sketches::used);

/** Whether the name of a part tells of a step, as `hole-1/point-2/bore+extrude-1/...` does of `hole-1`. */
bool tells_of(const std::string &path, const std::string &step);

/** A size as a view sees it, when the view shows it at its true length (C1). */
std::optional<Measured> seen_in(const ModelSize &size, const kernel::Look &look);

} // namespace core::drawing
