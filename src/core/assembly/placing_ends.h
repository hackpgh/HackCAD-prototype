/**
 * @file
 * The ends of placings on their shapes (R-ASM-011 C1, C3, C8): what a member picked, or a step of a script names, as a place in the part
 * that it is on, and where that is after the part has changed. A placing counts from the middle of what was picked: of a whole part
 * that of the box around it, of an edge its middle, of an opening the middle of its outline.
 */
#pragma once

#include "core/assembly/mates.h"
#include "core/assembly/placing.h"
#include "core/attach/body.h"
#include "core/json.h"
#include "core/kernel/motion.h"
#include "core/model.h"

#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace assembly {

/** What was picked, as it stands. */
struct SpotPicked {
    Spot spot;
    kernel::Motion body = {};    ///< Where the instance that moves stands in the sub-assembly.
    kernel::Motion in_body = {}; ///< Where the part is in that instance.
    std::optional<kernel::Vec3> faces = {}; ///< In the axes of the part: how an opening, a round edge or a flat face lies.

    kernel::Motion part() const { return kernel::then(in_body, body); }
    /** Where its point is in the sub-assembly. */
    kernel::Vec3 at() const;
};

/**
 * Reads a pick: a `mate_pick` of the schema, whose `opening` says that the opening is meant that an edge is on.
 * @param openings whether an edge of an opening means the opening without being asked, as for Centre on
 */
std::variant<SpotPicked, Clash> spot_picked(const core::Model &model, const core::attach::Bodies &bodies, const std::string &parent, const json::Value &pick,
                                            const char *field, bool openings);
/** The same of a spot that is kept, where it stands now, without a look at its shape. */
std::optional<SpotPicked> spot_kept(const core::Model &model, const std::string &parent, const Spot &spot);

/** The middle of the box around a part or a sub-assembly, in its own axes; nothing while it has no shape. */
std::optional<kernel::Vec3> middle_in(const core::Model &model, const core::attach::Bodies &bodies, const std::string &parent, const std::string &place);

/** The placings of a model with all their ends read again; those of which nothing changed are the same objects. */
std::vector<std::shared_ptr<const Placing>> placings_read_again(const core::Model &model);

} // namespace assembly
