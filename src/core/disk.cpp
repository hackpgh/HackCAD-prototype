#include "core/disk.h"

#include <cerrno>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <utility>
#include <variant>

#ifdef _WIN32
#include <windows.h>

#include <io.h>
#include <share.h>
#include <stdlib.h>
#include <wchar.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

#ifdef __EMSCRIPTEN__
#include <map>
#include <mutex>

#include <sys/stat.h>
#endif

namespace disk {
namespace {

#ifdef __EMSCRIPTEN__
/**
 * What this module holds. Emscripten's flock says yes to everybody and holds nothing, so a project that is open would
 * count as left behind. This knows nothing of a second module, such as another tab with the same files.
 */
struct Held {
    std::mutex guard;
    std::map<int, std::pair<dev_t, ino_t>> files; ///< By descriptor.
};

Held &held() {
    static Held held;
    return held;
}
#endif

#ifndef _WIN32
/** Holds an open file, unless it is held already. Closing it lets go. */
bool hold(int file) {
#ifdef __EMSCRIPTEN__
    struct stat about {};
    if (fstat(file, &about))
        return false;
    const std::pair key(about.st_dev, about.st_ino);
    const std::scoped_lock guard(held().guard);
    for (const auto &[other, its_key] : held().files)
        if (its_key == key)
            return false;
    held().files.emplace(file, key);
    return true;
#else
    return !flock(file, LOCK_EX | LOCK_NB);
#endif
}
#endif

/** What the last function of the C library that failed said. Never "no error". */
std::error_code last_error() {
#ifdef _WIN32
    // errno calls this "no permission", but people can do something about it.
    if (_doserrno == ERROR_SHARING_VIOLATION || _doserrno == ERROR_LOCK_VIOLATION)
        return std::make_error_code(std::errc::device_or_resource_busy);
#endif
    return {errno ? errno : EIO, std::generic_category()};
}

/** Waits until the bytes are on the disk and not only with the system, so that a power cut does not lose them. */
std::error_code settle(std::FILE *file) {
#ifdef _WIN32
    return _commit(_fileno(file)) ? last_error() : std::error_code();
#else
    return fsync(fileno(file)) && errno != EINVAL && errno != ENOTSUP ? last_error() : std::error_code();
#endif
}

/** Ends a file after `size` bytes. */
std::error_code cut(std::FILE *file, std::uintmax_t size) {
    errno = 0;
#ifdef _WIN32
    return _chsize_s(_fileno(file), static_cast<long long>(size)) ? last_error() : std::error_code();
#else
    return ftruncate(fileno(file), static_cast<off_t>(size)) ? last_error() : std::error_code();
#endif
}

} // namespace

std::filesystem::path native(const std::string &path) { return std::u8string(path.begin(), path.end()); }

std::string utf8(const std::filesystem::path &path) {
    const auto text = path.u8string();
    return {text.begin(), text.end()};
}

std::string reason(const std::error_code &error) {
    const std::pair<std::errc, const char *> known[] = {
        {std::errc::no_space_on_device, "the disk is full"},
        {std::errc::permission_denied, "there is no permission"},
        {std::errc::operation_not_permitted, "there is no permission"},
        {std::errc::read_only_file_system, "the disk is write-protected"},
        {std::errc::device_or_resource_busy, "another program is using the file"},
        {std::errc::text_file_busy, "another program is using the file"},
        {std::errc::no_such_file_or_directory, "the file or folder does not exist"},
        {std::errc::not_a_directory, "the file or folder does not exist"},
        {std::errc::is_a_directory, "it is a folder"},
        {std::errc::filename_too_long, "the name is too long"},
    };
    for (const auto &[code, text] : known)
        if (error == code)
            return text;
    return "the system reports error " + std::to_string(error.value());
}

File open(const std::filesystem::path &path, const char *mode, std::error_code &error) {
    error.clear();
    errno = 0;
#ifdef _WIN32
    _doserrno = 0;
    // As fopen does elsewhere: others may read and write the file too.
    const std::wstring wide(mode, mode + std::char_traits<char>::length(mode));
    File file(_wfsopen(path.c_str(), wide.c_str(), _SH_DENYNO));
#else
    File file(std::fopen(path.c_str(), mode));
#endif
    if (!file)
        error = last_error();
    return file;
}

std::error_code move(const std::filesystem::path &from, const std::filesystem::path &to) {
    std::error_code error;
    std::filesystem::rename(from, to, error);
#ifdef _WIN32
    // Virus scanners and search indexes open a new file for a moment.
    for (int i = 0; error && i < 10; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        std::filesystem::rename(from, to, error);
    }
#endif
    return error;
}

std::error_code finish(File &file) {
    auto error = settle(file.get());
    if (std::fclose(file.release()) && !error)
        error = last_error();
    return error;
}

std::error_code Disk::write(std::FILE *file, std::string_view bytes) {
    errno = 0;
    if (std::fwrite(bytes.data(), 1, bytes.size(), file) != bytes.size() || std::fflush(file))
        return last_error();
    return {};
}

Disk &real() {
    static Disk disk;
    return disk;
}

std::variant<std::string, core::Refusal> read(const std::string &path) {
    std::error_code error;
    if (std::filesystem::is_directory(native(path), error)) // some systems open a folder and fail later
        return core::Refusal{reason(std::make_error_code(std::errc::is_a_directory))};
    const auto file = open(native(path), "rb", error);
    if (!file)
        return core::Refusal{reason(error)};
    std::string result;
    const auto size = std::filesystem::file_size(native(path), error);
    if (!error)
        result.reserve(static_cast<std::size_t>(size));
    char part[65536];
    while (const auto count = std::fread(part, 1, sizeof part, file.get()))
        result.append(part, count);
    if (std::ferror(file.get()))
        return core::Refusal{reason(last_error())};
    return result;
}

std::optional<core::Refusal> replace(const std::string &path, std::string_view bytes, Disk &disk,
                                     const std::string &spare) {
    namespace fs = std::filesystem;
    std::error_code error;
    auto target = native(path);
    if (fs::is_symlink(target, error)) // write to where it leads, or the link would become a file
        if (const auto there = fs::canonical(target, error); !error)
            target = there;
    const bool exists = fs::exists(target, error);
    // The folder alone decides whether a file can be replaced, so ask the file itself whether it may be written.
    if (exists && !open(target, "r+b", error))
        return core::Refusal{reason(error)};

    const auto other = target.parent_path() / native("." + utf8(target.filename()) + "." + unique_name() + ".tmp");
    File file;
    if (!spare.empty()) {
        // Renamed first, so that a crash in the middle leaves no half-written file under the spare's name.
        std::error_code moved;
        fs::rename(native(spare), other, moved);
        if (!moved && !(file = open(other, "r+b", moved)))
            fs::remove(other, moved);
    }
    const bool reused = file != nullptr;
    if (!reused)
        file = open(other, "wbx", error);
    if (file) {
        error = disk.write(file.get(), bytes);
        if (!error && reused)
            error = cut(file.get(), bytes.size()); // the spare may have been longer
        if (const auto ended = finish(file); !error)
            error = ended;
#ifndef _WIN32
        if (exists && !error)
            fs::permissions(other, fs::status(target).permissions(), error);
#endif
        if (!error)
            error = move(other, target);
    } else {
        return core::Refusal{reason(error)};
    }
    if (!error)
        return {};
    std::error_code ignored;
    fs::remove(other, ignored);
    return core::Refusal{reason(error)};
}

void settle(const std::filesystem::path &path) {
    std::error_code error;
    if (const auto file = open(path, "r+b", error))
        settle(file.get());
}

std::string unique_name() {
    std::random_device random;
    std::string result;
    for (int i = 0; i < 4; ++i)
        for (auto [bits, n] = std::pair{random(), 0}; n < 8; ++n, bits >>= 4)
            result += "0123456789abcdef"[bits & 15];
    return result;
}

std::optional<Lock> Lock::take(const std::filesystem::path &path, bool make) {
#ifdef _WIN32
    const auto handle = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr,
                                    make ? OPEN_ALWAYS : OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
        return std::nullopt;
    return Lock(reinterpret_cast<std::intptr_t>(handle));
#else
    const int file = ::open(path.c_str(), O_RDWR | O_CLOEXEC | (make ? O_CREAT : 0), 0600);
    if (file < 0)
        return std::nullopt;
    if (!hold(file)) {
        ::close(file);
        return std::nullopt;
    }
    return Lock(file);
#endif
}

Lock::Lock(Lock &&other) noexcept : handle_(std::exchange(other.handle_, NONE)) {}

Lock &Lock::operator=(Lock &&other) noexcept {
    std::swap(handle_, other.handle_);
    return *this;
}

Lock::~Lock() {
    if (handle_ == NONE)
        return;
#ifdef _WIN32
    CloseHandle(reinterpret_cast<HANDLE>(handle_));
#else
    const int file = static_cast<int>(handle_);
#ifdef __EMSCRIPTEN__
    const std::scoped_lock guard(held().guard);
    held().files.erase(file);
#endif
    ::close(file);
#endif
}

} // namespace disk
