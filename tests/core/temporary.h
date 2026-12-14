// A folder for the files of one test, which goes with it.
#pragma once

#include "core/disk.h"

#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

class Temporary {
  public:
    Temporary() : folder_(std::filesystem::temp_directory_path() / ("hackcad_test_" + disk::unique_name())) {
        std::filesystem::create_directories(folder_);
    }
    ~Temporary() {
        std::error_code ignored;
        std::filesystem::permissions(folder_, std::filesystem::perms::owner_all, ignored);
        std::filesystem::remove_all(folder_, ignored);
    }
    Temporary(const Temporary &) = delete;
    Temporary &operator=(const Temporary &) = delete;

    const std::filesystem::path &folder() const { return folder_; }
    // The UTF-8 path of a file in it.
    std::string path(const std::string &name) const { return disk::utf8(folder_ / disk::native(name)); }
    // The names of what is in it.
    std::vector<std::string> names() const {
        std::vector<std::string> result;
        for (const auto &file : std::filesystem::directory_iterator(folder_))
            result.push_back(disk::utf8(file.path().filename()));
        return result;
    }

  private:
    std::filesystem::path folder_;
};

// The bytes of a file; empty when there is none.
inline std::string bytes_of(const std::string &path) {
    const auto read = disk::read(path);
    const auto *bytes = std::get_if<std::string>(&read);
    return bytes ? *bytes : "";
}

inline void put(const std::string &path, const std::string &bytes) {
    if (const auto refusal = disk::replace(path, bytes, disk::real()))
        throw std::runtime_error(path + ": " + refusal->reason);
}
