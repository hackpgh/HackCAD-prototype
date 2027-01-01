/**
 * @file
 * What the commands of a board from KiCad have in common (R-ELEC-020 to R-ELEC-022): taking in what the reader gave, and giving
 * what is new an ID. Each item keeps its ID when its file is read again (reloaded()).
 */
#pragma once

#include "core/commands.h"
#include "core/electronics/linked.h"
#include "core/json.h"
#include "core/model.h"
#include "core/refusal.h"

#include <string>
#include <variant>
#include <vector>

namespace core::electronics {

/** The board of `args.file`, as `linked_file` in the schema; its 3D models go into the project. */
std::variant<Linked, Refusal> take_file(Model &model, const json::Value &args);

/** Gives an ID to each part, pad, hole and piece of the outline that has none, and a name to each hole without one. */
void number_new(Model &model, Linked &link);

/**
 * The board as its file is now: what was there before has its ID again, by the identifier of KiCad or by its place and size (R-ELEC-021
 * C3); what is new has an ID from number_new(). Says what is different in `changes` and keeps what is no longer there in `gone`.
 */
Linked reloaded(Model &model, const Linked &before, Linked now);

/** The steps that are the bodies of the parts: new ones for parts without, none for parts that are gone, and a new name after a renamed part. */
void follow_parts(Applied &result, const std::string &layout, const Linked &before, const Linked &now);

/** Whether a step is the body of a part on a board from KiCad. */
bool is_linked_part(const Model &model, const std::string &feature);

/** The command `copy_linked_board` (R-ELEC-022). */
std::variant<Applied, Refusal> copy_linked_board(const Model &before, const json::Value &args);

/** Why a board cannot be copied; empty when it can. */
std::string copy_refused(const Linked &link);

} // namespace core::electronics
