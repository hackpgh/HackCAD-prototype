#include "core/commands.h"

#include "core/modules.h"

namespace core {

bool always_needs_bodies(const json::Value &) { return true; }

const Registry &builtin_commands() {
    static const Registry commands = commands_of(modules());
    return commands;
}

} // namespace core
