/**
 * @file
 * Publishing, reading, approving and returning sample projects (samples.h).
 */
#include "core/library/samples.h"

#include "core/disk.h"
#include "core/files.h"
#include "core/in_time.h"
#include "core/library/space_files.h"
#include "core/starters.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <memory>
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
using core::Refusal;

constexpr std::string_view ABOUT = "sample.json", PROJECT = "sample.hackcad", PICTURE = "picture.png";
/** A sample's description and its project file are never larger than this. */
constexpr std::size_t LARGEST_ABOUT = std::size_t{1} << 20;

std::string text_of(const json::Value &object, const char *name) {
    const auto *member = object.member(name);
    const auto *text = member ? member->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

std::string in(const std::string &folder, std::string_view sub, const std::string &id, std::string_view name = {}) {
    auto path = folder + "/" + std::string(sub) + "/" + id;
    return name.empty() ? path : path + "/" + std::string(name);
}

/** What a sample says about itself; nothing when there is no such sample. */
std::optional<json::Value> about(const std::string &folder) {
    const auto path = folder + "/" + std::string(ABOUT);
    std::error_code error;
    if (!fs::exists(disk::native(path), error))
        return std::nullopt;
    const auto read = disk::read(path);
    const auto *text = std::get_if<std::string>(&read);
    auto value = text && text->size() <= LARGEST_ABOUT ? json::parse(*text) : std::nullopt;
    return value && value->as<json::Object>() ? value : std::optional<json::Value>(json::Value{json::Object{}});
}

/** The samples in one folder of samples; those that can't be read go to `faults`. */
void read_folder(const std::string &folder, std::string_view sub, const std::string &origin, SampleShelf &shelf) {
    const auto samples = disk::native(folder + "/" + std::string(sub));
    std::error_code error;
    std::vector<std::string> ids;
    for (fs::directory_iterator at(samples, error), end; !error && at != end; at.increment(error)) {
        std::error_code unknown;
        if (const auto name = disk::utf8(at->path().filename()); !name.starts_with(".") && at->is_directory(unknown))
            ids.push_back(name);
    }
    std::sort(ids.begin(), ids.end());
    for (const auto &id : ids) {
        const auto inside = in(folder, sub, id);
        const auto found = about(inside);
        if (!found)
            continue; // being written
        Sample sample{.id = id, .title = text_of(*found, "title"), .description = text_of(*found, "description"),
                      .owner = text_of(*found, "owner"), .type = text_of(*found, "type"), .date = text_of(*found, "date"),
                      .includes = {}, .origin = origin, .state = "shown", .reason = {}, .file = inside + "/" + std::string(PROJECT),
                      .picture = {}};
        std::error_code missing;
        if (sample.title.empty() || !fs::exists(disk::native(sample.file), missing)) {
            shelf.faults.push_back("The sample " + id + " is damaged: it has no title or no project file. It is left out.");
            continue;
        }
        if (fs::exists(disk::native(inside + "/" + std::string(PICTURE)), missing))
            sample.picture = inside + "/" + std::string(PICTURE);
        if (const auto *includes = found->member("includes"); includes && includes->as<json::Array>())
            for (const auto &one : *includes->as<json::Array>())
                if (const auto *what = one.as<std::string>())
                    sample.includes.push_back(*what);
        if (sub == SAMPLE_REQUESTS) {
            sample.state = text_of(*found, "state") == "returned" ? "returned" : "waiting";
            sample.reason = text_of(*found, "reason");
        }
        shelf.samples.push_back(std::move(sample));
    }
}

/** The owner of a sample with this ID in a folder of samples, when there is one. */
std::optional<std::string> owner_in(const std::string &folder, std::string_view sub, const std::string &id) {
    if (const auto found = about(in(folder, sub, id)))
        return text_of(*found, "owner");
    return std::nullopt;
}

} // namespace

std::string sample_id(std::string_view title) {
    std::string id;
    for (const char c : title) {
        const auto byte = static_cast<unsigned char>(c);
        if (std::isalnum(byte) && byte < 0x80)
            id += static_cast<char>(std::tolower(byte));
        else if (!id.empty() && id.back() != '-')
            id += '-';
    }
    while (!id.empty() && id.back() == '-')
        id.pop_back();
    return id.substr(0, 60);
}

SampleOffer offer_of(const core::Model &model) {
    SampleOffer offer;
    offer.plates = model.print && model.print->contains("packing");
    offer.pin_map = model.netlist || !model.layouts.empty();
    offer.motion_study = !model.studies.empty();
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (const auto found = feature->params.find("file"); feature->type == "import" && found != feature->params.end())
                if (const auto *name = found->second.as<std::string>();
                    name && std::find(offer.linked.begin(), offer.linked.end(), *name) == offer.linked.end())
                    offer.linked.push_back(*name);
    return offer;
}

std::variant<std::string, Refusal> publish_sample(const core::Model &model, const SamplePublishing &publishing) {
    const auto id = sample_id(publishing.title);
    if (id.empty())
        return Refusal{"A sample needs a title with a letter or a digit in it."};
    if (model.parts.empty())
        return Refusal{"There is nothing in the project to publish yet."};
    if (publishing.folder.empty())
        return Refusal{publishing.space ? "There is no space folder." : "There is no folder for your samples."};
    const bool wait = publishing.space && space_files::asks_for_approval(publishing.folder);
    for (const auto sub : {SAMPLES, SAMPLE_REQUESTS})
        if (const auto owner = owner_in(publishing.folder, sub, id); owner && *owner != publishing.who)
            return Refusal{"\"" + publishing.title + "\" is already a sample of " + (owner->empty() ? std::string("another member") : *owner) +
                           ". Give yours a title of its own."};
    core::Model copy = model;
    const auto offer = offer_of(model);
    if (!publishing.pin_map) {
        copy.netlist = {};
        copy.layouts.clear();
    }
    if (!publishing.plates && copy.print) {
        auto print = *copy.print;
        print.erase("packing");
        copy.print = print.empty() ? nullptr : std::make_shared<const json::Object>(std::move(print));
    }
    json::Array includes;
    if (!offer.linked.empty())
        includes.push_back(json::Value{std::string("linked")});
    if (offer.plates && publishing.plates)
        includes.push_back(json::Value{std::string("plates")});
    if (offer.pin_map && publishing.pin_map)
        includes.push_back(json::Value{std::string("pinMap")});
    const auto sub = wait ? SAMPLE_REQUESTS : SAMPLES;
    if (auto refused = space_files::put_file(in(publishing.folder, sub, id, PROJECT), core::pack(copy, nullptr)))
        return *refused;
    if (!publishing.picture.empty()) {
        const auto picture = disk::read(publishing.picture);
        if (const auto *refusal = std::get_if<Refusal>(&picture))
            return *refusal;
        if (auto refused = space_files::put_file(in(publishing.folder, sub, id, PICTURE), std::get<std::string>(picture)))
            return *refused;
    }
    json::Object meta{{"format", {1.0}},
                      {"title", {publishing.title}},
                      {"description", {publishing.description}},
                      {"owner", {publishing.who}},
                      {"type", {publishing.type.empty() ? model.type : publishing.type}},
                      {"date", {publishing.date}},
                      {"includes", {std::move(includes)}}};
    if (wait) {
        meta.emplace("state", json::Value{std::string("waiting")});
        meta.emplace("reason", json::Value{std::string()});
    }
    if (auto refused = space_files::put_file(in(publishing.folder, sub, id, ABOUT), json::write_lines({std::move(meta)})))
        return *refused;
    return std::string(wait ? "waiting" : "shown");
}

SampleShelf read_samples(const std::string &space, const std::string &member, const std::string &who,
                         std::chrono::milliseconds patience) {
    SampleShelf shelf;
    for (const auto &starter : core::starters())
        if (!starter.type.empty())
            shelf.samples.push_back({.id = starter.id, .title = starter.name, .description = starter.description, .owner = starter.owner,
                                     .type = starter.type, .date = {}, .includes = {}, .origin = "builtin", .state = "shown",
                                     .reason = {}, .file = {}, .picture = starter.picture});
    if (!space.empty()) {
        const auto read = core::in_time<SampleShelf>(
            [space, who]() -> std::optional<SampleShelf> {
                std::error_code error;
                if (!fs::is_directory(disk::native(space), error))
                    return std::nullopt;
                SampleShelf found;
                found.admin = space_files::may_write(space, SAMPLES);
                read_folder(space, SAMPLES, "space", found);
                SampleShelf requests;
                read_folder(space, SAMPLE_REQUESTS, "space", requests);
                for (auto &request : requests.samples)
                    if (found.admin || request.owner == who)
                        found.samples.push_back(std::move(request));
                found.faults.insert(found.faults.end(), requests.faults.begin(), requests.faults.end());
                return found;
            },
            patience);
        shelf.state = read ? "reached" : "offline";
        if (read) {
            shelf.admin = read->admin;
            shelf.samples.insert(shelf.samples.end(), read->samples.begin(), read->samples.end());
            shelf.faults = read->faults;
        }
    }
    if (!member.empty())
        read_folder(member, SAMPLES, "mine", shelf);
    std::stable_partition(shelf.samples.begin(), shelf.samples.end(), [](const Sample &one) { return one.state == "shown"; });
    return shelf;
}

std::optional<Refusal> approve_sample(const std::string &space, const std::string &id) {
    if (!space_files::may_write(space, SAMPLES))
        return Refusal{"Only the admin of the space can approve a sample."};
    const auto request = disk::native(in(space, SAMPLE_REQUESTS, id)), shelf = disk::native(in(space, SAMPLES, id));
    std::error_code error;
    if (!about(disk::utf8(request)))
        return Refusal{"There is no sample " + id + " waiting for approval."};
    fs::create_directories(shelf.parent_path(), error);
    const auto aside = shelf.parent_path() / ("." + id + "." + disk::unique_name());
    if (fs::exists(shelf, error))
        fs::rename(shelf, aside, error);
    if (!error)
        fs::rename(request, shelf, error);
    if (error)
        return Refusal{"Can't approve the sample " + id + ": " + disk::reason(error)};
    fs::remove_all(aside, error); // the earlier version; when it can't go yet, its name keeps readers away from it
    const auto found = about(disk::utf8(shelf));
    auto meta = found && found->as<json::Object>() ? *found->as<json::Object>() : json::Object{};
    meta.erase("state");
    meta.erase("reason");
    return space_files::put_file(disk::utf8(shelf / std::string(ABOUT)), json::write_lines({std::move(meta)}));
}

std::optional<Refusal> return_sample(const std::string &space, const std::string &id, const std::string &reason) {
    if (!space_files::may_write(space, SAMPLES))
        return Refusal{"Only the admin of the space can return a sample."};
    if (reason.empty())
        return Refusal{"Say why the sample goes back, so that its owner can change it."};
    const auto found = about(in(space, SAMPLE_REQUESTS, id));
    if (!found)
        return Refusal{"There is no sample " + id + " waiting for approval."};
    auto meta = found->as<json::Object>() ? *found->as<json::Object>() : json::Object{};
    meta.insert_or_assign("state", json::Value{std::string("returned")});
    meta.insert_or_assign("reason", json::Value{reason});
    return space_files::put_file(in(space, SAMPLE_REQUESTS, id, ABOUT), json::write_lines({std::move(meta)}));
}

json::Value to_json(const SampleShelf &shelf) {
    json::Array samples, faults;
    for (const auto &one : shelf.samples) {
        json::Array includes;
        for (const auto &what : one.includes)
            includes.push_back(json::Value{what});
        samples.push_back({json::Object{{"id", {one.id}}, {"title", {one.title}}, {"description", {one.description}},
                                        {"owner", {one.owner}}, {"type", {one.type}}, {"date", {one.date}},
                                        {"includes", {std::move(includes)}}, {"origin", {one.origin}}, {"state", {one.state}},
                                        {"reason", {one.reason}}, {"file", {one.file}}, {"picture", {one.picture}}}});
    }
    for (const auto &fault : shelf.faults)
        faults.push_back(json::Value{fault});
    return {json::Object{{"samples", {std::move(samples)}}, {"state", {shelf.state}}, {"admin", {shelf.admin}}, {"faults", {std::move(faults)}}}};
}

json::Value to_json(const SampleOffer &offer) {
    json::Array linked;
    for (const auto &name : offer.linked)
        linked.push_back(json::Value{name});
    return {json::Object{{"plates", {offer.plates}}, {"pinMap", {offer.pin_map}}, {"motionStudy", {offer.motion_study}}, {"linked", {std::move(linked)}}}};
}

} // namespace library
