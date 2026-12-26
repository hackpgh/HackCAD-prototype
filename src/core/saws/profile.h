/**
 * @file
 * Saw profiles (A-PROF-1, R-WOOD-004 C4): how wide the cut of a saw of the space is and whether parts keep the way of the grain, as
 * data. One is built in, from `data/saws`; a space adds or replaces it with files in `saws` of its shared folder. Files are only read.
 */
#pragma once

#include "core/json.h"
#include "core/profiles.h"

#include <chrono>
#include <optional>
#include <string>
#include <vector>

namespace core::saws {

/** A saw. */
struct SawProfile {
    std::string id;
    std::string name;
    /** What the blade turns into dust at each cut, in mm. The shipped 1/8 in is a full-kerf blade: Freud states 0.126 in for its P410. */
    double kerf = 0;
    bool keep_grain = true; ///< Whether parts stay as they lie on the sheet, so that the grain runs as it was chosen.
    bool space = false;
    std::string file; ///< Of a space's profile.
};

/** All saws, and what was wrong with the files of the space. */
struct SawProfiles {
    std::vector<SawProfile> profiles; ///< The built-in one first.
    std::vector<FaultyFile> faulty;
    bool reached = true; ///< False when the space folder did not answer in time.
};

/** The built-in saw, changed and extended by files. A faulty file is ignored as a whole. */
SawProfiles make_saw_profiles(const std::vector<ProfileFile> &files);

/** The `.json` files in `saws` of a folder; nothing when the folder is not there. */
std::optional<std::vector<ProfileFile>> read_saw_files(const std::string &space_folder);

/** The saws of a space folder, read on another thread for at most `patience`; the built-in one without a folder. */
SawProfiles load_saw_profiles(const std::string &space_folder, const ReadProfiles &read = &read_saw_files,
                              std::chrono::milliseconds patience = std::chrono::seconds(2));

/** As `saw_profiles` in the schema says. */
json::Value to_json(const SawProfiles &profiles);

} // namespace core::saws
