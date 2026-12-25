/**
 * @file
 * A body as sketches see it: its shape with the names of all its parts (R-HIST-004), and how a part that someone chose is
 * found in it again (R-HIST-005).
 */
#pragma once

#include "core/kernel/kernel.h"
#include "core/model.h"
#include "core/naming/reference.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace eval {
struct Results;
}

namespace core::attach {

/** A chosen face or edge, as files have it. Holds no number of the kernel. */
struct PartName {
    std::string feature; ///< The ID of the step that made the body, such as `extrude-1`.
    std::string path;    ///< Such as `extrude-1/line-2/side`; of an edge the two names of its faces, joined with `+`.
    std::shared_ptr<const naming::Fingerprint> seen = {}; ///< What it looked like last; null when nobody noted it.
};
using FaceName = PartName;

/** Only the name, or also what it looked like, when it is known. */
json::Value to_json(const PartName &name);
/** Reads it; nothing when it is not one. */
std::optional<PartName> part_name_from(const json::Value *value);

/** A body with its names. */
struct Body {
    std::string part; ///< What its part is called.
    naming::Index index;

    const kernel::Shape &shape() const { return index.shape(); }

    /**
     * The name of a face or an edge; nothing when it has none by which it would be found again. When others have the same
     * name, as the pieces of a divided face, what it looks like comes with it.
     */
    std::optional<PartName> name_of(kernel::Part kind, std::uint32_t number, const std::string &feature) const;

    /** What became of a part. */
    naming::Outcome find(kernel::Part kind, const PartName &name, naming::Takes takes = naming::Takes::one) const;

    /** The one edge with a name. Never a guess. */
    std::optional<std::uint32_t> edge(const PartName &name) const;

    /** What parts look like now; null when the kernel cannot tell. */
    std::shared_ptr<const naming::Fingerprint> looks(kernel::Part kind, const std::vector<std::uint32_t> &numbers,
                                                     const std::string &path) const;
};

/** A body whose faces have these names, the first of them face 1; an empty one is of a face that has none. */
std::shared_ptr<const Body> named(const kernel::Shape &shape, std::string part, const std::vector<std::string> &faces);

/** Gives the body that a feature made; null when there is none, or when it has no shape. */
using Bodies = std::function<std::shared_ptr<const Body>(const std::string &feature)>;

/** The bodies of a model, each worked out once, when it is first asked for. The model must outlive it. */
Bodies bodies_of(const Model &model);

/** The same from bodies that were evaluated already; both must outlive it. */
Bodies bodies_of(const Model &model, const eval::Results &results);

/** The part that has a feature; null when there is none. */
const Part *part_of(const Model &model, std::string_view feature);

/** A face of a body that someone clicked, with the shape of the body and the name of the face. */
struct ClickedFace {
    kernel::Shape shape;
    std::uint32_t face = 0; ///< Its number, the first face being 1.
    PartName name;
};

/**
 * The face with a number of a body, as views that are given a click read it; why not, in words for people, when there
 * is no such body, it has no shape, it has no such face, or its face has no name by which it would be found again.
 */
std::variant<ClickedFace, std::string> clicked_face(const Model &model, const std::string &body, double number);

} // namespace core::attach
