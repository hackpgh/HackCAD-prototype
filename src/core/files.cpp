#include "core/files.h"

#include <filesystem>
#include <fstream>
#include <iterator>

namespace {

/** The path for the functions of this system; Windows would not read UTF-8 otherwise. */
std::filesystem::path native(const std::string &path) { return std::u8string(path.begin(), path.end()); }

} // namespace

std::optional<core::Refusal> core::save(const Model &model, const std::string &path) {
    std::ofstream file(native(path), std::ios::binary);
    file << write(model);
    file.close();
    if (!file)
        return Refusal{"The file could not be written: " + path};
    return {};
}

std::variant<core::Model, core::Refusal> core::open(const std::string &path) {
    std::error_code error;
    std::ifstream file;
    if (std::filesystem::is_regular_file(native(path), error)) // some systems open a folder and fail later
        file.open(native(path), std::ios::binary);
    if (!file.is_open())
        return Refusal{"The file could not be opened: " + path};
    const std::string text{std::istreambuf_iterator<char>(file), {}};
    auto result = read(text);
    if (const auto *refusal = std::get_if<Refusal>(&result))
        return Refusal{path + " is not a document this HackCAD can open. " + refusal->reason};
    return result;
}
