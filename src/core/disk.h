/**
 * @file
 * Files, with the differences between the systems kept in one place. Paths are UTF-8, and reasons fit into a sentence
 * such as "Can't save: the disk is full".
 */
#pragma once

#include "core/refusal.h"

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <variant>

namespace disk {

/** The path for the functions of this system; Windows would not read UTF-8 otherwise. */
std::filesystem::path native(const std::string &path);
/** The other way round. */
std::string utf8(const std::filesystem::path &path);

/** Why the system refused something. */
std::string reason(const std::error_code &error);

/** Closes a file when its owner goes. */
struct Close {
    /** Closes it. */
    void operator()(std::FILE *file) const { std::fclose(file); }
};
/** An open file. */
using File = std::unique_ptr<std::FILE, Close>;

/** Opens a file with a mode of `fopen`; null, and the error, when that fails. */
File open(const std::filesystem::path &path, const char *mode, std::error_code &error);

/** Closes a file when all of it is on the disk and not only with the system; tells what went wrong. The file is closed either way. */
std::error_code finish(File &file);

/** Moves a file over another one, and tries again where another program looks at it for a moment. */
std::error_code move(const std::filesystem::path &from, const std::filesystem::path &to);

/** Where bytes go. Tests put in one that fails. */
class Disk {
  public:
    virtual ~Disk() = default;
    /** Hands bytes to the system, so that they survive the end of this program. */
    virtual std::error_code write(std::FILE *file, std::string_view bytes);
};

/** The computer's. */
Disk &real();

/** All bytes of a file. */
std::variant<std::string, core::Refusal> read(const std::string &path);

/**
 * Puts bytes in the place of a file, or makes it. They go to another file in the same folder first, which takes the
 * place in one step: whatever happens, the file is either as before or complete. Returns the reason when it failed.
 *
 * With `spare`, a file in the same folder that is no longer needed, the bytes are written over it instead of into a new
 * file, and it is gone afterwards. That reuses its space on the disk: after a large file is deleted, the system can
 * hold up writes to other files for tens of milliseconds while it frees the space (#218).
 */
std::optional<core::Refusal> replace(const std::string &path, std::string_view bytes, Disk &disk,
                                     const std::string &spare = {});

/** Waits until what was written to a file so far would survive a power cut, as far as the system can say. */
void settle(const std::filesystem::path &path);

/** A name that no other file has. */
std::string unique_name();

/** A file that only one program can hold. The system lets go of it when the program ends, however it ends. */
class Lock {
  public:
    /** Holds the file, or gives nothing when it is held already, also by this program. Makes the file if told to. */
    static std::optional<Lock> take(const std::filesystem::path &path, bool make);

    Lock(Lock &&other) noexcept;
    Lock &operator=(Lock &&other) noexcept;
    ~Lock();

  private:
    explicit Lock(std::intptr_t handle) : handle_(handle) {}
    static constexpr std::intptr_t NONE = -1;
    std::intptr_t handle_; ///< A file descriptor, or a HANDLE on Windows.
};

} // namespace disk
