/**
 * @file
 * What is kept outside the project file so that a crash loses nothing: a journal of every change, and a copy of the
 * project every minute (R-APP-007, R-APP-008).
 *
 * Every open project with changes has a folder of its own in the recovery folder:
 *
 * - `lock`, held while the project is open, so that another HackCAD can tell it from one that was left behind
 * - `journal.jsonl`, whose first line says what the project was like before the changes, with one line per change after it
 * - `copy-<n>.hackcad`, the project after the first n changes of the journal
 */
#pragma once

#include "core/disk.h"
#include "core/json.h"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core {

/** Milliseconds since the start of 1970, UTC. */
std::int64_t system_clock();

/** Where and how often recovery data is written. */
struct Recovery {
    std::string folder;             ///< Empty to write none.
    std::int64_t interval = 60'000; ///< Milliseconds from a change to the copy that has it.
    std::function<std::int64_t()> clock = &system_clock;
    disk::Disk *disk = &disk::real();
};

/** A project that was left behind by a crash. */
struct Recoverable {
    std::string id;              ///< The name of its folder.
    std::string path;            ///< The project file; empty when the project was never saved.
    std::size_t changes = 0;     ///< Lines in the journal after the first.
    std::int64_t last_change = 0; ///< As from a clock.
    std::string name = {};        ///< As its file, or as it was named when it was made; empty when it was not.
};

/** The projects that were left behind, the last one changed first. Those open in a running HackCAD are not among them. */
std::vector<Recoverable> find_recoverable(const std::string &folder);

/** The name of a project: that of its file without the ending. */
std::string project_name(const std::string &path);

/** The recovery folder of one project, held by this program. */
class Keeper {
  public:
    /** Makes a folder with a journal that begins with this line. Nothing is written before the first change. */
    Keeper(const Recovery &settings, json::Value first_line);
    /** Lets go of the folder and leaves the data. */
    ~Keeper() = default;
    Keeper(const Keeper &) = delete;
    Keeper &operator=(const Keeper &) = delete;

    /** Takes over a folder that was left behind; nothing when it is gone or in use. */
    static std::unique_ptr<Keeper> adopt(const Recovery &settings, const std::string &id);

    /** Adds a change and hands it to the system. When that fails, problem() says why, and the next call tries again. */
    void add(const json::Value &line) noexcept;
    /** Tries again what could not be written. */
    void retry() noexcept { flush(); }
    /** Why changes could not be written; empty when they all are. */
    const std::string &problem() const { return problem_; }

    /** A line of the journal. */
    struct Line {
        json::Value value;   ///< Null when the line is damaged.
        std::uintmax_t end; ///< Where it ends in the file.
    };
    /** The first line of a journal that was taken over. */
    const json::Value &first() const { return lines_.front().value; }
    /** Its other lines, without an incomplete one at the end. */
    std::vector<Line> changes() const { return {lines_.begin() + 1, lines_.end()}; }
    /** Forgets the changes of the journal after the first `count`, and the copies that have them. */
    std::optional<core::Refusal> cut(std::size_t count);
    /** Removes the copies that have more than `count` changes. */
    void drop_copies_after(std::size_t count) const;

    /** The number of changes so far. */
    std::size_t count() const { return count_; }
    /** The newest copy and the number of changes it has. */
    std::optional<std::pair<std::string, std::size_t>> copy() const;
    /**
     * Writes a copy and removes the older ones, keeping the newest of them as the spare that the next copy is written
     * over; returns the reason when that fails. Any thread may do it.
     */
    std::optional<core::Refusal> write_copy(std::string_view bytes, std::size_t count) const;

    /** Deletes the folder. */
    void clear() noexcept;

  private:
    Keeper(const Recovery &settings, std::filesystem::path folder);
    void flush() noexcept;

    disk::Disk *disk_;
    std::filesystem::path root_, folder_;
    std::optional<disk::Lock> lock_;
    disk::File journal_;
    std::string pending_;       ///< Lines that are not in the file yet.
    std::uintmax_t size_ = 0;   ///< The part of the file that is sure to be complete.
    std::size_t count_ = 0;
    std::string problem_;
    std::vector<Line> lines_; ///< Of a journal that was taken over.
};

} // namespace core
