/**
 * @file
 * The command types and what each does to a document (A-DOC-1 P4).
 */
#pragma once

#include "core/model.h"

#include <map>
#include <string>
#include <variant>
#include <vector>

namespace core {

/** What a command made of a model. */
struct Applied {
    Model model;
    std::string name; ///< The name of what it worked on, for the Edit menu.
    bool follows = false; ///< It finishes what the command before it began, and is taken back with it when there is one.
    std::vector<std::string> notices = {}; ///< What the member is told of it, such as where a driven joint stopped.
};

/** What a command does: the changed model, or the reason why not. It gets arguments that fit its rule, and changes nothing. */
using ApplyCommand = std::variant<Applied, Refusal> (*)(const Model &before, const json::Value &args);

/**
 * Whether a command, with these arguments, names faces or edges of bodies (A-API-1 K5). Their numbers mean others once a body is
 * rebuilt, so hc_execute() lets such a command wait for the bodies, and refuses it with HC_BUSY when they are not ready or have been
 * replaced. It gets the arguments as they were sent, before they are checked against the rule.
 */
using NeedsBodies = bool (*)(const json::Value &args);

/** For a command that names faces or edges whatever its arguments are. */
bool always_needs_bodies(const json::Value &args);

/** One command type. */
struct CommandType {
    /** What the whole command must look like, as JSON Schema; `hc_schema.json` has it as `command:<type>`. */
    const json::Value *rule;
    ApplyCommand apply;                 ///< What it does.
    NeedsBodies needs_bodies = nullptr; ///< Whether it names faces or edges of bodies; null when it never does.
};

/** Command types by name. */
using Registry = std::map<std::string, CommandType, std::less<>>;

/**
 * One command type in the table of a module (core/modules.h): its name, what it does, and whether it names faces or edges of
 * bodies. Its rule is found in the schema by the name. A command whose rule takes a `face_name` or an `edge_name` must say when
 * it needs the bodies; schema_test.cpp fails when it does not.
 */
struct Command {
    const char *name;
    ApplyCommand apply;
    NeedsBodies needs_bodies = nullptr; ///< Null: it never names them.
};

/** All commands of HackCAD: those of every module (core/modules.h). */
const Registry &builtin_commands();

} // namespace core
