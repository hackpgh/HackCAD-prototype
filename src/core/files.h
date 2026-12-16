/**
 * @file
 * The `.hackcad` file: a zip with `manifest.json`, `document.json` and whatever else was in it (A-FILE-1).
 */
#pragma once

#include "core/disk.h"
#include "core/model.h"
#include "core/naming/scheme.h"
#include "core/zip.h"

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core {

/** The two JSON texts of a project, which an upgrade changes together. */
struct Contents {
    json::Object manifest, document;
};

/** The versions of the file format. */
struct Format {
    /** Step N turns version N into version N + 1. It must give the same result for the same contents. */
    std::vector<Contents (*)(Contents)> upgrades;

    /** The version that is written. */
    int version() const { return static_cast<int>(upgrades.size()); }
};

/** The format of this HackCAD. To change the format, add a step here and a sample file to the tests. */
const Format &current_format();

/** Everything in a project file that is not the model. It does not change while the project is open. */
struct Extras {
    json::Object manifest;           ///< As read, with the fields that are not known.
    std::vector<zip::Entry> entries; ///< In their order; those of the two JSON texts are empty.
};

/** An open project file. */
struct Project {
    Model model;
    std::shared_ptr<const Extras> extras; ///< Null for a project that was never saved.
    std::string name = {}; ///< What a project without a file is called; empty when nobody named it.
};

/** The refusal of a file from a newer HackCAD, which can be opened when the member agrees. */
struct NewerFile {
    std::string reason;
    std::string app_version; ///< The HackCAD that wrote it.
};

/** How a file is opened. */
struct Opening {
    bool even_if_newer = false;
    const Format *format = &current_format();
    const naming::Scheme *names = &naming::current_scheme();
    std::size_t limit = std::size_t{1} << 30; ///< For both JSON texts together, unpacked.
};

/** The IDs as a file and the journal have them. */
json::Value write_tool_sets(const Model &model);
/** Reads them from `manifest.json` or the journal; none when the member is missing, as in an older file. */
std::vector<std::string> read_tool_sets(const json::Value *value);

/** Opens a project file. The reason of a refusal is a whole sentence with the name of the file. */
std::variant<Project, Refusal, NewerFile> open(const std::string &path, const Opening &how = {});

/** Opens the bytes of a project file that was read from `path`. */
std::variant<Project, Refusal, NewerFile> open_bytes(std::string_view bytes, const std::string &path,
                                                     const Opening &how = {});

/** The bytes of a project file. Equal projects give equal bytes. */
std::string pack(const Model &model, const Extras *extras, const Format &format = current_format());

/**
 * Puts the bytes of a project in the place of a file, completely or not at all. An older file of an earlier format is
 * kept beside it first, as `name.v0.hackcad`. Returns a reason that fits behind "Can't save:".
 */
std::optional<Refusal> save(std::string_view bytes, const std::string &path, disk::Disk &disk = disk::real());

} // namespace core
