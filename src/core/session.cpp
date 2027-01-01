#include "core/session.h"

#include "core/attach/attachment.h"
#include "core/electronics/linked_paths.h"
#include "core/naming/scheme.h"
#include "core/title.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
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

/** A model in the journal. */
json::Value whole(const Model &model) {
    json::Object result{{"units", {std::string(name_of(model.units))}},
                        {"projectType", {model.type}},
                        {"basedOn", {model.based_on}},
                        {"toolSets", write_tool_sets(model)},
                        {"document", to_json(model)}};
    json::Object library; // the copies of library parts, which the file keeps beside the document (R-LIB-001 C6)
    for (const auto &[id, text] : model.library)
        library.emplace(id, json::Value{*text});
    if (!library.empty())
        result.emplace("library", json::Value{std::move(library)});
    return {std::move(result)};
}

/** A text member; empty when it is missing. */
std::string text(const json::Value &value, const char *name) {
    const auto *member = value.member(name);
    return member && member->as<std::string>() ? *member->as<std::string>() : "";
}

/** Reads what whole() gave. */
std::optional<Model> read_whole(const json::Value *value) {
    const auto *units = value ? value->member("units") : nullptr, *document = value ? value->member("document") : nullptr;
    if (!units || !units->as<std::string>() || !document)
        return {};
    auto model = from_json(*document);
    if (!std::holds_alternative<Model>(model))
        return {};
    // A journal from before there were project types has `mm` and no type.
    auto &result = std::get<Model>(model);
    result.units = units_named(*units->as<std::string>()).value_or(Units::mm);
    if (const auto type = text(*value, "projectType"), base = text(*value, "basedOn"); !type.empty() && !base.empty()) {
        result.type = type;
        result.based_on = base;
    }
    result.tool_sets = read_tool_sets(value->member("toolSets"));
    if (const auto *library = value->member("library"); library && library->as<json::Object>())
        for (const auto &[id, text] : *library->as<json::Object>())
            if (const auto *copy = text.as<std::string>())
                result.library.emplace(id, std::make_shared<const std::string>(*copy));
    return std::move(result);
}

/** A number member; -1 when it is missing. */
double number(const json::Value &value, const char *name) {
    const auto *member = value.member(name);
    return member && member->as<double>() ? *member->as<double>() : -1;
}

/** What each line says about the names in it: by which rules they were made. */
std::pair<const std::string, json::Value> names_by() {
    return {"naming", {static_cast<double>(naming::current_scheme().version())}};
}

/** A line whose names follow the rules of this HackCAD. */
json::Value with_new_names(json::Value line) {
    naming::upgrade_names(line, naming::scheme_in(line.member("naming")));
    return line;
}

/** The model of a project, which says what its sketches do not find. */
Model with_marks(Model model) {
    attach::mark_lost(model);
    return model;
}

} // namespace

Session::Session(Project project, std::string path, Recovery recovery, const Registry &commands)
    : document_(with_marks(std::move(project.model)), commands), extras_(std::move(project.extras)),
      name_(std::move(project.name)), path_(std::move(path)),
      saved_(document_.snapshot()), recovery_(std::move(recovery)) {}

Session::~Session() {
    finish_copy();
    if (keeper_)
        keeper_->clear();
}

std::variant<std::unique_ptr<Session>, Refusal, NewerFile> Session::open(const std::string &path, const Opening &how,
                                                                         const Recovery &recovery) {
    const auto bytes = disk::read(path);
    const auto *text = std::get_if<std::string>(&bytes);
    auto project = text ? open_bytes(*text, path, how) : core::open(path, how); // which says why not
    if (auto *refusal = std::get_if<Refusal>(&project))
        return std::move(*refusal);
    if (auto *newer = std::get_if<NewerFile>(&project))
        return std::move(*newer);
    // Absolute, because after a crash HackCAD may be started in another folder.
    std::error_code error;
    const auto absolute = std::filesystem::absolute(disk::native(path), error);
    auto &found = std::get<Project>(project);
    found.model = electronics::with_whole_paths(std::move(found.model), path);
    auto result = std::make_unique<Session>(std::move(found), error ? path : disk::utf8(absolute),
                                            recovery);
    if (text)
        result->file_ = {text->size(), zip::crc32(*text)};
    return result;
}

std::variant<std::uint64_t, Refusal> Session::execute(std::string_view command) {
    auto result = document_.execute(command);
    if (std::holds_alternative<std::uint64_t>(result) && !recovery_.folder.empty())
        note({{"command", *json::parse(command)}});
    return result;
}

/** Undo or redo. The journal says what the document becomes when a replay might not have that step. */
bool Session::step(bool back) {
    const auto next = document_.next_step(back);
    if (!next)
        return false;
    back ? document_.undo() : document_.redo();
    if (recovery_.folder.empty())
        return true;
    json::Object line{{back ? "undo" : "redo", {json::Object{{"command", {next->type}}, {"name", {next->name}}}}}};
    if (next->made <= basis_)
        line.emplace("to", whole(*next->target));
    note(std::move(line));
    return true;
}

/** Writes a change into the journal, with the time. */
void Session::note(json::Object line) {
    const auto now = recovery_.clock();
    if (!first_change_)
        first_change_ = now;
    if (!keeper_)
        keeper_ = std::make_unique<Keeper>(recovery_, first_line());
    line.emplace("time", json::Value{static_cast<double>(now)});
    line.insert(names_by());
    keeper_->add({std::move(line)});
}

/** What a journal begins with: the file that its changes are to be made to, or the new project itself. */
json::Value Session::first_line() const {
    json::Object line{{"appVersion", {version()}}, names_by(), {"path", {path_}}, {"name", {name_}}};
    if (file_)
        line.emplace("file", json::Value{json::Object{{"size", {static_cast<double>(file_->first)}},
                                                      {"crc32", {static_cast<double>(file_->second)}}}});
    else if (saved_)
        line.emplace("new", whole(*saved_));
    return {std::move(line)};
}

std::optional<Refusal> Session::save(const std::string &path) {
    const auto model = document_.snapshot();
    const auto bytes = pack(electronics::with_near_paths(*model, path), extras_.get());
    if (auto refusal = core::save(bytes, path, *recovery_.disk))
        return refusal;
    finish_copy();
    if (keeper_)
        keeper_->clear();
    keeper_.reset();
    std::error_code error;
    const auto absolute = std::filesystem::absolute(disk::native(path), error);
    path_ = error ? path : disk::utf8(absolute);
    file_ = {bytes.size(), zip::crc32(bytes)};
    saved_ = model;
    basis_ = document_.revision();
    first_change_.reset();
    copied_.reset();
    copy_problem_.clear();
    return {};
}

void Session::tick() {
    if (copying_ && copying_->done)
        settle_copy();
    if (keeper_)
        keeper_->retry();
    if (copying_ || !keeper_ || !first_change_)
        return;
    const auto now = recovery_.clock();
    first_change_ = std::min(*first_change_, now); // somebody may have set the clock back
    if (now - *first_change_ < recovery_.interval || document_.snapshot() == saved_)
        return;

    copying_ = std::make_unique<Copying>();
    copying_->time = now;
    copying_->thread = std::thread([&copying = *copying_, &keeper = std::as_const(*keeper_), model = document_.snapshot(),
                                    extras = extras_, count = keeper_->count()] {
        try {
            copying.refusal = keeper.write_copy(pack(*model, extras.get()), count);
        } catch (const std::exception &problem) {
            copying.refusal = Refusal{problem.what()};
        }
        copying.done = true;
    });
    basis_ = document_.revision();
    first_change_.reset();
}

void Session::finish_copy() {
    if (copying_)
        settle_copy();
}

/** Ends the thread and keeps what it found. After a failure the next copy is due when the interval has passed again. */
void Session::settle_copy() {
    copying_->thread.join();
    if (copying_->refusal) {
        copy_problem_ = copying_->refusal->reason;
        if (!first_change_)
            first_change_ = copying_->time;
    } else {
        copied_ = copying_->time;
        copy_problem_.clear();
    }
    copying_.reset();
}

std::string Session::name() const { return path_.empty() ? name_ : project_name(path_); }

SaveState Session::state() const {
    const auto &journal = keeper_ ? keeper_->problem() : std::string();
    return {document_.snapshot() != saved_, copied_, journal.empty() ? copy_problem_ : journal};
}

bool Session::use(const Recovery &recovery) {
    if (document_.revision() || keeper_)
        return false;
    recovery_ = recovery;
    return true;
}

/** Does again what a line of the journal says; false when that is not possible. */
bool Session::replay(const json::Value &line) {
    if (const auto *command = line.member("command"))
        return std::holds_alternative<std::uint64_t>(document_.execute(json::write(*command)));
    if (line.member("state")) {
        auto model = read_whole(line.member("state"));
        if (!model)
            return false;
        document_ = Document(std::move(*model));
        document_.silence();
        return true;
    }
    const bool back = line.member("undo");
    const auto *step = line.member(back ? "undo" : "redo");
    if (!step)
        return false;
    if (!line.member("to"))
        return back ? document_.undo() : document_.redo();
    auto target = read_whole(line.member("to"));
    if (!target)
        return false;
    document_.move_to(back, {text(*step, "command"), text(*step, "name"),
                             std::make_shared<const Model>(std::move(*target)), 0});
    return true;
}

/** Replays the lines from a place to the first that is not possible, and returns how many the document then has. */
std::size_t Session::replay_all(const std::vector<Keeper::Line> &lines, std::size_t from) {
    document_.silence();
    while (from < lines.size() && replay(with_new_names(lines[from].value)))
        ++from;
    document_.reopen();
    return from;
}

std::variant<Session::Restored, Refusal> Session::restore(const std::string &id, const Recovery &recovery) {
    auto keeper = Keeper::adopt(recovery, id);
    if (!keeper)
        return Refusal{"The recovery data is gone, or the project is open in another HackCAD."};
    const auto first = with_new_names(keeper->first());
    const auto path = text(first, "path");
    const auto lines = keeper->changes();
    Opening how;
    how.even_if_newer = true; // the member agreed when the project was opened
    Restored result;
    std::size_t reached = 0;

    // From the beginning, which brings back the whole undo list.
    if (const auto *file = first.member("file")) {
        const auto bytes = disk::read(path);
        const auto *text = std::get_if<std::string>(&bytes);
        if (text && static_cast<double>(text->size()) == number(*file, "size") &&
            zip::crc32(*text) == number(*file, "crc32")) {
            auto project = open_bytes(*text, path, how);
            if (auto *found = std::get_if<Project>(&project)) {
                found->model = electronics::with_whole_paths(std::move(found->model), path);
                result.session = std::make_unique<Session>(std::move(*found), path, recovery);
                result.session->file_ = {text->size(), zip::crc32(*text)};
            }
        }
    } else if (auto model = read_whole(first.member("new"))) {
        result.session = std::make_unique<Session>(Project{std::move(*model), {}, text(first, "name")}, path, recovery);
    }
    if (result.session)
        reached = result.session->replay_all(lines, 0);

    // From the newest copy, when the file is not what it was or the journal is damaged before the copy.
    const auto copy = keeper->copy();
    if (copy && (!result.session || reached < std::max(lines.size(), copy->second))) {
        auto project = core::open(copy->first, how);
        if (std::holds_alternative<Project>(project)) {
            auto &found = std::get<Project>(project);
            found.name = text(first, "name");
            auto session = std::make_unique<Session>(std::move(found), path, recovery);
            session->saved_.reset();
            const auto further = session->replay_all(lines, copy->second);
            if (!result.session || further > reached) {
                result.session = std::move(session);
                reached = further;
            }
        }
    }
    if (!result.session)
        return Refusal{"The project file is not there any more or was changed, and there was no recovery copy yet."};

    const auto kept = std::min(reached, lines.size());
    result.left_out = lines.size() - kept;
    if (result.left_out)
        if (const auto refusal = keeper->cut(kept))
            return Refusal{"The recovery data can't be changed: " + refusal->reason + "."};
    const auto &last = kept ? lines[kept - 1].value : first;
    result.last_change = static_cast<std::int64_t>(std::clamp(number(last, "time"), 0.0, 1e15));
    auto &session = *result.session;
    if (reached > lines.size()) { // the copy has changes that could not be written into the journal
        keeper->add({json::Object{{"state", whole(*session.document_.snapshot())}, {"time", {number(last, "time")}}, names_by()}});
        keeper->drop_copies_after(keeper->count());
    }
    session.basis_ = session.document_.revision();
    session.keeper_ = std::move(keeper);
    session.first_change_ = recovery.clock();
    return result;
}

} // namespace core
