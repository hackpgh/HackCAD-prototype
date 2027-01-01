/**
 * @file
 * What the views have in common that work out a board, a plate or a case before its command makes it.
 */
#pragma once

#include "core/command_support.h"
#include "core/eval/model_steps.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"

#include <functional>
#include <initializer_list>
#include <string>

namespace core::electronics {

/** The answer that only says why it cannot be made. */
inline json::Value problem(const std::string &reason) { return {json::Object{{"problem", {reason}}}}; }

/** The step that a command made, as the first of the part it added last, or changed. */
const Feature &made_by(const Model &after, const json::Value &settings);

/** A view that can be read apart, as one that is read at once. */
template <json::Value (*read)(const Model &, const json::Value &, const std::function<bool()> &)> json::Value beside(const Session &session, const json::Value &args) {
    return read(*session.document().snapshot(), args, [] { return false; });
}

/** Settings with a plain 0 for a length that is typed as one, which formulas of lengths do not come to. */
json::Value with_zeros(const Model &before, const json::Value &args, std::initializer_list<const char *> lengths);

} // namespace core::electronics
