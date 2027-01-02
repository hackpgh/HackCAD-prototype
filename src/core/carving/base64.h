/**
 * @file
 * Bytes as letters (RFC 4648, with padding), for what a project keeps in JSON.
 */
#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace core::carving {

/** The bytes as letters. */
std::string to_base64(std::string_view bytes);

/** The bytes again; nothing for a text that to_base64() does not write. */
std::optional<std::string> from_base64(std::string_view text);

} // namespace core::carving
