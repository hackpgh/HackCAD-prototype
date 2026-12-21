/**
 * @file
 * How the commands of the features read the settings (`params`) of a feature: one place for fit, shell, split and edge
 * profile commands (A-API-1).
 */
#pragma once

#include "core/commands.h"

#include <string>

namespace features {

/** A setting of a feature, or null. */
inline const json::Value *param(const json::Object &params, const char *name) {
    const auto found = params.find(name);
    return found == params.end() ? nullptr : &found->second;
}

/** A text setting, or empty. */
inline std::string text_of(const json::Object &params, const char *name) {
    const auto *value = param(params, name);
    const auto *text = value ? value->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

} // namespace features
