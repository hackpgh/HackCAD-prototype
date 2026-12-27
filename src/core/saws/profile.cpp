#include "core/saws/profile.h"

#include "core/profile_layers.h"
#include "core/schema.h"

#include <chrono>
#include <optional>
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
                      .file = {}};
}

/** Puts the files into the profiles; an ID that is there already is replaced. */
void add_files(SawProfiles &profiles, const std::vector<ProfileFile> &files, bool space) {
    add_profile_layer(profiles.profiles, profiles.faulty, files, read_profile, &SawProfile::space, space);
}

const SawProfiles &built_in() {
    static const auto loaded = built_in_profiles<SawProfiles>(
        {BYTES, sizeof BYTES}, "The built-in saw cannot be used: ",
        [](SawProfiles &result, const std::vector<ProfileFile> &files) { add_files(result, files, false); });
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
