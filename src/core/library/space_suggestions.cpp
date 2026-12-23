/**
 * @file
 * Suggestions to the owner of a part of a space (R-LIB-010 C2, C3), kept beside the part in `library-suggestions/<id>/`. A file
 * there comes from another member: it is read as text and data, never run or followed, and a faulty one is shown as far as it
 * can be read.
 */
#include "core/library/publish.h"

#include "core/disk.h"
#include "core/files.h"
#include "core/library/build.h"
#include "core/json_fields.h"
#include "core/library/space_files.h"
#include "core/profiles.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

namespace library {
namespace {

using core::Refusal;
using json_fields::text_of;

constexpr std::string_view ABOUT = ".suggestion.json", COPY = ".part.json";

std::string trimmed(const std::string &text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    return first == std::string::npos ? std::string() : text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

/** The folder of a part's suggestions, below the space. */
std::string folder_of(const std::string &id) { return std::string(space_files::SUGGESTIONS) + "/" + id; }

std::string path_of(const std::string &space_folder, const std::string &id, const std::string &name) {
    return disk::utf8(disk::native(space_folder) / disk::native(std::string(space_files::SUGGESTIONS)) / disk::native(id) / disk::native(name));
}

/** Whether a text is a number of a suggestion: 1 to 9 digits, not starting with 0. */
bool is_number(const std::string &text) {
    return !text.empty() && text.size() <= 9 && text.front() != '0' && text.find_first_not_of("0123456789") == std::string::npos;
}

/** The ID as a file name; the reason when it is not safe. */
std::optional<Refusal> unsafe(const std::string &id) {
    Part part;
    part.id = id;
    if (auto wrong = space_files::not_sendable(part))
        return wrong;
    return std::nullopt;
}

/** The part on the space's shelf; the reason when there is none. */
std::variant<Part, Refusal> shelf_part(const std::string &space_folder, const std::string &id) {
    const auto path = space_files::shelf_file(space_folder, id);
    auto bytes = path.empty() ? std::variant<std::string, Refusal>{Refusal{}} : disk::read(path);
    auto read = std::holds_alternative<std::string>(bytes) ? read_part(std::get<std::string>(bytes), Origin::space)
                                                           : std::variant<Part, Refusal>{Refusal{}};
    if (std::holds_alternative<Refusal>(read))
        return Refusal{"There is no part " + id + " in the space library."};
    return read;
}

/** The files of a part's suggestions, by name. */
std::map<std::string, std::variant<std::string, Refusal>, std::less<>> files_of(const std::string &space_folder, const std::string &id) {
    std::map<std::string, std::variant<std::string, Refusal>, std::less<>> files;
    const auto read = core::read_json_files(space_folder, folder_of(id), space_files::TOO_LARGE, LARGEST_FILE);
    for (const auto &file : read.value_or(std::vector<core::ProfileFile>{}))
        files.emplace(file.name, file.text);
    return files;
}

/** Checks the owner and the suggestion: the reason when this member may not act on it. */
std::optional<Refusal> not_owner(const std::string &space_folder, const std::string &who, const std::string &id, const std::string &number) {
    if (auto wrong = unsafe(id))
        return wrong;
    const auto part = shelf_part(space_folder, id);
    if (const auto *refusal = std::get_if<Refusal>(&part))
        return *refusal;
    if (!is_number(number) || files_of(space_folder, id).count(number + std::string(ABOUT)) == 0)
        return Refusal{"There is no suggestion " + number + " to " + id + "."};
    const auto &owner = std::get<Part>(part).owner;
    if (owner.empty() || owner != trimmed(who))
        return Refusal{"Only " + (owner.empty() ? std::string("its owner") : owner) + " may take over or close a suggestion to " +
                       std::get<Part>(part).name + "."};
    return std::nullopt;
}

/** Rewrites what a suggestion says of itself with another state, keeping the rest. */
std::optional<Refusal> mark(const std::string &space_folder, const std::string &id, const std::string &number, const std::string &state,
                            const std::string &reply) {
    const auto path = path_of(space_folder, id, number + std::string(ABOUT));
    const auto bytes = disk::read(path);
    const auto *text = std::get_if<std::string>(&bytes);
    const auto read = text ? json::parse(*text) : std::nullopt;
    json::Object object;
    if (const auto *was = read ? read->as<json::Object>() : nullptr)
        object = *was;
    object.insert_or_assign("state", json::Value{state});
    if (!reply.empty())
        object.insert_or_assign("reply", json::Value{reply});
    return space_files::put_file(path, json::write_lines({std::move(object)}));
}

} // namespace

std::optional<Refusal> suggest(const std::string &space_folder, const std::string &who, const std::string &date, const std::string &id,
                               const std::string &text, const std::string &copy) {
    if (auto wrong = unsafe(id))
        return wrong;
    const auto said = trimmed(text);
    if (said.empty())
        return Refusal{"Say what you suggest."};
    if (said.size() > LONGEST_TEXT)
        return Refusal{"The text is too long."};
    if (const auto part = shelf_part(space_folder, id); std::holds_alternative<Refusal>(part))
        return std::get<Refusal>(part);
    if (!copy.empty()) {
        if (copy.size() > LARGEST_FILE)
            return Refusal{"The changed copy is larger than 20 MB. A library part is never that large."};
        const auto read = read_part(copy, Origin::space);
        if (const auto *refusal = std::get_if<Refusal>(&read))
            return Refusal{"The changed copy is not a library part: " + refusal->reason};
        if (std::get<Part>(read).id != id)
            return Refusal{"The changed copy is " + std::get<Part>(read).id + ", which is not " + id + "."};
    }
    std::size_t last = 0;
    for (const auto &[name, file] : files_of(space_folder, id)) {
        const auto stem = name.substr(0, name.find('.'));
        if (is_number(stem))
            last = std::max<std::size_t>(last, std::stoul(stem));
    }
    if (last >= MOST_SUGGESTIONS)
        return Refusal{"This part has as many suggestions as a space keeps; its owner closes some first."};
    const auto number = std::to_string(last + 1);
    if (!copy.empty())
        if (auto refused = space_files::put_file(path_of(space_folder, id, number + std::string(COPY)), copy))
            return refused;
    const json::Value about{json::Object{{"author", {trimmed(who)}}, {"date", {date}}, {"text", {said}}, {"state", {std::string("open")}}}};
    return space_files::put_file(path_of(space_folder, id, number + std::string(ABOUT)), json::write_lines(about));
}

std::vector<Suggestion> suggestions(const std::string &space_folder, const std::string &id) {
    std::vector<Suggestion> found;
    if (unsafe(id))
        return found;
    const auto files = files_of(space_folder, id);
    for (const auto &[name, file] : files) {
        if (!name.ends_with(ABOUT) || !is_number(name.substr(0, name.size() - ABOUT.size())))
            continue;
        Suggestion one{.part = id, .number = name.substr(0, name.size() - ABOUT.size()), .author = {}, .date = {}, .text = {}, .state = "open",
                       .reply = {}, .copy = files.count(name.substr(0, name.size() - ABOUT.size()) + std::string(COPY)) > 0};
        const auto *text = std::get_if<std::string>(&file);
        if (const auto read = text ? json::parse(*text) : std::nullopt; read && read->as<json::Object>()) {
            one.author = text_of(*read, "author");
            one.date = text_of(*read, "date");
            one.text = text_of(*read, "text").substr(0, LONGEST_TEXT);
            one.reply = text_of(*read, "reply").substr(0, LONGEST_TEXT);
            const auto state = text_of(*read, "state");
            one.state = state == "taken" || state == "closed" ? state : "open";
        }
        found.push_back(std::move(one));
        if (found.size() >= MOST_SUGGESTIONS)
            break;
    }
    std::sort(found.begin(), found.end(), [](const auto &a, const auto &b) {
        return a.number.size() != b.number.size() ? a.number.size() < b.number.size() : a.number < b.number;
    });
    return found;
}

std::vector<Suggestion> open_suggestions(const std::string &space_folder, const std::string &who) {
    std::vector<Suggestion> found;
    const auto me = trimmed(who);
    const auto files = me.empty() ? std::nullopt : read_library_files(space_folder);
    for (const auto &file : files.value_or(std::vector<core::ProfileFile>{})) {
        const auto *text = std::get_if<std::string>(&file.text);
        const auto read = text ? read_part(*text, Origin::space) : std::variant<Part, Refusal>{Refusal{}};
        const auto *part = std::get_if<Part>(&read);
        if (!part || part->owner != me)
            continue;
        for (auto &one : suggestions(space_folder, part->id))
            if (one.state == "open")
                found.push_back(std::move(one));
    }
    return found;
}

std::variant<std::string, Refusal> take_over(const std::string &space_folder, const std::string &who, const std::string &id,
                                             const std::string &number) {
    if (auto refused = not_owner(space_folder, who, id, number))
        return *refused;
    const auto bytes = disk::read(path_of(space_folder, id, number + std::string(COPY)));
    const auto *copy = std::get_if<std::string>(&bytes);
    if (!copy)
        return Refusal{"This suggestion has no changed copy."};
    const auto read = read_part(*copy, Origin::space);
    if (const auto *refusal = std::get_if<Refusal>(&read))
        return Refusal{"The changed copy is not a library part: " + refusal->reason};
    if (std::get<Part>(read).id != id)
        return Refusal{"The changed copy is " + std::get<Part>(read).id + ", which is not " + id + "."};
    if (auto refused = mark(space_folder, id, number, "taken", {}))
        return *refused;
    return *copy;
}

std::optional<Refusal> write_project(const std::string &path, const std::string &text) {
    const auto read = read_part(text, Origin::space);
    if (const auto *refusal = std::get_if<Refusal>(&read))
        return *refusal;
    auto model = model_of(std::get<Part>(read), {}, {});
    if (const auto *refusal = std::get_if<Refusal>(&model))
        return *refusal;
    std::error_code error;
    std::filesystem::create_directories(disk::native(path).parent_path(), error);
    return disk::replace(path, core::pack(std::get<core::Model>(model), nullptr), disk::real());
}

std::optional<Refusal> close_suggestion(const std::string &space_folder, const std::string &who, const std::string &id,
                                        const std::string &number, const std::string &reply) {
    if (auto refused = not_owner(space_folder, who, id, number))
        return refused;
    const auto said = trimmed(reply);
    if (said.empty())
        return Refusal{"Write a reply: whoever suggested it reads it."};
    if (said.size() > LONGEST_TEXT)
        return Refusal{"The reply is too long."};
    return mark(space_folder, id, number, "closed", said);
}

} // namespace library
