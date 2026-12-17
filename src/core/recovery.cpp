#include "core/recovery.h"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

namespace core {
namespace {

namespace fs = std::filesystem;

constexpr const char *LOCK = "lock", *JOURNAL = "journal.jsonl", *SPARE = "spare";

/** All complete lines of a journal, the first one included; none when that one cannot be read. */
std::vector<Keeper::Line> read_journal(const fs::path &folder) {
    const auto read = disk::read(disk::utf8(folder / JOURNAL));
    const auto *text = std::get_if<std::string>(&read);
    std::vector<Keeper::Line> result;
    if (!text)
        return result;
    for (std::size_t from = 0, to; (to = text->find('\n', from)) != std::string::npos; from = to + 1)
        result.push_back({json::parse(std::string_view(*text).substr(from, to - from)).value_or(json::Value{}), to + 1});
    if (!result.empty() && !result.front().value.as<json::Object>())
        result.clear();
    return result;
}

/** The number in the name of a copy. */
std::optional<std::size_t> copy_number(const fs::path &file) {
    const auto name = disk::utf8(file.filename());
    constexpr std::string_view BEFORE = "copy-", AFTER = ".hackcad";
    if (!name.starts_with(BEFORE) || !name.ends_with(AFTER) || name.size() <= BEFORE.size() + AFTER.size())
        return {};
    std::size_t result = 0;
    const auto *end = name.data() + name.size() - AFTER.size();
    const auto [stopped, error] = std::from_chars(name.data() + BEFORE.size(), end, result);
    return error == std::errc() && stopped == end ? std::optional(result) : std::nullopt;
}

/** What is in a folder; nothing when it cannot be read. */
std::vector<fs::path> list(const fs::path &folder) {
    std::vector<fs::path> result;
    std::error_code error;
    for (fs::directory_iterator at(folder, error), end; !error && at != end; at.increment(error))
        result.push_back(at->path());
    return result;
}

/** The copies in a folder. */
std::vector<std::pair<fs::path, std::size_t>> copies(const fs::path &folder) {
    std::vector<std::pair<fs::path, std::size_t>> result;
    for (const auto &file : list(folder))
        if (const auto number = copy_number(file))
            result.emplace_back(file, *number);
    return result;
}

/** Puts the place to write in a file at a number of bytes from its start. */
bool seek(std::FILE *file, std::uintmax_t place) {
#ifdef _WIN32
    return !_fseeki64(file, static_cast<long long>(place), SEEK_SET);
#else
    return !fseeko(file, static_cast<off_t>(place), SEEK_SET);
#endif
}

} // namespace

std::int64_t system_clock() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string project_name(const std::string &path) { return disk::utf8(disk::native(path).stem()); }

std::vector<Recoverable> find_recoverable(const std::string &folder) {
    std::vector<Recoverable> result;
    for (const auto &place : list(disk::native(folder))) {
        const auto lock = disk::Lock::take(place / LOCK, false);
        if (!lock)
            continue; // open in another HackCAD, or not a folder of ours
        const auto lines = read_journal(place);
        if (lines.size() < 2)
            continue;
        Recoverable found{disk::utf8(place.filename()), "", lines.size() - 1, 0};
        if (const auto *path = lines.front().value.member("path"); path && path->as<std::string>())
            found.path = *path->as<std::string>();
        if (const auto *name = lines.front().value.member("name"); found.path.empty() && name && name->as<std::string>())
            found.name = *name->as<std::string>();
        else
            found.name = project_name(found.path);
        for (const auto &line : lines)
            if (const auto *time = line.value.member("time"); time && time->as<double>())
                found.last_change = static_cast<std::int64_t>(std::clamp(*time->as<double>(), 0.0, 1e15));
        result.push_back(std::move(found));
    }
    std::sort(result.begin(), result.end(), [](const auto &a, const auto &b) {
        return std::pair(b.last_change, a.id) < std::pair(a.last_change, b.id);
    });
    return result;
}

Keeper::Keeper(const Recovery &settings, fs::path folder)
    : disk_(settings.disk), root_(disk::native(settings.folder)), folder_(std::move(folder)) {}

Keeper::Keeper(const Recovery &settings, json::Value first_line)
    : Keeper(settings, disk::native(settings.folder) / disk::unique_name()) {
    pending_ = json::write(first_line) + "\n";
}

std::unique_ptr<Keeper> Keeper::adopt(const Recovery &settings, const std::string &id) {
    const auto folder = disk::native(settings.folder) / disk::native(id);
    if (id.empty() || folder.filename() != disk::native(id) || id.starts_with('.')) // a name, not a way elsewhere
        return nullptr;
    auto lock = disk::Lock::take(folder / LOCK, false);
    auto lines = read_journal(folder);
    if (!lock || lines.empty())
        return nullptr;
    std::unique_ptr<Keeper> result(new Keeper(settings, folder));
    result->lock_ = std::move(lock);
    result->lines_ = std::move(lines);
    result->count_ = result->lines_.size() - 1;
    result->size_ = result->lines_.back().end;
    return result;
}

void Keeper::add(const json::Value &line) noexcept {
    try {
        pending_ += json::write(line) + "\n";
        ++count_;
    } catch (const std::exception &) {
        problem_ = "out of memory"; // short enough to need no memory
        return;
    }
    flush();
}

/** Writes what is pending. A part that a failed call left in the file is written over by the next one. */
void Keeper::flush() noexcept {
    if (pending_.empty())
        return;
    try {
        std::error_code error;
        if (!lock_) {
            fs::create_directories(folder_, error);
            if (!error && !(lock_ = disk::Lock::take(folder_ / LOCK, true)))
                error = std::make_error_code(std::errc::permission_denied);
        }
        if (!error && !journal_) {
            // "w" empties a file, and "a" would always write at its end.
            journal_ = disk::open(folder_ / JOURNAL, size_ ? "r+b" : "w+b", error);
        }
        if (!error && !seek(journal_.get(), size_))
            error = std::make_error_code(std::errc::io_error);
        if (!error)
            error = disk_->write(journal_.get(), pending_);
        if (error) {
            journal_.reset();
            problem_ = disk::reason(error);
            return;
        }
        size_ += pending_.size();
        pending_.clear();
        problem_.clear();
    } catch (const std::exception &) {
        problem_ = "out of memory";
    }
}

std::optional<Refusal> Keeper::cut(std::size_t count) {
    lines_.resize(count + 1);
    size_ = lines_.back().end;
    count_ = count;
    drop_copies_after(count);
    std::error_code error;
    fs::resize_file(folder_ / JOURNAL, size_, error);
    return error ? std::optional(Refusal{disk::reason(error)}) : std::nullopt;
}

void Keeper::drop_copies_after(std::size_t count) const {
    std::error_code ignored;
    for (const auto &[file, number] : copies(folder_))
        if (number > count)
            fs::remove(file, ignored);
}

std::optional<std::pair<std::string, std::size_t>> Keeper::copy() const {
    const auto all = copies(folder_);
    const auto newest =
        std::max_element(all.begin(), all.end(), [](const auto &a, const auto &b) { return a.second < b.second; });
    if (newest == all.end())
        return {};
    return std::pair(disk::utf8(newest->first), newest->second);
}

std::optional<Refusal> Keeper::write_copy(std::string_view bytes, std::size_t count) const {
    disk::settle(folder_ / JOURNAL); // after a power cut the journal must not be older than the copy
    // The copy goes over the space of the one before the last, and the last one is kept for the next copy instead of
    // being deleted: after a large file is deleted, the system can hold up the journal line of a change (#218).
    const auto spare = folder_ / SPARE;
    std::error_code ignored;
    const auto there = fs::exists(spare, ignored) ? disk::utf8(spare) : std::string();
    const auto name = disk::utf8(folder_ / ("copy-" + std::to_string(count) + ".hackcad"));
    if (auto refusal = disk::replace(name, bytes, *disk_, there))
        return refusal;
    auto older = copies(folder_);
    std::erase_if(older, [count](const auto &copy) { return copy.second >= count; });
    std::sort(older.begin(), older.end(), [](const auto &a, const auto &b) { return a.second > b.second; });
    for (const auto &older_copy : older) {
        if (!fs::exists(spare, ignored)) {
            fs::rename(older_copy.first, spare, ignored);
            if (!ignored)
                continue;
        }
        fs::remove(older_copy.first, ignored);
    }
    return {};
}

void Keeper::clear() noexcept {
    if (!lock_)
        return;
    journal_.reset();
    // The journal goes first and the lock last, so that nobody finds half a project. Windows deletes no open file.
    std::error_code ignored;
    fs::remove(folder_ / JOURNAL, ignored);
    for (const auto &file : list(folder_))
        if (file.filename() != LOCK)
            fs::remove(file, ignored);
    lock_.reset();
    fs::remove(folder_ / LOCK, ignored);
    fs::remove(folder_, ignored);
}

} // namespace core
