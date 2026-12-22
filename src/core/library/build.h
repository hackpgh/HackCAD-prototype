/**
 * @file
 * The shapes of library parts (R-LIB-001 C1, C7, R-LIB-003 C4) and the copies that a project keeps of them (C6, A-LIB-1 K2).
 */
#pragma once

#include "core/kernel/kernel.h"
#include "core/library/part.h"
#include "core/model.h"
#include "core/refusal.h"

#include <map>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace library {

/** The part alone as a project, its settings as a size has them, worked out. Refused when a setting of it has no value. */
std::variant<core::Model, core::Refusal> model_of(const Part &part, std::string_view size);

/** What the settings of a size are worth, in mm, degrees or as numbers, by name. */
std::variant<std::map<std::string, double, std::less<>>, core::Refusal> values_of(const Part &part, std::string_view size);

/** The solid of a size: all its bodies joined. Refused with the step that failed, or when it makes nothing. */
std::variant<kernel::Shape, core::Refusal> build(const Part &part, std::string_view size);

/** What a size cuts into its host (R-LIB-003 C4), in the part's frame; refused when it cuts nothing. */
std::variant<kernel::Shape, core::Refusal> footprint(const Part &part, std::string_view size);

/** Keeps a copy of a part in a project, as its file was; a copy of an older version is replaced (R-LIB-001 C6). */
void keep(core::Model &model, const Part &part);

/** The copies that a project keeps, read again; one that cannot be read is among `faulty` with its reason. */
Library kept(const core::Model &model);

} // namespace library
