#include "core/files.h"

#include "core/library/part.h"
#include "core/schema.h"
#include "core/title.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

namespace core {
namespace {

constexpr const char *MANIFEST = "manifest.json", *DOCUMENT = "document.json";

/** Finds an entry by its name; null when it is missing. */
const zip::Entry *find(const std::vector<zip::Entry> &entries, std::string_view name) {
    const auto found = std::find_if(entries.begin(), entries.end(), [&](const auto &e) { return e.name == name; });
    return found == entries.end() ? nullptr : &*found;
}

/** Reads one of the two JSON texts, and takes its size off the limit. */
std::variant<json::Object, Refusal> read_json(const std::vector<zip::Entry> &entries, const char *name,
                                              std::size_t &limit) {
    const auto *entry = find(entries, name);
    if (!entry)
        return Refusal{std::string(name) + " is missing"};
    const auto text = zip::unpack(*entry, limit);
    if (const auto *refusal = std::get_if<Refusal>(&text))
        return *refusal;
    limit -= entry->size;
    auto value = json::parse(std::get<std::string>(text));
    if (!value || !value->as<json::Object>())
        return Refusal{std::string(name) + " is damaged"};
    return std::get<json::Object>(std::move(value->content));
}

/** A whole number of at least 0 in a manifest. */
std::optional<double> version_in(const json::Object &manifest) {
    const auto found = manifest.find("formatVersion");
    const auto *number = found == manifest.end() ? nullptr : found->second.as<double>();
    return number && *number >= 0 && std::trunc(*number) == *number ? std::optional(*number) : std::nullopt;
}

/** The version of the format of a file's bytes, if they are a project. */
std::optional<double> version_of(std::string_view bytes) {
    const auto entries = zip::read(bytes);
    std::size_t limit = Opening().limit;
    if (const auto *list = std::get_if<std::vector<zip::Entry>>(&entries))
        if (const auto manifest = read_json(*list, MANIFEST, limit); std::holds_alternative<json::Object>(manifest))
            return version_in(std::get<json::Object>(manifest));
    return {};
}

/** Copies a file of an earlier format beside the one that will replace it, unless there is such a copy already. */
std::optional<Refusal> keep_original(const std::string &path, std::string_view bytes, disk::Disk &disk) {
    const auto old = disk::read(path);
    const auto *original = std::get_if<std::string>(&old);
    const auto before = original ? version_of(*original) : std::nullopt, after = version_of(bytes);
    if (!before || !after || *before >= *after)
        return {};
    const auto file = disk::native(path);
    const auto version = ".v" + std::to_string(static_cast<long long>(*before));
    for (int i = 1;; ++i) {
        auto copy = file;
        copy.replace_filename(disk::native(disk::utf8(file.stem()) + version + (i > 1 ? "-" + std::to_string(i) : "") +
                                           disk::utf8(file.extension())));
        std::error_code error;
        if (!std::filesystem::exists(copy, error))
            return disk::replace(disk::utf8(copy), *original, disk);
        const auto there = disk::read(disk::utf8(copy));
        if (const auto *same = std::get_if<std::string>(&there); same && *same == *original)
            return {};
    }
}

/**
 * Version 1 has the project type, and tells inch fractions from decimal inches. There was no choice of either before: the
 * projects are 3D prints, or woodworking when they are in inches.
 */
Contents add_type(Contents contents) {
    const auto units = contents.manifest.find("units");
    const auto *text = units == contents.manifest.end() ? nullptr : units->second.as<std::string>();
    const bool inches = text && *text == "in";
    if (inches)
        units->second = {std::string(name_of(Units::inch_fractions))};
    for (const auto *name : {"projectType", "basedOn"})
        contents.manifest.insert_or_assign(name, json::Value{std::string(inches ? "woodworking" : "print3d")});
    return contents;
}

/** Version 2 names the parts of a body by other rules, and says by which. The names follow in open_bytes(). */
Contents add_naming(Contents contents) {
    contents.manifest.insert_or_assign("naming", json::Value{0.0});
    return contents;
}

/** The ID of a library part whose copy a project keeps in an entry (`library/<ID>.json`); empty for any other entry. */
std::string kept_part(std::string_view name) {
    constexpr std::string_view folder = "library/", ending = ".json";
    if (!name.starts_with(folder) || !name.ends_with(ending) || name.size() <= folder.size() + ending.size())
        return {};
    const auto id = name.substr(folder.size(), name.size() - folder.size() - ending.size());
    return id.find('/') == std::string_view::npos ? std::string(id) : std::string();
}

/**
 * Moves the copies of library parts from the entries into the model, as they are, read or not (R-LIB-001 C6): an entry that
 * cannot be unpacked stays where it is. Their places stay in the entries, empty, so that they keep their order.
 */
void take_library(std::vector<zip::Entry> &entries, Model &model, std::size_t limit) {
    for (auto &entry : entries)
        if (const auto id = kept_part(entry.name); !id.empty())
            if (auto text = zip::unpack(entry, std::min<std::size_t>(limit, library::LARGEST_FILE));
                std::holds_alternative<std::string>(text)) {
                limit -= std::min<std::size_t>(limit, entry.size);
                model.library.insert_or_assign(id, std::make_shared<const std::string>(std::get<std::string>(std::move(text))));
                entry = zip::pack(std::move(entry.name), "");
            }
}

/** Puts the copies of the model back in their places, leaves out the empty places of those it no longer has, and adds new ones. */
void put_library(std::vector<zip::Entry> &entries, const Model &model) {
    std::set<std::string, std::less<>> written;
    std::erase_if(entries, [&](zip::Entry &entry) {
        const auto id = kept_part(entry.name);
        const auto copy = id.empty() ? model.library.end() : model.library.find(id);
        if (copy == model.library.end())
            return !id.empty() && entry.size == 0 && entry.data.empty();
        entry = zip::pack(std::move(entry.name), *copy->second);
        written.insert(id);
        return false;
    });
    for (const auto &[id, text] : model.library)
        if (written.count(id) == 0)
            entries.push_back(zip::pack("library/" + id + ".json", *text));
}

} // namespace

const Format &current_format() {
    static const Format format{{&add_type, &add_naming}};
    return format;
}

json::Value write_tool_sets(const Model &model) {
    json::Array result;
    for (const auto &id : model.tool_sets)
        result.push_back({id});
    return {std::move(result)};
}

std::vector<std::string> read_tool_sets(const json::Value *value) {
    std::vector<std::string> result;
    if (const auto *list = value ? value->as<json::Array>() : nullptr)
        for (const auto &id : *list)
            if (const auto *text = id.as<std::string>(); text && std::find(result.begin(), result.end(), *text) == result.end())
                result.push_back(*text);
    return result;
}

std::variant<Project, Refusal, NewerFile> open(const std::string &path, const Opening &how) {
    const auto bytes = disk::read(path);
    if (const auto *refusal = std::get_if<Refusal>(&bytes))
        return Refusal{disk::utf8(disk::native(path).filename()) + " can't be opened: " + refusal->reason + "."};
    return open_bytes(std::get<std::string>(bytes), path, how);
}

std::variant<Project, Refusal, NewerFile> open_bytes(std::string_view bytes, const std::string &path,
                                                     const Opening &how) {
    const auto name = disk::utf8(disk::native(path).filename());
    const auto refuse = [&](const std::string &reason) { return Refusal{name + " can't be opened: " + reason + "."}; };
    auto archive = zip::read(bytes);
    if (const auto *refusal = std::get_if<Refusal>(&archive))
        return refuse(refusal->reason);
    auto &entries = std::get<std::vector<zip::Entry>>(archive);

    Contents contents;
    auto limit = how.limit;
    for (const auto &[file, object] : {std::pair{MANIFEST, &contents.manifest}, {DOCUMENT, &contents.document}}) {
        auto read = read_json(entries, file, limit);
        if (const auto *refusal = std::get_if<Refusal>(&read))
            return refuse(refusal->reason);
        *object = std::get<json::Object>(std::move(read));
        const auto version = version_in(contents.manifest);
        if (!version)
            return refuse(std::string(MANIFEST) + " has no `formatVersion`");
        if (*version > how.format->version() && !how.even_if_newer) {
            const auto app = contents.manifest.find("appVersion");
            const auto *text = app == contents.manifest.end() ? nullptr : app->second.as<std::string>();
            const auto written_by = text ? *text : "?";
            return NewerFile{name + " was made with HackCAD " + written_by + ", which is newer than this one.",
                             written_by};
        }
    }
    const auto found = *version_in(contents.manifest);
    for (auto version = static_cast<int>(std::min<double>(found, how.format->version()));
         version < how.format->version(); ++version) {
        contents = how.format->upgrades[static_cast<std::size_t>(version)](std::move(contents));
        contents.manifest.insert_or_assign("formatVersion", json::Value{static_cast<double>(version + 1)});
    }

    const auto naming = contents.manifest.find("naming");
    json::Value document{std::move(contents.document)};
    if (const auto scheme = naming::scheme_in(naming == contents.manifest.end() ? nullptr : &naming->second);
        scheme < how.names->version()) {
        naming::upgrade_names(document, scheme, *how.names);
        contents.manifest.insert_or_assign("naming", json::Value{static_cast<double>(how.names->version())});
    }

    if (const auto problem = schema::check({contents.manifest}, *schema::definition("manifest")))
        return refuse(std::string(MANIFEST) + " can't be used. " + *problem);
    auto model = from_json(document);
    if (const auto *refusal = std::get_if<Refusal>(&model))
        return refuse(std::string(DOCUMENT) + " can't be used. " + refusal->reason);

    Project project{std::get<Model>(std::move(model)), {}};
    const auto text = [&](const char *name) -> const std::string & { return *contents.manifest.at(name).as<std::string>(); };
    project.model.units = units_named(text("units")).value();
    project.model.type = text("projectType");
    project.model.based_on = text("basedOn");
    const auto tool_sets = contents.manifest.find("toolSets");
    project.model.tool_sets = read_tool_sets(tool_sets == contents.manifest.end() ? nullptr : &tool_sets->second);
    // Shapes are computed from the document, so a cache may go at any time. This HackCAD neither reads nor makes one.
    std::erase_if(entries, [](const zip::Entry &entry) { return entry.name.starts_with("cache/"); });
    take_library(entries, project.model, how.limit);
    for (auto &entry : entries)
        if (entry.name == MANIFEST || entry.name == DOCUMENT)
            entry = zip::pack(std::move(entry.name), "");
    project.extras = std::make_shared<const Extras>(Extras{std::move(contents.manifest), std::move(entries)});
    return project;
}

std::string pack(const Model &model, const Extras *extras, const Format &format) {
    auto manifest = extras ? extras->manifest : json::Object();
    // A file from a newer HackCAD stays one: it keeps that version and what it has that is new.
    if (version_in(manifest).value_or(0) <= format.version()) {
        manifest.insert_or_assign("formatVersion", json::Value{static_cast<double>(format.version())});
        manifest.insert_or_assign("naming", json::Value{static_cast<double>(naming::current_scheme().version())});
        manifest.insert_or_assign("appVersion", json::Value{version()});
    }
    manifest.insert_or_assign("units", json::Value{std::string(name_of(model.units))});
    manifest.insert_or_assign("projectType", json::Value{model.type});
    manifest.insert_or_assign("basedOn", json::Value{model.based_on});
    manifest.erase("toolSets");
    if (!model.tool_sets.empty())
        manifest.insert_or_assign("toolSets", write_tool_sets(model));
    auto entries = extras ? extras->entries : std::vector<zip::Entry>{zip::pack(MANIFEST, ""), zip::pack(DOCUMENT, ""), zip::pack("library/", "")};
    put_library(entries, model);
    for (auto &entry : entries) {
        if (entry.name == MANIFEST)
            entry = zip::pack(MANIFEST, json::write_lines({manifest}));
        else if (entry.name == DOCUMENT)
            entry = zip::pack(DOCUMENT, write(model));
    }
    return zip::write(entries);
}

std::optional<Refusal> save(std::string_view bytes, const std::string &path, disk::Disk &disk) {
    if (auto refusal = keep_original(path, bytes, disk))
        return refusal;
    return disk::replace(path, bytes, disk);
}

} // namespace core
