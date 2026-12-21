/**
 * @file
 * The names of exported files (R-XCH-003 C5).
 */
#pragma once

#include <functional>
#include <string>
#include <vector>

namespace core::exchange {

/** A name without what a file name cannot hold on any system: each such character becomes `-`. Never empty. */
std::string safe_name(const std::string &name);

/**
 * Gives each file a name of its own: the second of two that are the same, also in small and capital letters, gets `-2`, the next `-3`. A
 * name that is there once is never changed.
 * @param names without their ending
 * @param extension such as `stl`
 * @param is_taken whether a name with its ending may not be used, as when a file has it already; may be null
 */
std::vector<std::string> file_names(const std::vector<std::string> &names, const std::string &extension,
                                    const std::function<bool(const std::string &)> &is_taken = {});

} // namespace core::exchange
