/**
 * @file
 * Project types and tool sets (A-PROF-1): what a craft starts with, as data. Four types are built in, from
 * `data/profiles`; a space can change them and add more with files in `profiles` in its shared folder. Files are only ever
 * read, never run.
 */
#pragma once

#include "core/json.h"
#include "core/model.h"
#include "core/refusal.h"
#include "core/units.h"

#include <chrono>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core {

/** Something a profile names, with the words that people see. */
struct Named {
    std::string id;
    std::string name;

    /** Same ID and same name. */
    bool operator==(const Named &) const = default;
};

/** A project type. All lists are in the order in which the app shows them. */
struct ProjectType {
    std::string id;
    std::string name;
    std::string summary;  ///< The line below the name on the start screen.
    std::string based_on; ///< The built-in type that this one is or was made from.
    std::vector<Named> templates;
    Units units = Units::mm; ///< What a new project starts with.
    std::vector<Named> toolbar;
    std::vector<Named> shelves;
    std::vector<std::string> tool_sets; ///< IDs of those that are part of the type.
    std::string drawing_template;
    std::vector<Named> exports; ///< File formats, the preferred one first.
};

/** Tools of another craft that can be added to a project. */
struct ToolSet {
    std::string id;
    std::string name;
    std::string summary; ///< A few words on what it brings.
    std::vector<Named> toolbar;
    std::vector<Named> shelves;
};

/** A file that was ignored, and why. */
struct FaultyFile {
    std::string file;   ///< Its name, without the folder.
    std::string reason; ///< Sentences that name the key.
};

/** All project types and tool sets, and what was wrong with the files of the space. */
struct Profiles {
    /** The tools of every type, before its own (R-TYPE-017 C1); no type's `toolbar` has them (C6). */
    std::vector<Named> common;
    std::vector<ProjectType> types; ///< The built-in ones first, then the space's in the order of their file names.
    std::vector<ToolSet> tool_sets;
    bool reached = true; ///< False when the space folder is not there or did not answer in time.
    std::vector<FaultyFile> faulty;
    std::vector<std::string> notes; ///< Lines for the log, such as names that this version does not know. Each once.
};

/** A file of the space folder: its text, or why it could not be read. */
struct ProfileFile {
    std::string name;
    std::variant<std::string, Refusal> text;
};

/** Reads the files with profiles of a space folder, in the order of their names; nothing when the folder is not there. */
using ReadProfiles = std::function<std::optional<std::vector<ProfileFile>>(const std::string &space_folder)>;

/** The real ReadProfiles: the `.json` files in `profiles`, without hidden ones. No such folder is no files. */
std::optional<std::vector<ProfileFile>> read_profile_files(const std::string &space_folder);

/**
 * The `.json` files in a folder of another one, without hidden ones, in the order of their names; also for printers
 * (printers.h). Nothing when `root` is not there; no such folder in it is no files.
 * @param too_large the reason given for a file of more than `largest` bytes, which is not read. A space's profile has a few
 *                  hundred bytes; the limit keeps a wrong file from filling the memory.
 */
std::optional<std::vector<ProfileFile>> read_json_files(const std::string &root, std::string_view folder, std::string_view too_large,
                                                        std::uintmax_t largest = 1'000'000);

/**
 * `read(folder)` on another thread, waited for at most `patience`. A drive that is gone can keep a program waiting for
 * minutes, and such a wait cannot be broken off, so nobody waits for that thread. Nothing when the folder is not there,
 * did not answer in time, or could not be read.
 */
std::optional<std::vector<ProfileFile>> read_in_time(const ReadProfiles &read, const std::string &folder,
                                                     std::chrono::milliseconds patience);

/** The files of data that the build put into the program: texts one after another, each followed by a zero; without names. */
std::vector<ProfileFile> embedded_files(std::string_view bytes);

/** The JSON of a file, without the byte order mark some editors write; the reason when it cannot be read or is not JSON. */
std::variant<json::Value, std::string> json_of(const ProfileFile &file);

/**
 * A name as an ID and a file name: `baltic-birch-18-mm` from "Baltic birch, 18 mm", at most 48 characters.
 * @param otherwise the ID when nothing of the name can be in one
 */
std::string id_of_name(std::string_view name, std::string_view otherwise);

/** The built-in types, changed and extended by the files. A faulty file is ignored as a whole. */
Profiles make_profiles(const std::vector<ProfileFile> &files);

/** The built-in types alone, made once. */
const Profiles &builtin_profiles();

/**
 * The same from the files of a space folder. When the folder does not answer in time, the result has the built-in types,
 * and the attempt is left to end by itself.
 * @param space_folder in UTF-8; empty when the space has none
 */
Profiles load_profiles(const std::string &space_folder, const ReadProfiles &read = &read_profile_files,
                       std::chrono::milliseconds patience = std::chrono::seconds(2));

/** The type with an ID, or null. */
const ProjectType *find_type(const Profiles &profiles, std::string_view id);

/** The type to open a project as: its own, or the built-in one that was made from when its own is not there. */
const ProjectType &type_of(const Profiles &profiles, const Model &model);

/** A new, empty project of a type. */
Model new_model(const ProjectType &type);

/** The tool sets that can be added to a type: those that are not part of it. */
std::vector<std::string> addable(const Profiles &profiles, const ProjectType &type);

/** As `profiles` in the schema says. */
json::Value to_json(const Profiles &profiles);

} // namespace core
