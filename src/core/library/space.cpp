/**
 * @file
 * Reading the library of a space (R-LIB-007): the shared folder within a time limit, the local copy of it, and the member's own
 * parts. Requests and approval: requests.cpp.
 */
#include "core/library/space.h"

#include "core/disk.h"
#include "core/in_time.h"
#include "core/library/publish.h"
#include "core/library/space_files.h"

#include <filesystem>
#include <string_view>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

namespace library {
namespace {

namespace fs = std::filesystem;
using core::Refusal;

/** The text of a member of an object; empty when it is not one. */
std::string text_of(const json::Value &object, const char *name) {
    const auto *member = object.member(name);
    const auto *text = member ? member->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

/** The requests of a space that a member may see: their own, or every one for the admin (R-LIB-008 C1). */
std::vector<Request> requests_of(const std::string &space_folder, const std::string &member, bool admin) {
    std::vector<Request> found;
    const auto files = core::read_json_files(space_folder, space_files::REQUESTS, space_files::TOO_LARGE, LARGEST_FILE);
    if (!files)
        return found;
    std::map<std::string, const core::ProfileFile *, std::less<>> by_name;
    for (const auto &file : *files)
        by_name.emplace(file.name, &file);
    for (const auto &file : *files) {
        if (!file.name.ends_with(space_files::ABOUT))
            continue;
        Request request;
        request.id = file.name.substr(0, file.name.size() - space_files::ABOUT.size());
        const auto *text = std::get_if<std::string>(&file.text);
        const auto about = text ? json::parse(*text) : std::nullopt;
        if (about && about->as<json::Object>()) {
            request.owner = text_of(*about, "owner");
            request.sent = text_of(*about, "sent");
            request.state = text_of(*about, "state") == "returned" ? "returned" : "waiting";
            request.reason = text_of(*about, "reason");
        } else {
            request.fault = "What the request says is not JSON.";
        }
        if (!admin && (request.owner.empty() || request.owner != member))
            continue;
        const auto part = by_name.find(request.id + ".json");
        const auto *part_text = part == by_name.end() ? nullptr : std::get_if<std::string>(&part->second->text);
        if (part_text)
            request.text = *part_text;
        else if (request.fault.empty())
            request.fault = part == by_name.end() ? "The part's file is missing." : std::get<Refusal>(part->second->text).reason;
        found.push_back(std::move(request));
    }
    return found;
}

} // namespace

bool space_files::may_write(const std::string &space_folder, std::string_view sub) {
    if (space_folder.empty())
        return false;
    std::error_code error;
    auto folder = disk::native(space_folder) / disk::native(std::string(sub));
    if (!fs::is_directory(folder, error))
        folder = disk::native(space_folder); // the first file makes it
    const auto probe = folder / disk::native(".hackcad-may-write." + disk::unique_name() + ".tmp");
    const bool made = disk::open(probe, "wbx", error) != nullptr;
    if (made)
        fs::remove(probe, error);
    return made;
}

bool may_approve(const std::string &space_folder) { return space_files::may_write(space_folder, space_files::SHELF); }

std::optional<SpaceRead> read_space(const std::string &space_folder, const std::string &member) {
    auto files = read_library_files(space_folder);
    if (!files)
        return std::nullopt;
    SpaceRead read;
    read.files = std::move(*files);
    read.admin = may_approve(space_folder);
    read.ask_for_approval = space_files::asks_for_approval(space_folder);
    read.requests = requests_of(space_folder, member, read.admin);
    read.suggestions = open_suggestions(space_folder, member);
    return read;
}

std::optional<std::vector<core::ProfileFile>> read_copy(const std::string &cache, const std::string &space_folder) {
    if (cache.empty())
        return std::nullopt;
    const auto bytes = disk::read(cache);
    const auto *text = std::get_if<std::string>(&bytes);
    const auto copy = text ? json::parse(*text) : std::nullopt;
    if (!copy || text_of(*copy, "folder") != space_folder)
        return std::nullopt;
    const auto *list = copy->member("files") ? copy->member("files")->as<json::Array>() : nullptr;
    if (!list)
        return std::nullopt;
    std::vector<core::ProfileFile> files;
    for (const auto &one : *list) {
        if (one.member("text"))
            files.push_back({.name = text_of(one, "name"), .text = text_of(one, "text")});
        else
            files.push_back({.name = text_of(one, "name"), .text = Refusal{text_of(one, "fault")}});
    }
    return files;
}

std::optional<Refusal> write_copy(const std::string &cache, const std::string &space_folder, const std::vector<core::ProfileFile> &files) {
    json::Array list;
    for (const auto &file : files) {
        json::Object one{{"name", {file.name}}};
        if (const auto *text = std::get_if<std::string>(&file.text))
            one.emplace("text", json::Value{*text});
        else
            one.emplace("fault", json::Value{std::get<Refusal>(file.text).reason});
        list.push_back({std::move(one)});
    }
    const auto bytes = json::write({json::Object{{"format", {1.0}}, {"folder", {space_folder}}, {"files", {std::move(list)}}}});
    const auto before = disk::read(cache);
    if (const auto *same = std::get_if<std::string>(&before); same && *same == bytes)
        return std::nullopt; // nothing changed: not written again
    std::error_code error;
    fs::create_directories(disk::native(cache).parent_path(), error);
    return disk::replace(cache, bytes, disk::real());
}

SpaceLibrary load_library(const Reading &reading, const ReadSpace &read) {
    SpaceLibrary result;
    result.library = builtin_library();
    if (!reading.space.empty()) {
        std::optional<std::vector<core::ProfileFile>> files;
        std::optional<SpaceRead> got;
        if (reading.try_space)
            got = core::in_time<SpaceRead>([read, space = reading.space, who = reading.who] { return read(space, who); }, reading.patience);
        if (got) {
            result.state = "reached";
            files = got->files;
            if (!reading.cache.empty())
                write_copy(reading.cache, reading.space, *files); // a copy that cannot be written is only a later loss
            result.space = std::move(*got);
        } else {
            result.state = reading.try_space ? "offline" : "waiting";
            files = read_copy(reading.cache, reading.space);
        }
        if (files)
            add_files(result.library, *files, Origin::space);
    }
    if (!reading.member.empty())
        if (const auto files = read_library_files(reading.member))
            add_files(result.library, *files, Origin::user);
    return result;
}

std::optional<Refusal> save_part(Origin where, const std::string &folder, const std::string &text) {
    if (where == Origin::builtin || where == Origin::project)
        return Refusal{"The built-in library cannot be changed: save the part in your own library."};
    auto read = read_part(text, where);
    if (const auto *refusal = std::get_if<Refusal>(&read))
        return Refusal{"The file is not a library part: " + refusal->reason};
    const auto &part = std::get<Part>(read);
    if (auto wrong = space_files::not_sendable(part))
        return wrong;
    return space_files::put_on_shelf(folder, part, text, where == Origin::space);
}

} // namespace library
