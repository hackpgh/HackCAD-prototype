/**
 * @file
 * Writes the files of an export, all of them or none (R-XCH-003 C7).
 */
#pragma once

#include "core/disk.h"
#include "core/refusal.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace core::exchange {

/** One file to write. */
struct OutFile {
    std::string path;                   ///< UTF-8, with its folder.
    std::function<std::string()> bytes; ///< Asked once, when it is its turn, so that only one file is in memory.
};

/** Told how much of a file is written, from 0 to 1; true stops the export. */
using Progress = std::function<bool(std::size_t file, double done)>;

/** How an export ended: written, or neither a new nor a half-written file is left. */
struct WriteEnd {
    bool stopped = false;
    std::optional<Refusal> refusal;
    std::size_t file = 0; ///< Of a refusal: the file it is about.
};

/**
 * Writes files, over those that are there. Each goes to a file beside its place first; when all are complete they take their places, and
 * what was there comes back when one of them cannot.
 */
WriteEnd write_files(const std::vector<OutFile> &files, disk::Disk &disk, const Progress &progress = {});

} // namespace core::exchange
