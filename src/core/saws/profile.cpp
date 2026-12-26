#include "core/saws/profile.h"

#include "core/schema.h"

#include <algorithm>
#include <chrono>
#include <functional>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::saws {
namespace {

constexpr char BYTES[] = {
#include "saws.inc" // made by CMake: the files of data/saws, each with a zero at the end
};

/** A saw from a file, or why it cannot be used, naming the field. */
std::variant<SawProfile, std::string> read_profile(const ProfileFile &file) {
    const auto read = json_of(file);
    if (const auto *problem = std::get_if<std::string>(&read))
        return *problem;
    const auto &content = std::get<json::Value>(read);
    if (auto problem = schema::check(content, *schema::definition("saw_profile_file")))
        return *std::move(problem);
    return SawProfile{.id = *content.member("id")->as<std::string>(),
                      .name = *content.member("name")->as<std::string>(),
                      .kerf = *content.member("kerf")->as<double>(),
                      .keep_grain = *content.member("keepGrain")->as<bool>(),
                      .space = false,
                      .file = file.name};
}

/** Puts the files into the profiles; an ID that is there already is replaced. */
void add_files(SawProfiles &profiles, const std::vector<ProfileFile> &files, bool space) {
    std::map<std::string, std::string, std::less<>> file_of;
    for (const auto &file : files) {
        auto read = read_profile(file);
        if (auto *problem = std::get_if<std::string>(&read)) {
            profiles.faulty.push_back({.file = file.name, .reason = std::move(*problem)});
            continue;
        }
        auto saw = std::get<SawProfile>(std::move(read));
        if (const auto other = file_of.find(saw.id); other != file_of.end()) {
            profiles.faulty.push_back({.file = file.name, .reason = "`id` is " + saw.id + ", which " + other->second + " has too."});
            continue;
        }
        file_of.emplace(saw.id, file.name);
        saw.space = space;
        const auto known = std::ranges::find(profiles.profiles, saw.id, &SawProfile::id);
        if (known != profiles.profiles.end())
            *known = std::move(saw);
        else
            profiles.profiles.push_back(std::move(saw));
    }
}

const SawProfiles &built_in() {
    static const SawProfiles loaded = [] {
        SawProfiles result;
        add_files(result, embedded_files({BYTES, sizeof BYTES}), false);
        if (!result.faulty.empty())
            throw std::logic_error("The built-in saw cannot be used: " + result.faulty.front().reason);
        return result;
    }();
    return loaded;
}

} // namespace

SawProfiles make_saw_profiles(const std::vector<ProfileFile> &files) {
    auto result = built_in();
    add_files(result, files, true);
    return result;
}

std::optional<std::vector<ProfileFile>> read_saw_files(const std::string &space_folder) {
    return read_json_files(space_folder, "saws", "The file is too large for a saw profile.");
}

SawProfiles load_saw_profiles(const std::string &space_folder, const ReadProfiles &read, std::chrono::milliseconds patience) {
    if (space_folder.empty())
        return built_in();
    const auto files = read_in_time(read, space_folder, patience);
    auto result = make_saw_profiles(files.value_or(std::vector<ProfileFile>{}));
    result.reached = files.has_value();
    return result;
}

json::Value to_json(const SawProfiles &profiles) {
    json::Array list, problems;
    for (const auto &saw : profiles.profiles)
        list.push_back({json::Object{{"id", {saw.id}},
                                     {"name", {saw.name}},
                                     {"kerf", {saw.kerf}},
                                     {"keepGrain", {saw.keep_grain}},
                                     {"owner", {std::string(saw.space ? "space" : "builtIn")}},
                                     {"file", {saw.file}}}});
    for (const auto &faulty : profiles.faulty)
        problems.push_back({json::Object{{"file", {faulty.file}}, {"reason", {faulty.reason}}}});
    return {json::Object{{"profiles", {std::move(list)}}, {"problems", {std::move(problems)}}, {"reached", {profiles.reached}}}};
}

} // namespace core::saws
