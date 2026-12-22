/**
 * @file
 * Installs signed library packages (R-APP-019): a package is checked against the keys built into the app and those the
 * space's admin added, holds data only, goes in completely or not at all, and is not older than the one installed unless
 * the admin confirms it.
 *
 * A package is a zip archive with `package.json` (its `name` and `version`) and the part files, followed by one line
 * `HackCAD signature 1 <key> <signature>`: the ID of the key and, in hexadecimal, the ECDSA P-256 signature with SHA-256
 * over every byte before that line (`tools/sign_package.py` makes both). It is installed into `<library>/<name>`, where
 * the library loads its parts. The core checks no signature itself: the app hands it the system's check.
 */
#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace library {

/** A key that packages may be signed with. */
struct PackageKey {
    std::string id;         ///< As named in a package's signature line.
    std::string public_key; ///< SubjectPublicKeyInfo DER of a P-256 key.
};

/**
 * Whether `signature` was made over `message` with the private half of `public_key`; nothing when this computer cannot
 * check signatures.
 */
using CheckSignature =
    std::function<std::optional<bool>(std::string_view public_key, std::string_view message, std::string_view signature)>;

/** How a package is installed. */
struct PackageOptions {
    std::vector<PackageKey> keys;
    CheckSignature check;
    bool older_confirmed = false; ///< The admin confirmed a package older than the one installed (C5).
    /** Called after each file is written into the new copy; tests stop an installation here. */
    std::function<void(std::size_t written)> after_file;
};

/** What became of a package. */
struct PackageOutcome {
    enum class Kind {
        installed,
        refused,
        older, ///< Older than the one installed: install again with `older_confirmed` once the admin agrees.
    };
    Kind kind = Kind::refused;
    std::string reason;  ///< Why it is refused, or the question for the admin.
    std::string name;    ///< Of the package, when it could be read.
    std::string version; ///< Of the package, when it could be read.
};

/** The keys built into the app, then those in `keys` of the space's shared folder (`<id>.key`, the key in hexadecimal). */
std::vector<PackageKey> package_keys(const std::string &space_folder);

/**
 * Installs a package into a library folder (`library` of the space's or the member's folder). The installed package stays
 * as it was unless the outcome is `installed`.
 */
PackageOutcome install_package(const std::string &library_folder, std::string_view package, const PackageOptions &options);

/** Finishes or takes back an installation that stopped half way, so that each package is complete: call it at start. */
void recover_packages(const std::string &library_folder);

/** The version of an installed package; empty when there is none. */
std::string installed_version(const std::string &library_folder, const std::string &name);

} // namespace library
