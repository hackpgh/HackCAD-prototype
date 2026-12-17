#include "core/commands.h"

#include "core/modules.h"

namespace core {

const Registry &builtin_commands() {
    static const Registry commands = commands_of(modules());
    return commands;
}

} // namespace core
