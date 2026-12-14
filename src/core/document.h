/**
 * @file
 * The document store: the open document, the log of its commands, undo, redo and events (A-DOC-1).
 */
#pragma once

#include "core/commands.h"
#include "core/model.h"

#include <cstdint>
#include <memory>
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

    /** The content now. It stays as it is when the document changes. */
    std::shared_ptr<const Model> snapshot() const { return model_; }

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
    };
    /** A command that was checked and applied, but not kept yet. */
    struct Prepared {
        Entry entry;
        std::string type, name, group;
        std::shared_ptr<const Model> model;
    };

    std::variant<Prepared, Refusal> prepare(std::string_view command) const;
    bool move_step(std::vector<Step> &from, std::vector<Step> &to, bool back);
    void add_event(const char *cause, const Model &before, const Model &after, const Step *undo, const Step *redo);

    const Registry *commands_;
    std::shared_ptr<const Model> model_;
    std::uint64_t revision_ = 0;
    std::vector<Step> done_, undone_; ///< Undo and redo take the last one.
    std::string group_;               ///< The group that the next command may join; empty for none.
    json::Array events_;
};

} // namespace core
