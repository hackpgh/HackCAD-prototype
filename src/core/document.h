/**
 * @file
 * The document store: the open document, the log of its commands, undo, redo and events (A-DOC-1).
 */
#pragma once

#include "core/commands.h"
#include "core/model.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core {

/**
 * A document that changes only through commands. Every function either does all of its work or changes nothing, also
 * when it throws. Use it from one thread; snapshots may go to others.
 */
class Document {
  public:
    /** An open document, with nothing to undo and one event that lists what is in it. */
    explicit Document(Model model = {}, const Registry &commands = builtin_commands());

    /** Checks and runs one command written as JSON, adds it to the log and returns the new revision. */
    std::variant<std::uint64_t, Refusal> execute(std::string_view command);

    /** What the document would be after a command. The document, the log and the events stay as they are. */
    std::variant<std::shared_ptr<const Model>, Refusal> preview(std::string_view command) const;

    /** Takes back the last step; false when there is nothing to undo. */
    bool undo();
    /** Brings back the step that was undone last; false when there is nothing to redo. */
    bool redo();

    /** What undo or redo would do next. */
    struct NextStep {
        std::string type, name;              ///< Of the step's first command.
        std::shared_ptr<const Model> target; ///< What the document will be.
        std::uint64_t made;                  ///< The revision that first had the step, or got it back by an undo or redo.
    };
    /** The step that undo (`back`) or redo would move; nothing when there is none. */
    std::optional<NextStep> next_step(bool back) const;

    /**
     * Undo or redo after a crash, of a step that this document may not have, because it is older than the file the document
     * was rebuilt from. The document becomes the target, and the step can be moved the other way again.
     */
    void move_to(bool back, const NextStep &step);

    /** Stops keeping events, while a document is rebuilt. */
    void silence();
    /** Keeps events again, beginning with the one for a document that was just opened. */
    void reopen();

    /** The content now. It stays as it is when the document changes. */
    std::shared_ptr<const Model> snapshot() const { return model_; }

    /** How many steps undo could take back. */
    std::size_t undo_depth() const { return done_.size(); }

    /** Counts the changes since the document was opened, undo and redo included. */
    std::uint64_t revision() const { return revision_; }

    /** The commands that made the document what it is since it was opened, as JSON. Undone ones are not in it. */
    std::vector<std::string> log() const;

    /** The events since clear_events(), oldest first. */
    const json::Array &events() const { return events_; }
    /** Forgets the events. */
    void clear_events() { events_.clear(); }

  private:
    /** A command in the log. */
    struct Entry {
        std::string id, text;
    };
    /** What one undo takes back: a command or a group of them. */
    struct Step {
        std::vector<Entry> commands;
        std::string type, name; ///< Of its first command.
        std::shared_ptr<const Model> before, after;
        std::uint64_t made; ///< As in NextStep.
    };
    /** A command that was checked and applied, but not kept yet. */
    struct Prepared {
        Entry entry;
        std::string type, name, group;
        std::shared_ptr<const Model> model;
        bool follows = false; ///< As in Applied.
        std::vector<std::string> notices = {}; ///< As in Applied.
    };

    std::variant<Prepared, Refusal> prepare(std::string_view command) const;
    bool move_step(std::vector<Step> &from, std::vector<Step> &to, bool back);
    void add_event(const char *cause, const Model &before, const Model &after, const Step *undo, const Step *redo,
                   std::vector<std::string> notices = {});

    const Registry *commands_;
    std::shared_ptr<const Model> model_;
    std::uint64_t revision_ = 0;
    std::vector<Step> done_, undone_; ///< Undo and redo take the last one.
    std::string group_;               ///< The group that the next command may join; empty for none.
    json::Array events_;
    bool silent_ = false;
};

} // namespace core
