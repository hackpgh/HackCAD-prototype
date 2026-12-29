/**
 * @file
 * The persistent name of a face or an edge, as files have it (A-NAME-1). body.h finds what it names.
 */
#pragma once

#include "core/json.h"
#include "core/naming/reference.h"

#include <memory>
#include <optional>
#include <string>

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

} // namespace core::attach
