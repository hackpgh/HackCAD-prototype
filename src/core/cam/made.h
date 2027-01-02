/**
 * @file
 * Which step of the history made a face of a part (R-CAM-009 C1): the operations take their sizes from it.
 */
#pragma once

#include "core/attach/body.h"
#include "core/model.h"

#include <cstdint>
#include <functional>
#include <map>
#include <string>

namespace core::cam {

/** The steps of a project, by ID. */
using Steps = std::map<std::string, const Feature *, std::less<>>;
Steps steps_of(const Model &model);

/** The step that made a face first, before any copies, and what the face is there. */
struct Made {
    const Feature *step = nullptr;
    std::string role = {};
};
Made maker(const Steps &steps, const attach::Body &body, std::uint32_t face);

/** That the reliefs of a body made from depth pictures (R-CAM-031) are left uncut, with their names; empty when the body shows none. */
std::string uncut_reliefs(const Model &model, const std::string &body);

/** A word among the parameters of a step; empty when it has none. */
std::string setting(const Feature &step, const char *name);

} // namespace core::cam
