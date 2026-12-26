/**
 * @file
 * Parts sent to the library of a space and approved by its admin (R-LIB-008), and the files of a space library (space_files.h).
 */
#include "core/library/build.h"
#include "core/library/space.h"
#include "core/library/space_files.h"

#include "core/disk.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

namespace library {
namespace {

namespace fs = std::filesystem;
using core::Refusal;

/** The most rows that changes() gives; a part with thousands of sizes is summed up in a last row. */
constexpr std::size_t MOST_ROWS = 200;

std::string text_of(const json::Value &object, const char *name) {
    const auto *member = object.member(name);
    const auto *text = member ? member->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

std::string in(const std::string &folder, std::string_view sub, const std::string &name) {
    return disk::utf8(disk::native(folder) / disk::native(std::string(sub)) / disk::native(name));
}

std::optional<std::string> text_in(const std::string &path) {
    auto bytes = disk::read(path);
    if (auto *text = std::get_if<std::string>(&bytes))
        return std::move(*text);
    return std::nullopt;
}

std::optional<Refusal> not_admin(const std::string &space_folder) {
    if (may_approve(space_folder))
        return std::nullopt;
    return Refusal{"Only an admin of the space may do this: the space's library folder cannot be written."};
}

/** What a request says about itself, or nothing when there is no request with that ID. */
std::optional<json::Value> about(const std::string &space_folder, const std::string &id) {
    const auto text = text_in(in(space_folder, space_files::REQUESTS, id + std::string(space_files::ABOUT)));
    if (!text)
        return std::nullopt;
    auto read = json::parse(*text);
    return read ? std::move(read) : json::Value{json::Object{}};
}

/** A request's part, read. */
std::variant<std::pair<Part, std::string>, Refusal> request_part(const std::string &space_folder, const std::string &id) {
    const auto text = text_in(in(space_folder, space_files::REQUESTS, id + ".json"));
    if (!text || !about(space_folder, id))
        return Refusal{"There is no request for " + id + "."};
    auto read = read_part(*text, Origin::space);
    if (auto *refusal = std::get_if<Refusal>(&read))
        return Refusal{"The part sent is not a library part: " + refusal->reason};
    return std::pair{std::move(std::get<Part>(read)), *text};
}

void remove_request(const std::string &space_folder, const std::string &id) {
    std::error_code error;
    fs::remove(disk::native(in(space_folder, space_files::REQUESTS, id + std::string(space_files::ABOUT))), error);
    fs::remove(disk::native(in(space_folder, space_files::REQUESTS, id + ".json")), error);
}

/** Version texts compared part by part, numbers as numbers: 2 before 10. */
bool older(const std::string &a, const std::string &b) {
    std::size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        const auto digit = [](char c) { return c >= '0' && c <= '9'; };
        if (digit(a[i]) && digit(b[j])) {
            std::size_t ei = i, ej = j;
            while (ei < a.size() && digit(a[ei]))
                ++ei;
            while (ej < b.size() && digit(b[ej]))
                ++ej;
            const auto na = a.substr(i, ei - i), nb = b.substr(j, ej - j);
            const auto ta = na.substr(std::min(na.find_first_not_of('0'), na.size())), tb = nb.substr(std::min(nb.find_first_not_of('0'), nb.size()));
            if (ta.size() != tb.size())
                return ta.size() < tb.size();
            if (ta != tb)
                return ta < tb;
            i = ei, j = ej;
        } else {
            if (a[i] != b[j])
                return a[i] < b[j];
            ++i, ++j;
        }
    }
    return a.size() - i < b.size() - j;
}

/** The kept versions of a part: version and file. */
std::vector<std::pair<std::string, std::string>> kept_versions(const std::string &space_folder, const std::string &id) {
    std::vector<std::pair<std::string, std::string>> found;
    std::error_code error;
    const auto folder = disk::native(space_folder) / disk::native(std::string(space_files::EARLIER));
    for (fs::directory_iterator at(folder, error), end; !error && at != end; at.increment(error)) {
        const auto name = disk::utf8(at->path().filename());
        if (!name.starts_with(id + "@") || !name.ends_with(".json"))
            continue;
        const auto text = text_in(disk::utf8(at->path()));
        const auto read = text ? read_part(*text, Origin::space) : std::variant<Part, Refusal>{Refusal{}};
        if (const auto *part = std::get_if<Part>(&read); part && part->id == id)
            found.emplace_back(part->version, disk::utf8(at->path()));
    }
    std::sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return older(a.first, b.first); });
    return found;
}

std::string joined(const std::vector<std::string> &items) {
    std::string text;
    for (const auto &item : items)
        text += (text.empty() ? "" : ", ") + item;
    return text;
}

std::vector<std::string> size_names(const Part &part) {
    std::vector<std::string> names;
    for (const auto &size : part.sizes)
        names.push_back(size.name);
    return names;
}

} // namespace

namespace space_files {

bool asks_for_approval(const std::string &space_folder) {
    const auto text = text_in(in(space_folder, SHELF, std::string(SETTINGS)));
    const auto read = text ? json::parse(*text) : std::nullopt;
    const auto *ask = read ? read->member("askForApproval") : nullptr;
    const auto *value = ask ? ask->as<bool>() : nullptr;
    return value && *value;
}

std::optional<Refusal> not_sendable(const Part &part) {
    const bool safe = !part.id.empty() && part.id.size() <= 100 && part.id.front() != '.' &&
                      std::all_of(part.id.begin(), part.id.end(), [](char c) {
                          return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_';
                      });
    if (!safe)
        return Refusal{"The part's ID \"" + part.id + "\" may hold only letters, digits, '.', '-' and '_'."};
    if (find_part(builtin_library(), part.id))
        return Refusal{"The ID " + part.id + " is that of a built-in part, which cannot be replaced. Give the part an ID of its own."};
    return std::nullopt;
}

std::variant<Part, Refusal> part_of_file(std::string_view text, Origin origin) {
    auto read = read_part(text, origin);
    if (const auto *refusal = std::get_if<Refusal>(&read))
        return Refusal{"The file is not a library part: " + refusal->reason};
    return read;
}

std::variant<Part, Refusal> sendable_part(std::string_view text, Origin origin) {
    auto read = part_of_file(text, origin);
    if (const auto *part = std::get_if<Part>(&read))
        if (auto wrong = not_sendable(*part))
            return std::move(*wrong);
    return read;
}

std::string file_safe(std::string_view text) {
    std::string name;
    for (const char c : text)
        name += (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' ? c : '_';
    return name.empty() || name.front() == '.' ? "_" + name : name;
}

std::string shelf_file(const std::string &folder, const std::string &id) {
    std::error_code error;
    const auto shelf = disk::native(folder) / disk::native(std::string(SHELF));
    std::vector<fs::path> files;
    for (fs::directory_iterator at(shelf, error), end; !error && at != end; at.increment(error)) {
        const auto name = disk::utf8(at->path().filename());
        if (!name.starts_with(".") && name.ends_with(".json"))
            files.push_back(at->path());
    }
    std::sort(files.begin(), files.end());
    for (const auto &file : files) {
        const auto text = text_in(disk::utf8(file));
        const auto read = text ? json::parse(*text) : std::nullopt;
        if (read && text_of(*read, "id") == id)
            return disk::utf8(file);
    }
    return {};
}

std::optional<Refusal> put_file(const std::string &path, const std::string &bytes) {
    std::error_code error;
    fs::create_directories(disk::native(path).parent_path(), error);
    return disk::replace(path, bytes, disk::real());
}

std::optional<Refusal> put_on_shelf(const std::string &folder, const Part &part, const std::string &text, bool keep) {
    auto path = shelf_file(folder, part.id);
    if (path.empty())
        path = in(folder, SHELF, part.id + ".json");
    else if (keep)
        if (const auto before = text_in(path)) {
            const auto read = read_part(*before, Origin::space);
            const auto *earlier = std::get_if<Part>(&read);
            const auto name = part.id + "@" + file_safe(earlier ? earlier->version : "unknown") + ".json";
            if (auto refused = put_file(in(folder, EARLIER, name), *before))
                return refused;
        }
    return put_file(path, text);
}

} // namespace space_files

std::variant<std::string, Refusal> send_part(const std::string &space_folder, const std::string &who, const std::string &text,
                                             const std::string &date) {
    auto read = space_files::sendable_part(text, Origin::space);
    if (auto *refusal = std::get_if<Refusal>(&read))
        return std::move(*refusal);
    const auto &part = std::get<Part>(read);
    if (!space_files::asks_for_approval(space_folder)) {
        if (auto refused = space_files::put_on_shelf(space_folder, part, text, true))
            return *refused;
        return std::string("shelf");
    }
    if (const auto waiting = about(space_folder, part.id)) {
        const auto owner = text_of(*waiting, "owner");
        if (owner != who && text_of(*waiting, "state") != "returned")
            return Refusal{(owner.empty() ? std::string("Another member") : owner) + " has sent a part with the ID " + part.id +
                           " that waits for approval. Give yours an ID of its own."};
    }
    if (auto refused = space_files::put_file(in(space_folder, space_files::REQUESTS, part.id + ".json"), text))
        return *refused;
    const json::Value meta{json::Object{{"owner", {who}}, {"sent", {date}}, {"state", {std::string("waiting")}}, {"reason", {std::string()}}}};
    if (auto refused = space_files::put_file(in(space_folder, space_files::REQUESTS, part.id + std::string(space_files::ABOUT)), json::write_lines(meta)))
        return *refused;
    return std::string("request");
}

std::optional<Refusal> fails_to_build(const Part &part) {
    if (part.sizes.empty()) {
        if (const auto built = build(part, ""); std::holds_alternative<Refusal>(built))
            return Refusal{"The part does not build: " + std::get<Refusal>(built).reason};
        return std::nullopt;
    }
    for (const auto &size : part.sizes)
        if (const auto built = build(part, size.name); std::holds_alternative<Refusal>(built))
            return Refusal{"Size " + size.name + " does not build: " + std::get<Refusal>(built).reason};
    return std::nullopt;
}

std::optional<Refusal> approve(const std::string &space_folder, const std::string &id) {
    if (auto refused = not_admin(space_folder))
        return refused;
    auto sent = request_part(space_folder, id);
    if (auto *refusal = std::get_if<Refusal>(&sent))
        return *refusal;
    const auto &[part, text] = std::get<std::pair<Part, std::string>>(sent);
    if (auto wrong = space_files::not_sendable(part))
        return wrong;
    if (part.id != id)
        return Refusal{"The part sent has the ID " + part.id + ", not " + id + "."};
    if (auto broken = fails_to_build(part))
        return broken;
    if (auto refused = space_files::put_on_shelf(space_folder, part, text, true))
        return refused;
    remove_request(space_folder, id);
    return std::nullopt;
}

std::optional<Refusal> return_part(const std::string &space_folder, const std::string &id, const std::string &reason) {
    if (auto refused = not_admin(space_folder))
        return refused;
    const auto first = reason.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return Refusal{"Say why the part is returned: its owner reads it."};
    const auto trimmed = reason.substr(first, reason.find_last_not_of(" \t\r\n") - first + 1);
    auto meta = about(space_folder, id);
    if (!meta)
        return Refusal{"There is no request for " + id + "."};
    json::Object object;
    if (const auto *was = meta->as<json::Object>())
        object = *was;
    object.insert_or_assign("state", json::Value{std::string("returned")});
    object.insert_or_assign("reason", json::Value{trimmed});
    return space_files::put_file(in(space_folder, space_files::REQUESTS, id + std::string(space_files::ABOUT)), json::write_lines({std::move(object)}));
}

std::vector<std::string> earlier_versions(const std::string &space_folder, const std::string &id) {
    std::vector<std::string> versions;
    for (const auto &[version, file] : kept_versions(space_folder, id))
        versions.push_back(version);
    return versions;
}

std::optional<Refusal> bring_back(const std::string &space_folder, const std::string &id, const std::string &version) {
    if (auto refused = not_admin(space_folder))
        return refused;
    for (const auto &[kept, file] : kept_versions(space_folder, id)) {
        if (kept != version)
            continue;
        const auto text = text_in(file);
        const auto read = text ? read_part(*text, Origin::space) : std::variant<Part, Refusal>{Refusal{"It cannot be read."}};
        if (const auto *refusal = std::get_if<Refusal>(&read))
            return Refusal{"Version " + version + " cannot be brought back: " + refusal->reason};
        const auto current = space_files::shelf_file(space_folder, id);
        const auto now = current.empty() ? std::nullopt : text_in(current);
        const auto now_read = now ? read_part(*now, Origin::space) : std::variant<Part, Refusal>{Refusal{}};
        const auto *now_part = std::get_if<Part>(&now_read);
        if (auto refused = space_files::put_on_shelf(space_folder, std::get<Part>(read), *text, true))
            return refused;
        if (!now_part || now_part->version != version) {
            std::error_code error;
            fs::remove(disk::native(file), error);
        }
        return std::nullopt;
    }
    return Refusal{"Version " + version + " of " + id + " was not kept."};
}

std::optional<Refusal> set_ask_for_approval(const std::string &space_folder, bool ask) {
    if (auto refused = not_admin(space_folder))
        return refused;
    return space_files::put_file(in(space_folder, space_files::SHELF, std::string(space_files::SETTINGS)),
                                 json::write_lines({json::Object{{"askForApproval", {ask}}}}));
}

json::Array changes(const Part *earlier, const Part &now) {
    json::Array rows;
    const auto row = [&rows, earlier](const std::string &what, const std::string &old, const std::string &next, bool always = false) {
        if (always || !earlier || old != next)
            rows.push_back({json::Object{{"what", {what}}, {"old", {earlier ? old : std::string()}}, {"new", {next}}}});
    };
    row("Version", earlier ? earlier->version : "", now.version, true);
    row("Name", earlier ? earlier->name : "", now.name);
    row("Sizes", earlier ? joined(size_names(*earlier)) : "", joined(size_names(now)));
    row("Settings others may change", earlier ? joined(earlier->exposed) : "", joined(now.exposed));
    std::map<std::string, std::map<std::string, std::pair<std::string, std::string>, std::less<>>, std::less<>> values;
    std::vector<std::string> order;
    const auto add = [&](const Part &part, bool is_new) {
        for (const auto &size : part.sizes) {
            if (!values.contains(size.name))
                order.push_back(size.name);
            for (const auto &[name, value] : size.values)
                (is_new ? values[size.name][name].second : values[size.name][name].first) = value;
        }
    };
    if (earlier)
        add(*earlier, false);
    add(now, true);
    std::size_t more = 0;
    for (const auto &size : order)
        for (const auto &[name, value] : values[size]) {
            if (earlier && value.first == value.second)
                continue;
            if (rows.size() < MOST_ROWS)
                row(size + " · " + name, value.first, value.second);
            else
                ++more;
        }
    if (more > 0)
        rows.push_back({json::Object{{"what", {std::string("More")}}, {"old", {std::string()}}, {"new", {std::to_string(more) + " more values changed"}}}});
    return rows;
}

} // namespace library
