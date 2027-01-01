#include "core/document.h"

#include "core/assembly/interfaces.h"
#include "core/assembly/mates.h"
#include "core/attach/attachment.h"
#include "core/attach/links.h"
#include "core/attach/overlays.h"
#include "core/drawing/dimensions.h"
#include "core/electronics/case_links.h"
#include "core/exchange/references.h"
#include "core/history/chain.h"
#include "core/params/commands.h"
#include "core/params/stock_sizes.h"
#include "core/schema.h"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core {

namespace {

/** What the first event of a document compares it with, so that the event lists all parts, but no setting. */
Model empty_like(const Model &model) {
    Model result;
    result.units = model.units;
    return result;
}

} // namespace

Document::Document(Model model, const Registry &commands)
    : commands_(&commands), model_(std::make_shared<const Model>(std::move(model))) {
    add_event("opened", empty_like(*model_), *model_, nullptr, nullptr);
}

/** Does all of a command but keeping the result. */
std::variant<Document::Prepared, Refusal> Document::prepare(std::string_view command) const {
    const auto value = json::parse(command);
    if (!value)
        return Refusal{"The command is not JSON."};
    if (auto problem = schema::check(*value, *schema::definition("envelope")))
        return Refusal{*problem};
    const auto &type = *value->member("type")->as<std::string>();
    const auto found = commands_->find(type);
    if (found == commands_->end())
        return Refusal{"`type` names no command of this HackCAD: " + type};
    if (auto problem = schema::check(*value, *found->second.rule))
        return Refusal{*problem};
    const auto &id = *value->member("id")->as<std::string>();
    for (const auto &step : done_)
        if (std::any_of(step.commands.begin(), step.commands.end(), [&](const Entry &e) { return e.id == id; }))
            return Refusal{"`id` was used by an earlier command: " + id};

    const auto &args = *value->member("args");
    auto begun = params::begin(*model_, args); // new parameters come first
    if (auto *refusal = std::get_if<Refusal>(&begun))
        return std::move(*refusal);
    const auto &start = std::get<params::Begun>(begun);
    auto outcome = found->second.apply(start.model, start.args);
    if (auto *refusal = std::get_if<Refusal>(&outcome))
        return std::move(*refusal);
    auto &applied = std::get<Applied>(outcome);
    if (auto refusal = attach::refuse_linked_edit(start.model, applied.model))
        return std::move(*refusal);
    attach::settle(*model_, applied.model);
    assembly::settle(*model_, applied.model);
    const auto joined = applied.model;
    assembly::settle_interfaces(*model_, applied.model);
    if (joined.parts != applied.model.parts) // an interface sketch that went with its joint may have been the source of others
        attach::follow_all(joined, applied.model);
    drawing::settle(*model_, applied.model);
    if (auto refusal = history::refuse_loop(*model_, applied.model))
        return std::move(*refusal);
    if (auto refusal = electronics::refuse_case_loop(*model_, applied.model))
        return std::move(*refusal);
    if (auto refusal = exchange::refuse_changed_reference(*model_, applied.model))
        return std::move(*refusal);
    if (auto refusal = params::refuse_milled(*model_, applied.model))
        return std::move(*refusal);
    const auto *group = value->member("group");
    return Prepared{{id, json::write(*value)},
                    type,
                    std::move(applied.name),
                    group ? *group->as<std::string>() : "",
                    std::make_shared<const Model>(std::move(applied.model)),
                    applied.follows,
                    std::move(applied.notices)};
}

std::variant<std::uint64_t, Refusal> Document::execute(std::string_view command) {
    auto outcome = prepare(command);
    if (auto *refusal = std::get_if<Refusal>(&outcome))
        return std::move(*refusal);
    auto &next = std::get<Prepared>(outcome);

    const bool follows = next.follows && !done_.empty() && undone_.empty();
    const bool joins = follows || (!group_.empty() && group_ == next.group);
    Step step{{}, next.type, next.name, model_, next.model, revision_ + 1};
    const auto events = events_.size();
    add_event("command", *model_, *next.model, joins ? &done_.back() : &step, nullptr, std::move(next.notices));
    try {
        if (joins) {
            done_.back().commands.push_back(std::move(next.entry));
        } else {
            step.commands.push_back(std::move(next.entry));
            done_.push_back(std::move(step));
        }
    } catch (...) {
        events_.resize(events);
        throw;
    }
    // Nothing from here on can throw.
    done_.back().after = next.model;
    undone_.clear();
    if (!follows) // what comes next can still join the command before it
        group_ = std::move(next.group);
    model_ = std::move(next.model);
    return ++revision_;
}

std::variant<std::shared_ptr<const Model>, Refusal> Document::preview(std::string_view command) const {
    auto outcome = prepare(command);
    if (auto *refusal = std::get_if<Refusal>(&outcome))
        return std::move(*refusal);
    return std::move(std::get<Prepared>(outcome).model);
}

bool Document::undo() { return move_step(done_, undone_, true); }

bool Document::redo() { return move_step(undone_, done_, false); }

/** Undo and redo: moves the last step from one list to the other. */
bool Document::move_step(std::vector<Step> &from, std::vector<Step> &to, bool back) {
    if (from.empty())
        return false;
    const auto &step = from.back();
    const auto target = back ? step.before : step.after;
    const auto *next = from.size() > 1 ? &from[from.size() - 2] : nullptr;
    const auto events = events_.size();
    add_event(back ? "undo" : "redo", *model_, *target, back ? next : &step, back ? &step : next);
    try {
        to.push_back(std::move(from.back()));
    } catch (...) {
        events_.resize(events);
        throw;
    }
    from.pop_back();
    group_.clear();
    model_ = target;
    to.back().made = ++revision_;
    return true;
}

std::optional<Document::NextStep> Document::next_step(bool back) const {
    const auto &list = back ? done_ : undone_;
    if (list.empty())
        return {};
    const auto &step = list.back();
    return NextStep{step.type, step.name, back ? step.before : step.after, step.made};
}

void Document::move_to(bool back, const NextStep &step) {
    auto &from = back ? done_ : undone_;
    if (from.empty())
        from.push_back({{}, step.type, step.name, model_, model_, revision_});
    (back ? from.back().before : from.back().after) = step.target;
    move_step(from, back ? undone_ : done_, back);
}

void Document::silence() { silent_ = true; }

void Document::reopen() {
    silent_ = false;
    events_.clear();
    add_event("opened", empty_like(*model_), *model_, done_.empty() ? nullptr : &done_.back(),
              undone_.empty() ? nullptr : &undone_.back());
}

std::vector<std::string> Document::log() const {
    std::vector<std::string> result;
    for (const auto &step : done_)
        for (const auto &entry : step.commands)
            result.push_back(entry.text);
    return result;
}

/** Adds the event for the change to the next revision, or for the first one when the document is opened. */
void Document::add_event(const char *cause, const Model &before, const Model &after, const Step *undo,
                         const Step *redo, std::vector<std::string> notices) {
    if (silent_)
        return;
    const auto list = [](const std::vector<Entity> &entities) {
        json::Array result;
        for (const auto &[kind, id] : entities)
            result.push_back({json::Object{{"kind", {kind}}, {"id", {id}}}});
        return json::Value{std::move(result)};
    };
    const auto changes = compare(before, after);
    const bool opened = std::string_view(cause) == "opened";
    json::Object event{{"schema", {static_cast<double>(schema::version())}},
                       {"type", {std::string("document_changed")}},
                       {"revision", {static_cast<double>(opened ? revision_ : revision_ + 1)}},
                       {"cause", {std::string(cause)}},
                       {"added", list(changes.added)},
                       {"changed", list(changes.changed)},
                       {"removed", list(changes.removed)}};
    for (const auto &[name, step] : {std::pair{"undo", undo}, {"redo", redo}})
        if (step)
            event.emplace(name, json::Value{json::Object{{"command", {step->type}}, {"name", {step->name}}}});
    if (std::string_view(cause) == "command") {
        for (auto &text : assembly::notices(before, after))
            notices.push_back(std::move(text));
        json::Array texts;
        for (auto &text : notices)
            texts.push_back({std::move(text)});
        if (!texts.empty())
            event.emplace("notices", json::Value{std::move(texts)});
    }
    events_.push_back({std::move(event)});
}

} // namespace core
