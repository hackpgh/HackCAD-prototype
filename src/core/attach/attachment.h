/**
 * @file
 * What a sketch lies on (R-SKT-005, R-SKT-006). The settings of a sketch have it as `attachment`, in one of five forms:
 *
 *     {"plane": "top", "offset": 25}                                     an origin plane, moved along its normal
 *     {"datum": "plane-1"}                                               a datum plane
 *     {"face": {"feature": "extrude-1", "path": "extrude-1/line-2/side"}} a flat face of any body
 *     {"blank": "stock_cut-1", "facing": "up"}                           through the axis of a square blank (eval/model_turning.h)
 *     {"joint": "mate-1", "middle": [u, v]}                             where the parts of a joint meet (assembly/interfaces.h)
 *
 * The face has what it looked like last beside its path, as `seen` (naming/stored.h), once settle() has noted it. It may
 * be in several pieces that lie in one plane. A face may have `"at": [x, y, z]`: then the sketch lies on the plane that touches it at the point closest to there, as
 * on a round face. A sketch without an attachment lies on the Top plane.
 */
#pragma once

#include "core/attach/body.h"
#include "core/eval/plan.h"
#include "core/kernel/face.h"
#include "core/model.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

namespace core::attach {

class Changes;

/** What became of the face that an attachment names. */
struct Found {
    naming::Outcome outcome;
    std::shared_ptr<const Body> body; ///< Where it was looked for; null when there is none.
    std::string problem = {};         ///< Why there is no body.
};

/** Looks for the face of an attachment (not of an origin plane or a datum plane). A likely one is not a found one. */
Found find_face(const Model &model, const json::Value &attachment);

/** The Top, Front or Right plane (`top`, `front`, `right`), moved by `offset` mm along its normal. */
kernel::Plane origin_plane(std::string_view name, double offset = 0);

/** A point or direction as three numbers. */
json::Value to_json(const kernel::Vec3 &v);
/** Reads them; nothing when there are not three. */
std::optional<kernel::Vec3> vector_from(const json::Value *value);

/** A plane as the settings of a lost sketch and the views have it: `origin`, `x` and `normal`. */
json::Value to_json(const kernel::Plane &plane);

/** Whether a sketch is the half profile of a turned part, on a plane through the axis of its blank (R-WOOD-013). */
bool is_turning(const Feature &sketch);
/** The plane of an attachment to a blank, or why there is none. */
std::variant<kernel::FlatFace, std::string> on_blank(const eval::Plan &plan, const json::Value &attachment);

/** A plane moved within itself by the `shift` of an attachment, `[along its x axis, along its y axis]` in mm, if it has one (R-ELEC-029 C5). */
kernel::Plane shifted(kernel::Plane plane, const json::Value *shift);

/** Where an attachment is, or why it is nowhere. */
std::variant<kernel::FlatFace, std::string> resolve(const Model &model, const json::Value &attachment);

/** Where a sketch lies. */
struct Place {
    kernel::FlatFace face; ///< Width and height are 0 when it lies on no flat face.
    bool lost = false;     ///< What it was attached to is gone; the plane is the last one it had (R-SKT-006 C3).
};

/**
 * Where a sketch of the model lies now; worked out anew from what it is attached to (R-SKT-006 C1), on the model as it stood
 * before the sketch, as the steps built from it find it: a later step that changes the face, or fails, does not move it.
 */
Place place_of(const Model &model, const Feature &sketch);

/**
 * The model as it stood before a sketch: its part built only up to it, unless the rollback bar stands earlier. The same model
 * when it has no such sketch.
 */
Model before_sketch(const Model &model, const Feature &sketch);

/** The feature with an ID, in any part; null when there is none. */
std::shared_ptr<const Feature> feature_of(const Model &model, std::string_view id);

/** Whether a feature may have another shape than before, or is gone, or new. */
bool has_changed(const Model &before, const Model &after, const std::string &feature);

/** Whether a sketch may lie on another plane than before; `changes` are those between the two models. */
bool may_have_moved(const Changes &changes, const Model &before, const Feature &was, const Model &after, const Feature &is);

/**
 * To be called after every command. A sketch that has just lost what it was attached to gets the plane it had
 * (`lastPlane` in its settings); one that has found it again forgets that plane. What the face looks like is noted again
 * while it is found, and never while it is lost (R-HIST-005 C10, C11). Every step before the sketch counts, not only the one
 * that its face is named after (#428). Then the projected edges follow their sources
 * (projection.h).
 */
void settle(const Model &before, Model &after);

/**
 * To be called with a project that was just opened. Another HackCAD may have made it, or a kernel that calls a part otherwise;
 * then a sketch that does not find its face or its edges says so, as if it had lost them now, and stays where it was.
 */
void mark_lost(Model &model);

} // namespace core::attach
