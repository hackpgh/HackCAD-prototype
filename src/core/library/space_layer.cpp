#include "core/library/space_layer.h"

#include "core/disk.h"
#include "core/in_time.h"
#include "core/json_fields.h"
#include "core/library/space.h"
#include "core/library/space_files.h"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace library {
namespace {

namespace fs = std::filesystem;

/** Notes in the copy that the space was reached now: its files are not written again when nothing changed in them. */
void touch(const std::string &cache) {
    std::error_code error;
    fs::last_write_time(disk::native(cache), fs::file_time_type::clock::now(), error); // without it, the copy only looks older
}

/** The day of the last touch(), here; empty when there is no copy. */
std::string day_of(const std::string &cache) {
    std::error_code error;
    const auto written = fs::last_write_time(disk::native(cache), error);
    if (error)
        return {};
    const auto age = std::chrono::duration_cast<std::chrono::seconds>(fs::file_time_type::clock::now() - written);
    const auto then = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now() - age);
    std::tm day{};
#ifdef _WIN32
    localtime_s(&day, &then);
#else
    localtime_r(&then, &day);
#endif
    char text[32];
    return std::string(text, std::strftime(text, sizeof text, "%Y-%m-%d", &day));
}

} // namespace

LayerReading reading_of(const json::Value &given) {
    using json_fields::text_of;
    LayerReading result{.space = text_of(given, "space"), .member = text_of(given, "member"), .cache = text_of(given, "cache"), .try_space = json_fields::yes(given, "trySpace", true)};
    if (const auto *patience = given.member("patienceMs"))
        result.patience = std::chrono::milliseconds(static_cast<long long>(*patience->as<double>()));
    return result;
}

SpaceLayer read_space_layer(const LayerReading &reading, const ReadSpaceFiles &read) {
    SpaceLayer result;
    if (reading.space.empty())
        return result;
    std::optional<SpaceFiles> space;
    if (reading.try_space)
        space = core::in_time<SpaceFiles>([read, folder = reading.space] { return read(folder); }, reading.patience);
    if (space) {
        result.state = "reached";
        if (!reading.cache.empty()) {
            write_copy(reading.cache, reading.space, space->files); // without it, only the next time offline is poorer
            touch(reading.cache);
        }
        result.refused = std::move(space->refused);
        result.files = std::move(space->files);
        return result;
    }
    result.state = reading.try_space ? "offline" : "waiting";
    result.refused = "The space folder cannot be reached.";
    result.files = read_copy(reading.cache, reading.space);
    if (result.files)
        result.copied = day_of(reading.cache);
    return result;
}

std::optional<SpaceFiles> read_space_files(const std::string &space_folder, std::optional<std::vector<core::ProfileFile>> (*files)(const std::string &),
                                           std::optional<core::Refusal> (*refuse)(const std::string &)) {
    auto read = files(space_folder);
    if (!read)
        return std::nullopt;
    const auto refusal = refuse(space_folder);
    return SpaceFiles{*std::move(read), refusal ? refusal->reason : std::string()};
}

std::optional<core::Refusal> refuse_space_folder(const std::string &space_folder, std::string_view folder, const std::string &instead) {
    std::error_code error;
    if (space_folder.empty())
        return core::Refusal{"There is no space folder."};
    if (!fs::is_directory(disk::native(space_folder), error))
        return core::Refusal{"The space folder cannot be reached."};
    if (space_files::asks_for_approval(space_folder)) {
        if (!may_approve(space_folder))
            return core::Refusal{"Your space approves what everyone uses. " + instead + ", or ask an admin of the space."};
        return std::nullopt;
    }
    if (!space_files::may_write(space_folder, folder))
        return core::Refusal{"You cannot write to the space folder."};
    return std::nullopt;
}

} // namespace library
