/**
 * @file
 * The command types and what each does to a document (A-DOC-1 P4).
 */
#pragma once

#include "core/model.h"

#include <map>
#include <string>
#include <utility>
#include <variant>

namespace core {

/** What a command made of a model. */
struct Applied {
    Model model;
    std::string name; ///< The name of what it worked on, for the Edit menu.
};

/** One command type. */
struct CommandType {
    /** What the whole command must look like, as JSON Schema; `hc_schema.json` has it as `command:<type>`. */
    const json::Value *rule;
    /** Gives the changed model, or the reason why not. It gets arguments that fit the rule, and changes nothing. */
    std::variant<Applied, Refusal> (*apply)(const Model &before, const json::Value &args);
};

/** Command types by name. */
using Registry = std::map<std::string, CommandType, std::less<>>;

/** One command type in the table of a module (core/modules.h): its name and what it does. Its rule is found in the schema by the name. */
using Command = std::pair<const char *, std::variant<Applied, Refusal> (*)(const Model &before, const json::Value &args)>;

/** All commands of HackCAD: those of every module (core/modules.h). */
const Registry &builtin_commands();

} // namespace core
