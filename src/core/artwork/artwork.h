/**
 * @file
 * The module `artwork`: text, drawings and scales on faces (R-FEAT-027 to R-FEAT-029).
 */
#pragma once

#include "core/artwork/drawing.h"
#include "core/commands.h"
#include "core/queries.h"
#include "core/session.h"

#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::artwork {

std::vector<Command> commands();
std::vector<NamedView> views();

/** What a member is told about a drawing (`drawing_report` in hc_schema.json): its size, its outlines and where some are open. */
json::Value report_json(const Drawing &drawing);

/** Keeps a text with the project, such as outlines or a depth picture, and gives the name it is found by, for `data`. */
json::Value keep_text(Model &model, std::string content);

/**
 * Keeps the drawing of a command, `args.drawing`, with the project (R-FEAT-027 C6) and puts the name it is found by into `ready` as
 * `data`; gives why it cannot. Does nothing when the command brings no drawing.
 */
std::optional<Refusal> keep_drawing(Model &model, const json::Value &args, json::Object &ready);

/** Puts the part of the face of a command, `args.face`, into `ready` as `part`; gives why it cannot. */
std::optional<Refusal> keep_part(const Model &model, const json::Value &args, json::Object &ready);

/** The model with settings, and their formulas, taken away from a feature. */
std::variant<Applied, Refusal> without(const Model &before, const std::string &feature, const std::vector<std::string> &settings);

} // namespace core::artwork
