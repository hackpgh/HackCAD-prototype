#include "core/profiles.h"

#include "core/disk.h"
#include "core/schema.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

namespace core {
namespace {

constexpr char BYTES[] = {
#include "profiles.inc" // made by CMake: the files of data/, each with a zero at the end
};

/** The text of one of the built-in files, in the order of cmake/HackCADData.cmake. */
std::string_view built_in_file(std::size_t number) {
    const char *start = BYTES;
    while (number-- > 0)
        start += std::string_view(start).size() + 1;
    return start;
}
constexpr std::size_t CATALOGUE = 0, TOOL_SETS = 1, FIRST_TYPE = 2, TYPES = 4, COMMON = FIRST_TYPE + TYPES;

/** Reads a built-in file. The tests check all of them, so a fault here is one of the build. */
json::Value built_in(std::size_t number, std::string_view rule) {
    auto value = json::parse(built_in_file(number));
    if (!value || schema::check(*value, *schema::definition(rule)))
        throw std::logic_error("A built-in profile cannot be used.");
    return *std::move(value);
}

/** The names of everything that profiles can refer to. */
const json::Value &catalogue() {
    static const json::Value names = built_in(CATALOGUE, "catalogue");
    return names;
}

/** A text member that the schema requires. */
const std::string &text(const json::Value &value, std::string_view name) {
    return *value.member(name)->as<std::string>();
}

/** A line for the log, unless it is there. */
void note(Profiles &profiles, std::string line) {
    if (std::find(profiles.notes.begin(), profiles.notes.end(), line) == profiles.notes.end())
        profiles.notes.push_back(std::move(line));
}

/** Notes that a file names something this version does not have. */
void note_unknown(Profiles &profiles, const std::string &where, std::string_view what, const std::string &id) {
    note(profiles, where + " names the " + std::string(what) + " `" + id + "`, which this version does not have.");
}

/** A list of IDs without repetitions, and without those that are not among the known ones. */
template <typename Known>
std::vector<std::string> known_ids(const json::Value &list, const Known &known, std::string_view what,
                                   const std::string &where, Profiles &profiles) {
    std::vector<std::string> result;
    for (const auto &item : *list.as<json::Array>()) {
        const auto &id = *item.as<std::string>();
        if (!known(id))
            note_unknown(profiles, where, what, id);
        else if (std::find(result.begin(), result.end(), id) == result.end())
            result.push_back(id);
    }
    return result;
}

/** The same with their names from a part of the catalogue. */
std::vector<Named> named(const json::Value &list, std::string_view part, std::string_view what, const std::string &where,
                         Profiles &profiles) {
    const auto &names = *catalogue().member(part);
    std::vector<Named> result;
    const auto known = [&](const std::string &id) { return names.member(id) != nullptr; };
    for (auto &id : known_ids(list, known, what, where, profiles))
        result.push_back({id, text(names, id)});
    return result;
}

/** Puts what a file contains into a type. */
void change(ProjectType &type, const json::Value &file, const std::string &where, Profiles &profiles) {
    for (const auto &[key, member] : std::array{std::pair("name", &ProjectType::name), std::pair("summary", &ProjectType::summary)})
        if (file.member(key))
            type.*member = text(file, key);
    if (file.member("units"))
        type.units = units_named(text(file, "units")).value();

    struct List {
        std::string_view key, part, what;
        std::vector<Named> ProjectType::*member;
    };
    for (const auto &list : {List{"templates", "templates", "template", &ProjectType::templates},
                             List{"toolbar", "toolbar", "toolbar group", &ProjectType::toolbar},
                             List{"shelves", "shelves", "shelf", &ProjectType::shelves},
                             List{"exports", "exports", "file format", &ProjectType::exports}})
        if (const auto *ids = file.member(list.key))
            type.*list.member = named(*ids, list.part, list.what, where, profiles);
    // A common tool has its place before the type's own, once (R-TYPE-017 C6).
    std::erase_if(type.toolbar, [&](const Named &tool) {
        return std::any_of(profiles.common.begin(), profiles.common.end(), [&](const Named &common) { return common.id == tool.id; });
    });

    if (const auto *ids = file.member("toolSets"))
        type.tool_sets = known_ids(
            *ids,
            [&](const std::string &id) {
                return std::any_of(profiles.tool_sets.begin(), profiles.tool_sets.end(),
                                   [&](const ToolSet &set) { return set.id == id; });
            },
            "tool set", where, profiles);
    if (file.member("drawingTemplate")) {
        const auto &id = text(file, "drawingTemplate");
        if (catalogue().member("drawingTemplates")->member(id))
            type.drawing_template = id;
        else
            note_unknown(profiles, where, "drawing template", id);
    }
}

/** The built-in tool sets and types. */
Profiles only_built_in() {
    static const Profiles loaded = [] {
        Profiles result;
        result.common = named(*built_in(COMMON, "common_tools").member("toolbar"), "toolbar", "toolbar group", "common_tools", result);
        const auto sets = built_in(TOOL_SETS, "tool_sets");
        for (const auto &set : *sets.as<json::Array>())
            result.tool_sets.push_back(
                {text(set, "id"), text(set, "name"), text(set, "summary"),
                 named(*set.member("toolbar"), "toolbar", "toolbar group", text(set, "id"), result),
                 named(*set.member("shelves"), "shelves", "shelf", text(set, "id"), result)});
        for (std::size_t i = 0; i < TYPES; ++i) {
            const auto file = built_in(FIRST_TYPE + i, "profile");
            ProjectType type;
            type.id = type.based_on = text(file, "id");
            change(type, file, type.id, result);
            result.types.push_back(std::move(type));
        }
        return result;
    }();
    return loaded;
}

/** Puts a file of the space into the profiles, or says why not. */
std::optional<std::string> add(Profiles &profiles, const ProfileFile &file,
                               std::map<std::string, std::string> &file_of) {
    const auto read = json_of(file);
    if (const auto *problem = std::get_if<std::string>(&read))
        return *problem;
    const auto &content = std::get<json::Value>(read);
    if (auto problem = schema::check(content, *schema::definition("profile")))
        return *std::move(problem);
    const auto &id = text(content, "id");
    if (const auto other = file_of.find(id); other != file_of.end())
        return "`id` is " + id + ", which " + other->second + " has too.";
    const auto *base = content.member("basedOn");
    const auto known = std::find_if(profiles.types.begin(), profiles.types.end(), [&](const ProjectType &type) { return type.id == id; });
    if (known != profiles.types.end()) {
        if (base && *base->as<std::string>() != id)
            return "`basedOn` must be " + id + " or missing, because `id` is a built-in type.";
        change(*known, content, file.name, profiles);
    } else {
        if (!base)
            return "`basedOn` is missing. A new type needs one of the built-in types there.";
        // From the built-in type as it is in the app, so that the order of the files makes no difference.
        auto type = *find_type(only_built_in(), *base->as<std::string>());
        type.id = type.name = id;
        change(type, content, file.name, profiles);
        profiles.types.push_back(std::move(type));
    }
    file_of.emplace(id, file.name);
    return {};
}

/** IDs as JSON. */
json::Value ids(const std::vector<std::string> &list) {
    json::Array result;
    for (const auto &id : list)
        result.push_back({id});
    return {std::move(result)};
}

/** IDs with their names as JSON. */
json::Value with_names(const std::vector<Named> &list) {
    json::Array result;
    for (const auto &item : list)
        result.push_back({json::Object{{"id", {item.id}}, {"name", {item.name}}}});
    return {std::move(result)};
}

} // namespace

std::optional<std::vector<ProfileFile>> read_profile_files(const std::string &space_folder) {
    return read_json_files(space_folder, "profiles", "The file is too large for a project type.");
}

std::optional<std::vector<ProfileFile>> read_json_files(const std::string &root, std::string_view folder, std::string_view too_large,
                                                        std::uintmax_t largest) {
    namespace fs = std::filesystem;
    std::error_code error;
    const auto top = disk::native(root);
    if (!fs::is_directory(top, error))
        return {};
    std::vector<ProfileFile> result;
    for (fs::directory_iterator at(top / disk::native(std::string(folder)), error), end; !error && at != end; at.increment(error)) {
        const auto name = disk::utf8(at->path().filename());
        auto extension = disk::utf8(at->path().extension());
        for (auto &c : extension)
            c = c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
        std::error_code unknown;
        if (name.starts_with(".") || extension != ".json" || at->is_directory(unknown))
            continue;
        const auto size = fs::file_size(at->path(), unknown);
        if (!unknown && size > largest)
            result.push_back({.name = name, .text = Refusal{std::string(too_large)}});
        else
            result.push_back({.name = name, .text = disk::read(disk::utf8(at->path()))});
    }
    // Without the folder there is nothing to read. Any other error is a drive that went away.
    if (error && error != std::errc::no_such_file_or_directory)
        return {};
    std::sort(result.begin(), result.end(), [](const auto &a, const auto &b) { return a.name < b.name; });
    return result;
}

std::optional<std::vector<ProfileFile>> read_in_time(const ReadProfiles &read, const std::string &folder,
                                                     std::chrono::milliseconds patience) {
    /** What the two threads share. The one that reads may outlive the one that waits. */
    struct Reading {
        std::mutex mutex;
        std::condition_variable done;
        bool finished = false;
        std::optional<std::vector<ProfileFile>> files;
    };
    const auto reading = std::make_shared<Reading>();
    std::thread([reading, read, folder] {
        std::optional<std::vector<ProfileFile>> files;
        try {
            files = read(folder);
        } catch (const std::exception &) {
            files.reset(); // the same as a folder that is not there
        }
        const std::lock_guard lock(reading->mutex);
        reading->files = std::move(files);
        reading->finished = true;
        reading->done.notify_all();
    }).detach();

    std::unique_lock lock(reading->mutex);
    reading->done.wait_for(lock, patience, [&] { return reading->finished; });
    return reading->files;
}

std::vector<ProfileFile> embedded_files(std::string_view bytes) {
    std::vector<ProfileFile> files;
    for (std::string_view rest = bytes; !rest.empty();) {
        const std::string_view one(rest.data());
        files.push_back({.name = {}, .text = std::string(one)});
        rest.remove_prefix(one.size() + 1);
    }
    return files;
}

std::variant<json::Value, std::string> json_of(const ProfileFile &file) {
    if (const auto *refusal = std::get_if<Refusal>(&file.text))
        return refusal->reason;
    std::string_view source = std::get<std::string>(file.text);
    constexpr std::string_view BYTE_ORDER_MARK = "\xEF\xBB\xBF"; // some editors on Windows write it
    if (source.starts_with(BYTE_ORDER_MARK))
        source.remove_prefix(BYTE_ORDER_MARK.size());
    auto value = json::parse(source);
    if (!value)
        return std::string("The text is not complete JSON.");
    return *std::move(value);
}

Profiles make_profiles(const std::vector<ProfileFile> &files) {
    auto result = only_built_in();
    std::map<std::string, std::string> file_of; // by the ID in it
    for (const auto &file : files)
        if (auto reason = add(result, file, file_of))
            result.faulty.push_back({file.name, *std::move(reason)});
    return result;
}

const Profiles &builtin_profiles() {
    static const auto profiles = make_profiles({});
    return profiles;
}

Profiles load_profiles(const std::string &space_folder, const ReadProfiles &read, std::chrono::milliseconds patience) {
    if (space_folder.empty())
        return make_profiles({});
    if (const auto files = read_in_time(read, space_folder, patience))
        return make_profiles(*files);
    auto result = make_profiles({});
    result.reached = false;
    return result;
}

const ProjectType *find_type(const Profiles &profiles, std::string_view id) {
    const auto found = std::find_if(profiles.types.begin(), profiles.types.end(), [&](const ProjectType &type) { return type.id == id; });
    return found == profiles.types.end() ? nullptr : &*found;
}

const ProjectType &type_of(const Profiles &profiles, const Model &model) {
    const auto *type = find_type(profiles, model.type);
    return type ? *type : *find_type(profiles, model.based_on);
}

Model new_model(const ProjectType &type) {
    Model result;
    result.units = type.units;
    result.type = type.id;
    result.based_on = type.based_on;
    return result;
}

std::vector<std::string> addable(const Profiles &profiles, const ProjectType &type) {
    std::vector<std::string> result;
    for (const auto &set : profiles.tool_sets)
        if (std::find(type.tool_sets.begin(), type.tool_sets.end(), set.id) == type.tool_sets.end())
            result.push_back(set.id);
    return result;
}

json::Value to_json(const Profiles &profiles) {
    json::Array types, tool_sets, problems;
    for (const auto &type : profiles.types)
        types.push_back({json::Object{{"id", {type.id}},
                                      {"name", {type.name}},
                                      {"summary", {type.summary}},
                                      {"basedOn", {type.based_on}},
                                      {"templates", with_names(type.templates)},
                                      {"units", {std::string(name_of(type.units))}},
                                      {"toolbar", with_names(type.toolbar)},
                                      {"shelves", with_names(type.shelves)},
                                      {"toolSets", ids(type.tool_sets)},
                                      {"addable", ids(addable(profiles, type))},
                                      {"drawingTemplate", {type.drawing_template}},
                                      {"exports", with_names(type.exports)}}});
    for (const auto &set : profiles.tool_sets)
        tool_sets.push_back({json::Object{{"id", {set.id}},
                                          {"name", {set.name}},
                                          {"summary", {set.summary}},
                                          {"toolbar", with_names(set.toolbar)},
                                          {"shelves", with_names(set.shelves)}}});
    for (const auto &faulty : profiles.faulty)
        problems.push_back({json::Object{{"file", {faulty.file}}, {"reason", {faulty.reason}}}});
    return {json::Object{{"common", with_names(profiles.common)},
                         {"types", {std::move(types)}},
                         {"toolSets", {std::move(tool_sets)}},
                         {"reached", {profiles.reached}},
                         {"problems", {std::move(problems)}},
                         {"notes", ids(profiles.notes)}}};
}

} // namespace core
