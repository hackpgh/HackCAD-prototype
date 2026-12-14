/**
 * @file
 * One open project: its document, its file, and what is kept of it in case of a crash (A-DOC-1, A-FILE-1).
 */
#pragma once

#include "core/document.h"
#include "core/files.h"
#include "core/recovery.h"

#include <atomic>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <variant>

namespace core {

/** Whether a project is saved, and when its last recovery copy was made. */
struct SaveState {
    bool unsaved = false;
    std::optional<std::int64_t> copied; ///< The time of the last recovery copy since it was saved or opened.
    std::string problem;                ///< Why the last recovery copy or journal line was not written; empty if it was.
};

/**
 * An open project. All changes go through it, so that each is in the journal before the caller hears that it is done.
 * Destroying it closes the project in the normal way, which deletes its recovery data; unsaved changes are lost.
 * Use it from one thread.
 */
class Session {
  public:
    /** A project just opened, or a new one with an empty path. */
    explicit Session(Project project = {}, std::string path = "", Recovery recovery = {},
                     const Registry &commands = builtin_commands());
    ~Session();
    Session(const Session &) = delete;
    Session &operator=(const Session &) = delete;

    /** Opens a project file. */
    static std::variant<std::unique_ptr<Session>, Refusal, NewerFile> open(const std::string &path, const Opening &how,
                                                                           const Recovery &recovery);

    /** A project as it was before a crash. */
    struct Restored;
    /**
     * Rebuilds a project that was left behind and takes over its recovery data. Refuses when neither the file it began
     * with nor a copy is there; the data stays then.
     */
    static std::variant<Restored, Refusal> restore(const std::string &id, const Recovery &recovery);

    /** Document::execute(), with a line in the journal. */
    std::variant<std::uint64_t, Refusal> execute(std::string_view command);
    /** Document::undo(), with a line in the journal. */
    bool undo() { return step(true); }
    /** Document::redo(), with a line in the journal. */
    bool redo() { return step(false); }

    /** Saves to a file, which becomes the project's, and deletes the recovery data. Changes nothing when it fails. */
    std::optional<Refusal> save(const std::string &path);

    /** Starts a recovery copy when it is time for one. Call it about once a second; it never waits for the disk. */
    void tick();
    /** Waits for a recovery copy that is being written. */
    void finish_copy();

    /** The state as of the last call. */
    SaveState state() const;

    /** The document, for reading. */
    const Document &document() const { return document_; }
    /** Forgets the document's events. */
    void clear_events() { document_.clear_events(); }
    /** The project file; empty when the project was never saved. */
    const std::string &path() const { return path_; }

    /** What the project is called: as its file, or as it was named when it was made. Empty when it was not. */
    std::string name() const;

    /** Changes where recovery data goes; false, and no change, when there have been changes already. */
    bool use(const Recovery &recovery);

  private:
    bool step(bool back);
    void note(json::Object line);
    void settle_copy();
    json::Value first_line() const;
    bool replay(const json::Value &line);
    std::size_t replay_all(const std::vector<Keeper::Line> &lines, std::size_t from);

    Document document_;
    std::shared_ptr<const Extras> extras_;
    std::string name_; ///< For as long as there is no file.
    std::string path_;
    std::optional<std::pair<std::size_t, std::uint32_t>> file_; ///< Size and checksum of the project file.
    std::shared_ptr<const Model> saved_; ///< What the file says; null when that is not known.

    Recovery recovery_;
    std::unique_ptr<Keeper> keeper_;          ///< Null until the first change.
    std::uint64_t basis_ = 0;                 ///< The revision of the file or of the newest copy.
    std::optional<std::int64_t> first_change_; ///< After the newest copy.
    std::optional<std::int64_t> copied_;

    /** A copy that is being written on a thread of its own. */
    struct Copying {
        std::atomic<bool> done = false;
        std::optional<Refusal> refusal;
        std::int64_t time = 0;
        std::thread thread;
    };
    std::unique_ptr<Copying> copying_;
    std::string copy_problem_;
};

struct Session::Restored {
    std::unique_ptr<Session> session;
    std::size_t left_out = 0;     ///< Changes that could not be replayed.
    std::int64_t last_change = 0; ///< The time of the last one that could.
};

} // namespace core
