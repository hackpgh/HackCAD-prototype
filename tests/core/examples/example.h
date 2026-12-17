// Examples of commands, one set per module of the core, for the schema test: tests/core/examples/all.h joins them.
#pragma once

#include <string>
#include <utility>
#include <vector>

namespace examples {

/** A command type and its arguments as JSON. */
using Example = std::pair<std::string, std::string>;

/** The examples of one module, in an order in which they can be run in a new document. They may start with commands of other modules. */
struct Set {
    std::string module; ///< As core::Module::name.
    std::vector<Example> commands;
};

/** A list followed by more. */
inline std::vector<Example> then(std::vector<Example> first, const std::vector<Example> &more) {
    first.insert(first.end(), more.begin(), more.end());
    return first;
}

} // namespace examples
