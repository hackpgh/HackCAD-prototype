// Signed library packages (R-APP-019): checked, data only, all or nothing, no downgrade without the admin.
#include "core/library/package.h"

#include "core/disk.h"
#include "core/json.h"
#include "core/library/part.h"
#include "core/refusal.h"
#include "core/zip.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

namespace library {

namespace {

namespace fs = std::filesystem;

/** What starts the line with the signature at the end of a package. */
constexpr std::string_view SIGNATURE_LINE = "\nHackCAD signature ";
constexpr std::string_view MANIFEST = "package.json";
/** The manifest of an installed package: hidden, so that the library does not read it as a part. */
constexpr std::string_view INSTALLED_MANIFEST = ".package.json";

/**
 * The keys of HackCAD's own packages, in the same form as the space's `.key` files. None yet: the developer adds the
 * public half of the release key here once there is one (tools/sign_package.py keygen).
 */
const std::vector<PackageKey> &builtin_keys() {
    static const std::vector<PackageKey> keys;
    return keys;
}

/** Bytes written in hexadecimal; nothing when the text is anything else. */
std::optional<std::string> from_hex(std::string_view text) {
    const auto digit = [](char c) -> int {
        if (c >= '0' && c <= '9')
            return c - '0';
        if (c >= 'a' && c <= 'f')
            return c - 'a' + 10;
        if (c >= 'A' && c <= 'F')
            return c - 'A' + 10;
        return -1;
    };
    if (text.empty() || text.size() % 2 != 0)
        return std::nullopt;
    std::string bytes;
    for (std::size_t at = 0; at < text.size(); at += 2) {
        const int high = digit(text[at]), low = digit(text[at + 1]);
        if (high < 0 || low < 0)
            return std::nullopt;
        bytes += static_cast<char>(high * 16 + low);
    }
    return bytes;
}

/** The numbers of a version such as "1.10.2"; nothing for anything else. */
std::optional<std::vector<unsigned>> numbers_of(std::string_view version) {
    std::vector<unsigned> numbers{0};
    if (version.empty() || version.size() > 20 || version.front() == '.' || version.back() == '.')
        return std::nullopt;
    for (const char c : version) {
        if (c == '.' && numbers.size() < 4)
            numbers.push_back(0);
        else if (c >= '0' && c <= '9')
            numbers.back() = numbers.back() * 10 + static_cast<unsigned>(c - '0');
        else
            return std::nullopt;
    }
    return numbers;
}

bool good_name(std::string_view name) {
    return !name.empty() && name.size() <= 64 && name.front() != '-' &&
           std::all_of(name.begin(), name.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-'; });
}

/** Whether a zip entry is a symbolic link, as zip programs of Unix store one. */
bool is_link(const zip::Entry &entry) {
    constexpr unsigned UNIX = 3, TYPE = 0170000, LINK = 0120000;
    return (entry.made_by >> 8U) == UNIX && ((entry.attributes >> 16U) & TYPE) == LINK;
}

bool is_part_file(std::string_view name) {
    if (name.find('/') != std::string_view::npos || name.find('\\') != std::string_view::npos || name.starts_with(".") ||
        name.size() <= 5)
        return false;
    std::string extension(name.substr(name.size() - 5));
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; });
    return extension == ".json";
}

PackageOutcome refused(std::string reason, std::string name = {}, std::string version = {}) {
    return {.kind = PackageOutcome::Kind::refused, .reason = std::move(reason), .name = std::move(name), .version = std::move(version)};
}

/** The bytes before the signature, once the signature is found valid; otherwise why not. */
std::variant<std::string_view, PackageOutcome> signed_content(std::string_view package, const PackageOptions &options) {
    const auto line = package.rfind(SIGNATURE_LINE);
    if (line == std::string_view::npos)
        return refused("The package is not signed, so where it comes from cannot be checked.");
    auto rest = package.substr(line + SIGNATURE_LINE.size());
    if (rest.ends_with('\n'))
        rest.remove_suffix(1);
    const auto first = rest.find(' '), second = first == std::string_view::npos ? first : rest.find(' ', first + 1);
    const auto signature = second == std::string_view::npos ? std::nullopt : from_hex(rest.substr(second + 1));
    if (!signature || rest.substr(0, first) != "1")
        return refused("The package was changed after it was signed.");
    const auto key_id = rest.substr(first + 1, second - first - 1);
    const auto key = std::find_if(options.keys.begin(), options.keys.end(), [&](const PackageKey &known) { return known.id == key_id; });
    if (key == options.keys.end())
        return refused("The package is signed by an unknown signer (key \"" + std::string(key_id) +
                       "\"). The space's admin can add the key to the folder keys.");
    const auto content = package.substr(0, line);
    const auto valid = options.check ? options.check(key->public_key, content, *signature) : std::nullopt;
    if (!valid)
        return refused("This computer cannot check signatures, so no package is installed.");
    if (!*valid)
        return refused("The package was changed after it was signed.");
    return content;
}

/** The files of a package, the manifest first, once each is found to be data; otherwise why not. */
std::variant<std::vector<std::pair<std::string, std::string>>, PackageOutcome> data_files(std::string_view content) {
    auto archive = zip::read(content);
    if (const auto *refusal = std::get_if<core::Refusal>(&archive))
        return refused("The package is damaged: " + refusal->reason);
    std::vector<std::pair<std::string, std::string>> files;
    for (const auto &entry : std::get<std::vector<zip::Entry>>(archive)) {
        if (is_link(entry))
            return refused("\"" + entry.name + "\" is a link. A package holds no links.");
        if (entry.name != MANIFEST && !is_part_file(entry.name))
            return refused("\"" + entry.name + "\" is not library data. A package holds only part files (.json).");
        auto bytes = zip::unpack(entry, LARGEST_FILE);
        if (const auto *refusal = std::get_if<core::Refusal>(&bytes))
            return refused("\"" + entry.name + "\": " + refusal->reason);
        files.emplace_back(entry.name, std::move(std::get<std::string>(bytes)));
    }
    const auto manifest = std::find_if(files.begin(), files.end(), [](const auto &file) { return file.first == MANIFEST; });
    if (manifest == files.end())
        return refused("The package has no package.json.");
    std::rotate(files.begin(), manifest, manifest + 1);
    return files;
}

void remove_quietly(const fs::path &folder) {
    std::error_code ignored;
    fs::remove_all(folder, ignored);
}

/** Puts the new copy in the place of the installed one; the installed one is set aside until the new one is there. */
std::optional<core::Refusal> swap_in(const fs::path &fresh, const fs::path &target, const fs::path &aside) {
    std::error_code error;
    const bool had = fs::exists(target, error);
    if (had) {
        fs::rename(target, aside, error);
        if (error)
            return core::Refusal{"The installed package cannot be set aside: " + disk::reason(error)};
    }
    fs::rename(fresh, target, error);
    if (error) {
        std::error_code ignored;
        if (had)
            fs::rename(aside, target, ignored);
        return core::Refusal{"The package cannot be put in place: " + disk::reason(error)};
    }
    remove_quietly(aside);
    return std::nullopt;
}

} // namespace

std::vector<PackageKey> package_keys(const std::string &space_folder) {
    auto keys = builtin_keys();
    if (space_folder.empty())
        return keys;
    std::vector<std::pair<std::string, fs::path>> files;
    std::error_code error;
    for (fs::directory_iterator at(disk::native(space_folder) / "keys", error), end; !error && at != end; at.increment(error))
        if (at->path().extension() == ".key")
            files.emplace_back(disk::utf8(at->path().stem()), at->path());
    std::sort(files.begin(), files.end());
    for (const auto &[id, path] : files) {
        auto text = disk::read(disk::utf8(path));
        auto *hex = std::get_if<std::string>(&text);
        while (hex && !hex->empty() && (hex->back() == '\n' || hex->back() == '\r' || hex->back() == ' '))
            hex->pop_back();
        if (const auto key = hex ? from_hex(*hex) : std::nullopt)
            keys.push_back({.id = id, .public_key = *key});
    }
    return keys;
}

std::string installed_version(const std::string &library_folder, const std::string &name) {
    const auto read = disk::read(disk::utf8(disk::native(library_folder) / disk::native(name) / INSTALLED_MANIFEST));
    const auto *text = std::get_if<std::string>(&read);
    const auto manifest = text ? json::parse(*text) : std::nullopt;
    const auto *version = manifest && manifest->member("version") ? manifest->member("version")->as<std::string>() : nullptr;
    return version ? *version : std::string();
}

PackageOutcome install_package(const std::string &library_folder, std::string_view package, const PackageOptions &options) {
    const auto content = signed_content(package, options);
    if (const auto *outcome = std::get_if<PackageOutcome>(&content))
        return *outcome;
    auto read = data_files(std::get<std::string_view>(content));
    if (const auto *outcome = std::get_if<PackageOutcome>(&read))
        return *outcome;
    const auto &files = std::get<std::vector<std::pair<std::string, std::string>>>(read);
    const auto manifest = json::parse(files.front().second);
    const auto *name = manifest && manifest->member("name") ? manifest->member("name")->as<std::string>() : nullptr;
    const auto *version = manifest && manifest->member("version") ? manifest->member("version")->as<std::string>() : nullptr;
    if (!name || !good_name(*name))
        return refused("package.json needs a name of small letters, digits and hyphens.");
    if (!version || !numbers_of(*version))
        return refused("package.json needs a version such as 1.2.", *name);
    const auto installed = installed_version(library_folder, *name);
    if (const auto before = numbers_of(installed); before && *numbers_of(*version) < *before && !options.older_confirmed)
        return {.kind = PackageOutcome::Kind::older,
                .reason = "Version " + *version + " is older than " + installed + ", which is installed. Install it anyway?",
                .name = *name,
                .version = *version};

    recover_packages(library_folder);
    const auto folder = disk::native(library_folder);
    const auto fresh = folder / disk::native("." + *name + ".new"), target = folder / disk::native(*name),
               aside = folder / disk::native("." + *name + ".old");
    std::error_code error;
    fs::create_directories(fresh, error);
    if (error)
        return refused("The library folder cannot be written: " + disk::reason(error), *name, *version);
    for (std::size_t at = 0; at < files.size(); ++at) {
        const auto file_name = at == 0 ? std::string(INSTALLED_MANIFEST) : files[at].first;
        if (const auto refusal = disk::replace(disk::utf8(fresh / disk::native(file_name)), files[at].second, disk::real())) {
            remove_quietly(fresh);
            return refused("\"" + files[at].first + "\" cannot be written: " + refusal->reason, *name, *version);
        }
        if (options.after_file)
            options.after_file(at + 1);
    }
    if (const auto refusal = swap_in(fresh, target, aside)) {
        remove_quietly(fresh);
        return refused(refusal->reason, *name, *version);
    }
    disk::settle(folder);
    return {.kind = PackageOutcome::Kind::installed, .reason = {}, .name = *name, .version = *version};
}

void recover_packages(const std::string &library_folder) {
    std::vector<fs::path> left;
    std::error_code error;
    for (fs::directory_iterator at(disk::native(library_folder), error), end; !error && at != end; at.increment(error)) {
        const auto name = disk::utf8(at->path().filename());
        if (name.starts_with(".") && (name.ends_with(".new") || name.ends_with(".old")))
            left.push_back(at->path());
    }
    for (const auto &path : left) {
        const auto name = disk::utf8(path.filename());
        if (name.ends_with(".new")) {
            remove_quietly(path); // never complete: the installed copy, or the one set aside, stays
            continue;
        }
        // Set aside before the new copy was put in place: it goes back, unless the new copy got there.
        const auto target = path.parent_path() / disk::native(name.substr(1, name.size() - 5));
        std::error_code missing;
        if (fs::exists(target, missing))
            remove_quietly(path);
        else
            fs::rename(path, target, missing);
    }
}

} // namespace library
