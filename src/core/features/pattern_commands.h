/**
 * @file
 * The module `patterns` (R-FEAT-018 to R-FEAT-020, R-FEAT-035): the commands `add_pattern`, `edit_pattern`, `add_mirror`,
 * `edit_mirror`, `add_combine`, `edit_combine` and `add_idler_end`, and the view `idler_offer`, which says whether a mirrored
 * copy can be made an idler end.
 */
#pragma once

#include "core/commands.h"
#include "core/eval/cache.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/kernel/motion.h"
#include "core/queries.h"
#include "core/refusal.h"

#include <functional>
#include <string>
#include <variant>
#include <vector>

namespace core::pattern_commands {

/** What an unlinked mirror keeps (R-FEAT-019 C5): its shape as text, and the names of its faces, as a list for each face. */
struct KeptShape {
    std::string text;
    json::Array faces;
};

/** Reads a kept shape back from its text. */
using ShapeReader = std::function<kernel::Result<kernel::Shape>(const std::string &)>;

/**
 * What a mirror keeps of a solid when Keep linked goes off, or why it cannot (R-FEAT-019 C8): the shape is read back from its
 * text with `read_back` (the kernel's reader by default), and a shape that cannot be read back is refused, or the copy would be
 * lost together with its link.
 */
std::variant<KeptShape, Refusal> keep_shape(const eval::Solid &solid, const ShapeReader &read_back = kernel::shape_from_text);

/** The commands of the module. */
std::vector<Command> commands();

/** The views of the module: `idler_offer`. */
std::vector<NamedView> views();

} // namespace core::pattern_commands
