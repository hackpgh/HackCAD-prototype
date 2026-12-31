/**
 * @file
 * What a member picked on placed parts, read as an end of a joint: for the joints (mate_commands.h) and for the gears that stand on
 * a face or on two shafts (gear_commands.h).
 */
#pragma once

#include "core/assembly/instances.h"
#include "core/assembly/mate.h"
#include "core/assembly/mates.h"
#include "core/assembly/solver.h"
#include "core/attach/attachment.h"
#include "core/json.h"
#include "core/model.h"

#include <string>
#include <variant>

namespace assembly {

/** A text of the arguments; empty when it is not there. */
std::string text_in(const json::Value &args, const char *name);

/** An end while a joint is made: where its frame stands in the sub-assembly. */
struct Picked {
    End end;
    bool centred = false;
    std::string source; ///< The part.
    kernel::Motion body;        ///< Where the instance that moves stands.
    kernel::Motion in_body;     ///< Where the part is in it.

    kernel::Motion part() const { return kernel::then(in_body, body); }
    kernel::Motion frame() const { return kernel::then(motion_of(end.frame), part()); }
};

/** Reads a pick. What does not suit the type stays without a sort, for the message. */
std::variant<Picked, Clash> picked(const core::Model &model, const core::attach::Bodies &bodies, const std::string &parent, solver::Type type,
                                   const json::Value &pick, const char *field, bool &unsuited);

} // namespace assembly
