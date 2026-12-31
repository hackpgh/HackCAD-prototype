/**
 * @file
 * The printed bodies of a document as triangles, how each one lies on the bed, and the numbers that say so in files and views
 * (R-PRT-006 C6, R-PRT-008 C5): the glue between the document and orient.h and pack.h.
 */
#pragma once

#include "core/eval/key.h"
#include "core/json.h"
#include "core/model.h"
#include "core/print/bed_check.h"
#include "core/print/orient.h"
#include "core/print/space.h"

#include <array>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace core::print {

/** A printed body with its triangles, as the checks need it. */
struct PrintedBody {
    std::string id, name;
    json::Object entry;          ///< Its entry of `print_setup.bodies`; empty when it has none.
    int quantity = 1;            ///< How many are printed (quantity_of()).
    std::optional<Solid> solid;  ///< Null when it has no shape now.
    std::optional<eval::Key> key; ///< Of its shape: when it changes, the body did.
};

/**
 * The printed bodies of a model, or only those named in `only` when it names any, with their triangles; nothing when `stop`
 * says so. It may run on any thread.
 */
std::optional<std::vector<PrintedBody>> printed_now(const Model &model, const std::vector<std::string> &only,
                                                    const std::function<bool()> &stop, bool triangles = true);

/** The angle from vertical beyond which surfaces need support: the printer's `overhangLimit`, else 45° (R-PRT-007 C6). */
double overhang_limit(const Model &model);

/** The orientation chosen for a body (R-PRT-006 C6): the direction of it that points down; nothing when none was chosen. */
std::optional<Vec3> chosen_down(const json::Object &entry);

/** Three numbers. */
json::Value vector_json(const Vec3 &v);
/** The vector of three numbers; nothing for anything else. */
std::optional<Vec3> vector_from(const json::Value *value);

/** Where a body lies: a turn and a shift, so that a point p of it is at turn·p + shift. */
struct Placement {
    Turn turn{Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}};
    Vec3 shift;
};

/** The twelve numbers of files: the rows of the turn, then the shift (as `import_place`). */
json::Value placement_json(const Placement &placement);
/** Those numbers read back; nothing when they are not twelve numbers. */
std::optional<Placement> placement_from(const json::Value *value);

/**
 * A body lying on `down`, turned a quarter about Z when `quarter` says so, with the corner of its box at (x, y) and its
 * lowest point on the bed; and the size of that box.
 */
std::pair<Placement, Size> lying_at(const Solid &solid, const Vec3 &down, bool quarter, double x, double y);

/** The candidate of a body as JSON, as the view `print_orient` gives it. */
json::Value candidate_json(const Solid &solid, const Candidate &candidate);

} // namespace core::print
