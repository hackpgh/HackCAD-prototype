// Imports for tests: from the bytes of a file to the command that brings it in, as the application does it.
#pragma once

#include "core/exchange/import_file.h"
#include "core/json.h"
#include "core/refusal.h"

#include "commands.h"

#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>

namespace imports {

// What is in a file; throws the reason when it cannot be read.
inline json::Value taken(const std::string &name, std::string_view bytes) {
    const auto read = core::exchange::read_import_file(name, bytes);
    if (const auto *refusal = std::get_if<core::Refusal>(&read))
        throw std::runtime_error(name + ": " + refusal->reason);
    return std::get<json::Value>(read);
}

inline std::string arguments(const std::string &name, std::string_view bytes, const std::string &as, double scale = 1) {
    return json::write(core::exchange::command_of(taken(name, bytes), as, scale));
}

inline std::string command(const std::string &name, std::string_view bytes, const std::string &as, double scale = 1) {
    return commands::make("import", arguments(name, bytes, as, scale));
}

// The arguments of move_reference that put a reference without a turn at a place.
inline std::string shifted(const std::string &feature, double x, double y, double z) {
    return R"({"feature":")" + feature + R"(","at":[1,0,0,0,1,0,0,0,1,)" + std::to_string(x) + "," + std::to_string(y) + "," + std::to_string(z) + "]}";
}

} // namespace imports
