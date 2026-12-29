/**
 * @file
 * One folder of small files in a space folder, such as its stocks or its bits (A-LIB-1, A-PROF-1): read in time, with a local
 * copy that serves while the space is away, and the reason why somebody cannot change what is in it.
 */
#pragma once

#include "core/json.h"
#include "core/profiles.h"
#include "core/refusal.h"

#include <chrono>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace library {

/** What was read from a space folder. */
struct SpaceFiles {
    std::vector<core::ProfileFile> files;
    std::string refused = {}; ///< Why this member cannot change them; empty when they can.
};

/** Reads these files of a space folder; nothing when it is not there. */
using ReadSpaceFiles = std::function<std::optional<SpaceFiles>(const std::string &space_folder)>;

/** Where files are read; folders in UTF-8, empty for none. */
struct LayerReading {
    std::string space = {}, member = {};
    std::string cache = {}; ///< The file with the local copy of the space's files.
    bool try_space = true;  ///< False to take the copy at once.
    std::chrono::milliseconds patience = std::chrono::seconds(2);
};

/** What `stock_reading` in the schema says, which has checked it. */
LayerReading reading_of(const json::Value &given);

/** The files of a space, or its local copy. */
struct SpaceLayer {
    /** `none` without a space folder, `reached`, `offline` while a copy serves, or `waiting` when the folder was not tried. */
    std::string state = "none";
    std::string refused = {}; ///< As in SpaceFiles.
    std::optional<std::vector<core::ProfileFile>> files = {};
    std::string copied = {}; ///< The day the space was reached last, such as `2026-12-28`, when the files are those of the copy.
};

/** Reads the files of `reading.space` on another thread for as long as it may take, and otherwise its copy. */
SpaceLayer read_space_layer(const LayerReading &reading, const ReadSpaceFiles &read);

/** The files with the reason of `refuse`: a ReadSpaceFiles made of the two functions that a library has. */
std::optional<SpaceFiles> read_space_files(const std::string &space_folder, std::optional<std::vector<core::ProfileFile>> (*files)(const std::string &),
                                           std::optional<core::Refusal> (*refuse)(const std::string &));

/**
 * Why the files in a folder of a space cannot be changed here: it is away, or asks for approval and this member cannot give it.
 * @param instead what to do then, such as "Keep the sizes in your own library"
 */
std::optional<core::Refusal> refuse_space_folder(const std::string &space_folder, std::string_view folder, const std::string &instead);

} // namespace library
