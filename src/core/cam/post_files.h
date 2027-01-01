/**
 * @file
 * Puts the files of a job into a folder, all of them or none (R-CAM-024 C20).
 */
#pragma once

#include "core/disk.h"

#include <string>
#include <string_view>
#include <vector>

namespace core::cam {

/** What to do when a file of that name is there already. */
enum class Existing { ask, replace, rename };

struct NamedText {
    std::string name, text;
};

/** What became of it. */
struct Saving {
    enum class State { saved, exists, failed };
    State state = State::failed;
    std::vector<std::string> names = {};    ///< Of the files that were saved,
    std::vector<std::string> existing = {}; ///< or of those that are there already.
    std::string problem = {};               ///< Why nothing was saved, in one sentence.
};

/** A text as a part of a file name that any controller and any stick can take: small letters, digits and `-`; `job` when nothing of it can be in one. */
std::string file_slug(std::string_view text);

/** Whether two names are of one file on a disk or a card that does not tell capital letters from small ones. */
bool same_name(std::string_view a, std::string_view b);

/** Saves the files; when anything goes wrong the folder is as before. With `rename` all of them get the same number behind the first part of their name. Two that share a name are not saved. */
Saving save_files(const std::string &folder, std::vector<NamedText> files, std::size_t stem, Existing existing, disk::Disk &disk);

} // namespace core::cam
