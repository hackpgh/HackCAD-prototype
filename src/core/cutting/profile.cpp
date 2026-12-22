#include "core/cutting/profile.h"

#include "core/schema.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <functional>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::cutting {
namespace {

constexpr char BYTES[] = {
#include "cutting.inc" // made by CMake: the files of data/cutting, each with a zero at the end
};

/** The three operations that write lines, with their names in files. */
constexpr std::pair<const char *, Layer CutProfile::*> LAYERS[] = {
    {"cut", &CutProfile::cut}, {"score", &CutProfile::score}, {"engrave", &CutProfile::engrave}};

const std::string &word(const json::Value &object, std::string_view name) { return *object.member(name)->as<std::string>(); }

bool is_colour(std::string_view colour) {
    return colour.size() == 7 && colour.front() == '#' &&
           std::all_of(colour.begin() + 1, colour.end(), [](char c) { return std::isxdigit(static_cast<unsigned char>(c)) != 0; });
}

/** A profile from a file, or why it cannot be used, naming the field. */
std::variant<CutProfile, std::string> read_profile(const ProfileFile &file) {
    const auto read = json_of(file);
    if (const auto *problem = std::get_if<std::string>(&read))
        return *problem;
    const auto &content = std::get<json::Value>(read);
    if (auto problem = schema::check(content, *schema::definition("cut_profile_file")))
        return *std::move(problem);
    CutProfile result{.id = word(content, "id"),
                      .name = word(content, "name"),
                      .format = word(content, "format"),
                      .cut = {},
                      .score = {},
                      .engrave = {},
                      .kerf = *content.member("kerf")->as<double>(),
                      .space = false,
                      .file = file.name};
    for (const auto &[name, member] : LAYERS) {
        const auto &given = *content.member("layers")->member(name);
        Layer layer{.name = word(given, "name"), .colour = word(given, "colour"), .width = *given.member("width")->as<double>()};
        if (!is_colour(layer.colour))
            return "`layers." + std::string(name) + ".colour` must be #RRGGBB, such as #FF0000.";
        std::transform(layer.colour.begin(), layer.colour.end(), layer.colour.begin(),
                       [](char c) { return static_cast<char>(std::toupper(static_cast<unsigned char>(c))); });
        result.*member = std::move(layer);
    }
    return result;
}

/** Puts the files into the profiles; an ID that is there already is replaced. */
void add_files(CutProfiles &profiles, const std::vector<ProfileFile> &files, bool space) {
    std::map<std::string, std::string, std::less<>> file_of;
    for (const auto &file : files) {
        auto read = read_profile(file);
        if (auto *problem = std::get_if<std::string>(&read)) {
            profiles.faulty.push_back({.file = file.name, .reason = std::move(*problem)});
            continue;
        }
        auto profile = std::get<CutProfile>(std::move(read));
        if (const auto other = file_of.find(profile.id); other != file_of.end()) {
            profiles.faulty.push_back({.file = file.name, .reason = "`id` is " + profile.id + ", which " + other->second + " has too."});
            continue;
        }
        file_of.emplace(profile.id, file.name);
        profile.space = space;
        const auto known = std::find_if(profiles.profiles.begin(), profiles.profiles.end(), [&](const CutProfile &one) { return one.id == profile.id; });
        if (known != profiles.profiles.end())
            *known = std::move(profile);
        else
            profiles.profiles.push_back(std::move(profile));
    }
}

const CutProfiles &built_in() {
    static const CutProfiles loaded = [] {
        CutProfiles result;
        add_files(result, embedded_files({BYTES, sizeof BYTES}), false);
        if (!result.faulty.empty())
            throw std::logic_error("A built-in cutting profile cannot be used: " + result.faulty.front().reason);
        return result;
    }();
    return loaded;
}

json::Value layer_json(const Layer &layer) {
    return {json::Object{{"name", {layer.name}}, {"colour", {layer.colour}}, {"width", {layer.width}}}};
}

} // namespace

const Layer &layer_of(const CutProfile &profile, Operation operation) {
    switch (operation) {
    case Operation::score:
        return profile.score;
    case Operation::engrave:
        return profile.engrave;
    case Operation::cut:
    case Operation::leave_out:
        break;
    }
    return profile.cut;
}

CutProfiles make_cut_profiles(const std::vector<ProfileFile> &files) {
    auto result = built_in();
    add_files(result, files, true);
    return result;
}

std::optional<std::vector<ProfileFile>> read_cut_files(const std::string &space_folder) {
    return read_json_files(space_folder, "cutting", "The file is too large for a cutting profile.");
}

CutProfiles load_cut_profiles(const std::string &space_folder, const ReadProfiles &read, std::chrono::milliseconds patience) {
    if (space_folder.empty())
        return built_in();
    const auto files = read_in_time(read, space_folder, patience);
    auto result = make_cut_profiles(files.value_or(std::vector<ProfileFile>{}));
    result.reached = files.has_value();
    return result;
}

const CutProfile *find_cut_profile(const CutProfiles &profiles, std::string_view id) {
    const auto found = std::find_if(profiles.profiles.begin(), profiles.profiles.end(), [&](const CutProfile &one) { return one.id == id; });
    return found == profiles.profiles.end() ? nullptr : &*found;
}

json::Value to_json(const CutProfiles &profiles) {
    json::Array list, problems;
    for (const auto &profile : profiles.profiles) {
        json::Object layers;
        for (const auto &[name, member] : LAYERS)
            layers.emplace(name, layer_json(profile.*member));
        list.push_back({json::Object{{"id", {profile.id}},
                                     {"name", {profile.name}},
                                     {"format", {profile.format}},
                                     {"kerf", {profile.kerf}},
                                     {"layers", {std::move(layers)}},
                                     {"owner", {std::string(profile.space ? "space" : "builtIn")}},
                                     {"file", {profile.file}}}});
    }
    for (const auto &faulty : profiles.faulty)
        problems.push_back({json::Object{{"file", {faulty.file}}, {"reason", {faulty.reason}}}});
    return {json::Object{{"profiles", {std::move(list)}}, {"problems", {std::move(problems)}}, {"reached", {profiles.reached}}}};
}

} // namespace core::cutting
