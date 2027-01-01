#include "core/cam/post_files.h"

#include "core/cam/gcode_template.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

namespace fs = std::filesystem;

/** Files on their way to their places. What is not finished is taken back when it goes. */
class Placing {
  public:
    Placing(fs::path folder, disk::Disk &disk) : folder_(std::move(folder)), disk_(disk) {}
    Placing(const Placing &) = delete;
    Placing &operator=(const Placing &) = delete;
    ~Placing() {
        std::error_code ignored;
        if (!finished_)
            for (auto &one : files_) {
                if (one.placed)
                    fs::remove(one.target, ignored);
                if (!one.old.empty())
                    fs::rename(one.old, one.target, ignored);
            }
        for (const auto &one : files_) {
            fs::remove(one.fresh, ignored);
            if (finished_ && !one.old.empty())
                fs::remove(one.old, ignored);
        }
    }

    /** Writes a file beside its place. */
    std::error_code write(const NamedText &file) {
        const auto beside = [&] { return folder_ / disk::native("." + file.name + "." + disk::unique_name() + ".tmp"); };
        files_.push_back({.target = folder_ / disk::native(file.name), .fresh = beside()});
        std::error_code error;
        auto open = disk::open(files_.back().fresh, "wbx", error);
        if (!open)
            return error;
        error = disk_.write(open.get(), file.text);
        const auto ended = disk::finish(open);
        return error ? error : ended;
    }

    /** Moves all of them to their places. */
    std::error_code place(bool over) {
        for (auto &one : files_) {
            std::error_code error;
            if (fs::exists(one.target, error)) {
                if (!over)
                    return std::make_error_code(std::errc::file_exists);
                auto old = one.fresh;
                old += ".old";
                if ((error = disk::move(one.target, old)))
                    return error;
                one.old = std::move(old);
            }
            if ((error = disk::move(one.fresh, one.target)))
                return error;
            one.placed = true;
        }
        finished_ = true;
        return {};
    }

  private:
    struct File {
        fs::path target, fresh, old = {};
        bool placed = false;
    };
    fs::path folder_;
    disk::Disk &disk_;
    std::vector<File> files_;
    bool finished_ = false;
};

bool is_there(const fs::path &folder, const std::string &name) {
    std::error_code error;
    return fs::exists(fs::symlink_status(folder / disk::native(name), error));
}

std::vector<std::string> those_there(const fs::path &folder, const std::vector<NamedText> &files) {
    std::vector<std::string> result;
    for (const auto &file : files)
        if (is_there(folder, file.name))
            result.push_back(file.name);
    return result;
}

/** The first name that two of the files share. */
std::string shared_name(const std::vector<NamedText> &files) {
    for (std::size_t i = 0; i < files.size(); ++i)
        for (std::size_t j = 0; j < i; ++j)
            if (same_name(files[i].name, files[j].name))
                return files[i].name;
    return {};
}

} // namespace

std::string file_slug(std::string_view text) {
    constexpr std::size_t LONGEST = 40;
    std::string result;
    for (const char c : plain(text)) {
        const auto letter = static_cast<unsigned char>(c);
        if (std::isalnum(letter))
            result += static_cast<char>(std::tolower(letter));
        else if (!result.empty() && result.back() != '-')
            result += '-';
        if (result.size() == LONGEST)
            break;
    }
    while (result.ends_with('-'))
        result.pop_back();
    return result.empty() ? "job" : result;
}

bool same_name(std::string_view a, std::string_view b) {
    return std::ranges::equal(a, b, {}, [](unsigned char sign) { return std::tolower(sign); }, [](unsigned char sign) { return std::tolower(sign); });
}

// trace: R-CAM-024.C20, R-CAM-024.C24
Saving save_files(const std::string &folder, std::vector<NamedText> files, std::size_t stem, Existing existing, disk::Disk &disk) {
    const auto failed = [](const std::string &why) { return Saving{.problem = "Nothing was saved: " + why + "."}; };
    const auto place = disk::native(folder);
    std::error_code error;
    if (!fs::is_directory(place, error))
        return failed("the folder is not there");
    if (existing == Existing::rename) {
        const auto wanted = files;
        for (int number = 2; !those_there(place, files).empty(); ++number)
            for (std::size_t i = 0; i < files.size(); ++i)
                files[i].name = wanted[i].name.substr(0, stem) + "-" + std::to_string(number) + wanted[i].name.substr(stem);
    }
    if (const auto name = shared_name(files); !name.empty())
        return failed("two files would have the same name, " + name);
    if (auto there = those_there(place, files); !there.empty()) {
        if (existing != Existing::replace)
            return {.state = Saving::State::exists, .existing = std::move(there)};
        for (const auto &name : there)
            if (!fs::is_regular_file(place / disk::native(name), error))
                return failed(name + " is there already and is no file");
    }
    Placing placing(place, disk);
    for (const auto &file : files)
        if ((error = placing.write(file)))
            return failed(disk::reason(error));
    if ((error = placing.place(existing == Existing::replace)))
        return failed(disk::reason(error));
    Saving result{.state = Saving::State::saved};
    for (auto &file : files)
        result.names.push_back(std::move(file.name));
    return result;
}

} // namespace core::cam
