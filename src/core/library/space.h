/**
 * @file
 * The library of a space on a shared folder (R-LIB-007, R-LIB-008, A-LIB-1): read in the background with a time limit, kept as a
 * local copy for when the folder cannot be reached, and parts sent to it waiting for an admin's approval.
 *
 * The shared folder holds:
 * - `library/`: the approved parts, one `.json` file each, which everyone reads (R-LIB-001). Who may write to it is the admin
 *   (R-LIB-008 C2); the drive's permissions decide, HackCAD keeps no accounts.
 * - `library/approval.settings`: the space's settings for its library, `{"askForApproval": true}`, which is off without the
 *   file; in the approved folder so that only an admin changes them, and not a `.json` file, so that no reader of parts takes it
 *   for one.
 * - `library-requests/`: a part waiting for approval, `<id>.json`, with `<id>.request.json`: `owner`, `sent`, `state`
 *   (`waiting` or `returned`) and the `reason` of a return.
 * - `library-earlier/`: each replaced version, `<id>@<version>.json`, so that it can be brought back (R-LIB-008 C7).
 * - `library-suggestions/<id>/`: suggestions to the owner of a part (R-LIB-010, publish.h).
 *
 * Every file is written to another one first and takes the place in one step (R-LIB-007 C3), so that a reader never sees half of
 * one. Nothing in a file is run, loaded or followed; a faulty file is skipped and named (C7).
 */
#pragma once

#include "core/json.h"
#include "core/library/part.h"
#include "core/profiles.h"
#include "core/refusal.h"

#include <chrono>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace library {

/** How long one reading of a space folder may take before the library is shown without it (R-LIB-007 C4). */
inline constexpr std::chrono::milliseconds SPACE_PATIENCE{5000};

/** A part sent to the space library, as its owner and the admin see it (R-LIB-008 C1). */
struct Request {
    std::string id;                ///< The part's ID: the name of its files.
    std::string owner, sent;       ///< Who sent it, and the date.
    std::string state = "waiting"; ///< `waiting` or `returned`.
    std::string reason;            ///< Why it was returned.
    std::string text;              ///< The part's file.
    std::string fault;             ///< Why its files cannot be read; empty when they can.
};

/** A suggestion to the owner of a part of the space (R-LIB-010 C2): publish.h stores and reads them. */
struct Suggestion {
    std::string part, number; ///< The part's ID, and the suggestion's number from 1.
    std::string author, date, text;
    std::string state = "open"; ///< `open`, `taken` or `closed`.
    std::string reply;          ///< The owner's, when it was closed.
    bool copy = false;          ///< Whether a changed copy comes with it.
};

/** The most suggestions that are read for one part. */
inline constexpr std::size_t MOST_SUGGESTIONS = 1000;
/** The longest text of a suggestion or a reply, in bytes. */
inline constexpr std::size_t LONGEST_TEXT = 10000;

/** What one reading of a space folder found, for one member. */
struct SpaceRead {
    std::vector<core::ProfileFile> files; ///< Those of `library`, as read_library_files() gives them.
    bool admin = false;                   ///< Whether this member may write to `library` (R-LIB-008 C2).
    bool ask_for_approval = false;        ///< The space's setting (C6).
    std::vector<Request> requests;        ///< Those this member may see: their own, or every one for the admin (C1).
    std::vector<Suggestion> suggestions;  ///< The open ones to the parts that this member owns (R-LIB-010 C3).
};

/** Reads a space folder for a member; nothing when it is not there or cannot be read. Tests put in one that hangs. */
using ReadSpace = std::function<std::optional<SpaceRead>(const std::string &space_folder, const std::string &member)>;

/** The real ReadSpace. */
std::optional<SpaceRead> read_space(const std::string &space_folder, const std::string &member);

/** Whether a member may write to the approved folder of a space: whether a file can be made there (R-LIB-008 C2). */
bool may_approve(const std::string &space_folder);

/** What reading the library is given. */
struct Reading {
    std::string space, member;          ///< The folders; empty when there is none.
    std::string cache;                  ///< The file of the local copy of the space library; empty for none (R-LIB-007 C5).
    std::string who;                    ///< The member's name, as requests name their owner.
    bool try_space = true;              ///< False: the local copy only, for a first look while the folder is read.
    std::chrono::milliseconds patience = SPACE_PATIENCE;
};

/** The library with the state of the space it comes from. */
struct SpaceLibrary {
    Library library;
    /** `none`: no space folder; `reached`; `offline`: not reached, its parts from the local copy; `waiting`: not read yet. */
    std::string state = "none";
    SpaceRead space; ///< As read; empty when it was not reached.
};

/**
 * The built-in library, the space's parts and the member's own (R-LIB-007 C1): the space folder read on another thread for at
 * most `patience` (C4); its parts written to the local copy when it is reached, and taken from that copy when it is not (C5).
 */
SpaceLibrary load_library(const Reading &reading, const ReadSpace &read = read_space);

/** The local copy of a space library: its files, when the copy is of that folder (R-LIB-007 C5). */
std::optional<std::vector<core::ProfileFile>> read_copy(const std::string &cache, const std::string &space_folder);

/** Keeps the files of a space library in the local copy; the reason when it cannot. */
std::optional<core::Refusal> write_copy(const std::string &cache, const std::string &space_folder, const std::vector<core::ProfileFile> &files);

/**
 * Saves a part's file in a library (R-LIB-007 C2, C3): in `library` of the member's folder for Origin::user, `<id>.json` or the
 * file that holds the part already; the built-in library and a part with a built-in ID are refused.
 */
std::optional<core::Refusal> save_part(Origin where, const std::string &folder, const std::string &text);

/**
 * Sends a part to the space library (R-LIB-008 C1, C6): a request when the space asks for approval, else onto its shelf at once.
 * A part whose ID is built in, or that another member's waiting request has, is refused.
 * @return `request` or `shelf`
 */
std::variant<std::string, core::Refusal> send_part(const std::string &space_folder, const std::string &who, const std::string &text,
                                                   const std::string &date);

/** Why a part does not build in one of its sizes, naming the size; nothing when it builds in every one (R-LIB-008 C5). */
std::optional<core::Refusal> fails_to_build(const Part &part);

/** Approves a request (C4, C5): only by an admin, only when it builds; the earlier version is kept (C7). */
std::optional<core::Refusal> approve(const std::string &space_folder, const std::string &id);

/** Returns a request to its owner with a reason that is not empty (C3, C4); only by an admin. */
std::optional<core::Refusal> return_part(const std::string &space_folder, const std::string &id, const std::string &reason);

/** The versions of a part kept when they were replaced, oldest first (C7). */
std::vector<std::string> earlier_versions(const std::string &space_folder, const std::string &id);

/** Brings a kept version back onto the shelf, keeping the one it replaces (C7); only by an admin. */
std::optional<core::Refusal> bring_back(const std::string &space_folder, const std::string &id, const std::string &version);

/** Switches "Ask for approval" (C6); only by an admin. */
std::optional<core::Refusal> set_ask_for_approval(const std::string &space_folder, bool ask);

/**
 * What a new version changes (DLG-LIB-04 E3): rows of `what`, `old` and `new` for its version, name, sizes, the settings
 * others may change, and the values of its sizes. Every row is new for a part without an earlier version.
 */
json::Array changes(const Part *earlier, const Part &now);

} // namespace library
