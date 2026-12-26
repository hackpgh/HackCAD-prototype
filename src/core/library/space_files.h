/**
 * @file
 * The files of a space library (space.h): where each one is, names that are safe to make, and writing a part onto a shelf.
 */
#pragma once

#include "core/library/part.h"
#include "core/refusal.h"

#include <optional>
#include <string>
#include <string_view>
#include <variant>

namespace library::space_files {

/** The folders of a space: approved parts, requests, and replaced versions (space.h). */
inline constexpr std::string_view SHELF = "library", REQUESTS = "library-requests", EARLIER = "library-earlier",
                                  SUGGESTIONS = "library-suggestions";
/** The end of the name of what a request says about itself. */
inline constexpr std::string_view ABOUT = ".request.json";
/** The space's settings for its library, in SHELF. */
inline constexpr std::string_view SETTINGS = "approval.settings";
/** The reason given for a file that is too large. */
inline constexpr std::string_view TOO_LARGE = "The file is too large for a library part.";

/** Whether a member may make files in a folder of a space, or in the space when that folder is not there yet: a probe is made. */
bool may_write(const std::string &space_folder, std::string_view sub);

/** Whether the space asks for approval (R-LIB-008 C6): no unless its settings say yes. */
bool asks_for_approval(const std::string &space_folder);

/** Why a part may not be put in a library: a built-in ID, or one that makes no safe file name (R-LIB-007 C2). */
std::optional<core::Refusal> not_sendable(const Part &part);

/** A text read as a part for a library; the reason, "The file is not a library part: ...", when it is none. */
std::variant<Part, core::Refusal> part_of_file(std::string_view text, Origin origin);

/** A text about to be saved, sent or published, read as part_of_file() does and refused as not_sendable() says, in that order. */
std::variant<Part, core::Refusal> sendable_part(std::string_view text, Origin origin);

/**
 * Writes a part into `library` of a folder, over the file that holds it already or as `<id>.json`, in one step (R-LIB-007 C3).
 * With `keep`, the version it replaces is kept in EARLIER (R-LIB-008 C7).
 */
std::optional<core::Refusal> put_on_shelf(const std::string &folder, const Part &part, const std::string &text, bool keep);

/** The file in `library` of a folder that holds a part, as a full path; empty when none does. */
std::string shelf_file(const std::string &folder, const std::string &id);

/** Makes the folders of a file and writes it in one step. */
std::optional<core::Refusal> put_file(const std::string &path, const std::string &bytes);

/** A name made of a version for a file: letters, digits, `.`, `-` and `_`, others as `_`. */
std::string file_safe(std::string_view text);

} // namespace library::space_files
