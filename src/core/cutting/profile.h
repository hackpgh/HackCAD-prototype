/**
 * @file
 * Cutting profiles (R-XCH-013 C1 to C3): how a laser cutter or a router of the space wants its files, as data. Two are built in,
 * from `data/cutting`; a space adds or replaces them with files in `cutting` of its shared folder. Files are only read, never run.
 */
#pragma once

#include "core/cutting/contours.h"
#include "core/json.h"
#include "core/profiles.h"

#include <chrono>
#include <string>
#include <string_view>
#include <vector>

namespace core::cutting {

/** Where one operation goes in a file. */
struct Layer {
    std::string name;   ///< Of the DXF layer and the SVG group, such as "CUT".
    std::string colour; ///< #RRGGBB.
    double width = 0;   ///< Of the line, in mm.
};

/** A cutting profile. */
struct CutProfile {
    std::string id;
    std::string name;
    std::string format; ///< "dxf" or "svg".
    Layer cut, score, engrave;
    double kerf = 0; ///< Proposed, in mm.
    bool space = false;
    std::string file; ///< Of a space's profile.
};

/** All cutting profiles, and what was wrong with the files of the space. */
struct CutProfiles {
    std::vector<CutProfile> profiles; ///< The built-in ones first.
    std::vector<FaultyFile> faulty;
    bool reached = true; ///< False when the space folder did not answer in time.
};

/** The layer of an operation; that of cutting for leave_out, which nothing is written for. */
const Layer &layer_of(const CutProfile &profile, Operation operation);

/** The built-in profiles, changed and extended by files. A faulty file is ignored as a whole. */
CutProfiles make_cut_profiles(const std::vector<ProfileFile> &files);

/** The `.json` files in `cutting` of a folder; nothing when the folder is not there. */
std::optional<std::vector<ProfileFile>> read_cut_files(const std::string &space_folder);

/** The profiles of a space folder, read on another thread for at most `patience`; the built-in ones without one. */
CutProfiles load_cut_profiles(const std::string &space_folder, const ReadProfiles &read = &read_cut_files,
                              std::chrono::milliseconds patience = std::chrono::seconds(2));

/** The profile with an ID, or null. */
const CutProfile *find_cut_profile(const CutProfiles &profiles, std::string_view id);

/** As `cut_profiles` in the schema says. */
json::Value to_json(const CutProfiles &profiles);

} // namespace core::cutting
