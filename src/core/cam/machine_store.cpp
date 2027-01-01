#include "core/cam/machine_store.h"

#include "core/cam/air_cut.h"
#include "core/cam/held_back.h"
#include "core/cam/machine_setup.h"
#include "core/disk.h"
#include "core/json_fields.h"
#include "core/library/space_layer.h"
#include "core/profiles.h"
#include "core/schema.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {
namespace {

using json_fields::text_of;
namespace fs = std::filesystem;

constexpr const char *FOLDER = "machines", *EARLIER = "machines-earlier";

json::Value text(std::string value) { return {std::move(value)}; }

std::string id_in(const ProfileFile &file) {
    const auto read = json_of(file);
    const auto *value = std::get_if<json::Value>(&read);
    return value ? text_of(*value, "id") : std::string();
}

/** The file of a machine in a folder. */
struct Place {
    std::string name;
    std::optional<Machine> there = {}; ///< The machine in it.
    bool taken = false;                ///< Something else is in it, or something that cannot be read.
};

Place place_of(const std::vector<ProfileFile> &files, const std::string &id) {
    const auto usual = id_of_name(id, "machine") + ".json";
    for (const auto &file : files)
        if (id_in(file) == id) {
            const auto read = json_of(file);
            return {.name = file.name, .there = machine_of(std::get<json::Value>(read))};
        }
    return {.name = usual, .taken = std::ranges::any_of(files, [&](const auto &file) { return file.name == usual; })};
}

std::optional<Refusal> write_machine(const std::string &root, const char *folder, const std::string &name, const Machine &machine) {
    const auto value = file_json(machine);
    if (const auto problem = schema::check(value, *schema::definition("machine_file")))
        return Refusal{"The machine cannot be saved: " + *problem}; // it could not be read again
    const auto place = disk::native(root) / folder;
    std::error_code error;
    fs::create_directories(place, error);
    if (error)
        return Refusal{"The folder for the machines cannot be made: " + disk::reason(error)};
    return disk::replace(disk::utf8(place / disk::native(name)), json::write_lines(value), disk::real());
}

/** One program at a time replaces machines of a space. A service that only copies folders between computers knows nothing of it. */
std::optional<disk::Lock> lock_sharing(const std::string &space) {
    const auto folder = disk::native(space) / EARLIER;
    std::error_code error;
    fs::create_directories(folder, error);
    return error ? std::nullopt : disk::Lock::take(folder / "sharing.lock", true);
}

/** The earlier versions of a machine have its ID, `@` and a number, and a second number when somebody put an old one back by hand. */
std::string earlier_name(const std::string &id) { return id_of_name(id, "machine") + "@"; }

/** The highest version among them; 0 without any. */
int highest_earlier(const std::string &space, const std::string &id) {
    int result = 0;
    const auto begin = earlier_name(id);
    std::error_code error;
    for (fs::directory_iterator at(disk::native(space) / EARLIER, error), end; !error && at != end; at.increment(error))
        if (const auto name = disk::utf8(at->path().filename()); name.starts_with(begin))
            result = std::max(result, std::atoi(name.c_str() + begin.size()));
    return result;
}

// trace: R-CAM-029.C11
/** Keeps the version that is about to be replaced. One that is kept already is never written over by another. */
std::optional<Refusal> keep_earlier(const std::string &space, const Machine &old) {
    const auto name = earlier_name(old.id) + std::to_string(std::max(old.version, 1));
    const auto folder = disk::native(space) / EARLIER;
    for (int copy = 1;; ++copy) {
        const auto file = name + (copy == 1 ? "" : "-" + std::to_string(copy)) + ".json";
        std::error_code error;
        const bool is_there = fs::exists(folder / disk::native(file), error);
        if (error)
            return Refusal{"The earlier versions of the machine cannot be read: " + disk::reason(error)};
        if (!is_there)
            return write_machine(space, EARLIER, file, old);
        const auto read = disk::read(disk::utf8(folder / disk::native(file)));
        if (const auto *text = std::get_if<std::string>(&read); text && *text == json::write_lines(file_json(old)))
            return std::nullopt;
    }
}

/** Four digits: easy to read off the first line of a file and to type. */
std::string new_number(const std::string &last, const std::vector<std::string> &there) {
    std::random_device random;
    std::uniform_int_distribution<int> digits(1000, 9999);
    for (;;) {
        auto number = std::to_string(digits(random));
        if (number != last && std::ranges::none_of(there, [&](const std::string &name) { return name.find(number) != std::string::npos; }))
            return number;
    }
}

Refusal not_readable(const std::string &name) { return {"The file " + name + " in the folder \"machines\" is there already and has another machine or cannot be read. Put it right or take it away first."}; }

} // namespace

// trace: R-CAM-029.C8, R-CAM-029.C10
std::optional<Refusal> keep_machine(const MachineFolders &folders, Machine &machine) {
    if (folders.member.empty())
        return Refusal{"There is no folder for your own machines."};
    if (machine.name.empty())
        machine.name = "New machine"; // a file needs a name, and it can be changed at any time
    const auto files = read_machine_files(folders.member).value_or(std::vector<ProfileFile>{});
    if (machine.id.empty()) {
        const auto all = load_machines(folders.space, folders.member).machines;
        const auto wanted = id_of_name(machine.name, "machine");
        auto id = wanted;
        for (int number = 2; find(all, id) || place_of(files, id).taken || place_of(files, id).there; ++number)
            id = wanted + "-" + std::to_string(number);
        machine.id = id;
    }
    const auto place = place_of(files, machine.id);
    if (place.taken)
        return not_readable(place.name);
    if (place.there)
        machine.dialect = place.there->dialect;
    if (auto refusal = write_machine(folders.member, FOLDER, place.name, machine))
        return refusal;
    machine.owner = MachineOwner::member;
    machine.file = place.name;
    release(folders.member, machine.id);
    return std::nullopt;
}

namespace {

/** The version that follows on one of the space, with its history and what is changed in it. */
int next_version(const std::string &space, const Machine &old, const Machine &now) { return std::max({old.version, now.version, 1, highest_earlier(space, now.id)}) + 1; }

// trace: R-CAM-030.C13
/**
 * Takes the confirmation away from the machine of the space that a member tested, for everybody. Its other values stay: what the test led
 * to is not tested yet itself.
 * @param tested as it was when the test file was written
 * @return why the others are not warned; nothing when they are
 */
std::optional<std::string> warn_space(const MachineFolders &folders, Machine &machine, const Machine &tested, const MachineChange &failure) {
    if (auto refusal = library::refuse_space_folder(folders.space, FOLDER, "Tell the others yourself"))
        return refusal->reason;
    const auto lock = lock_sharing(folders.space);
    if (!lock)
        return "Somebody else is saving a machine at this moment, or that folder cannot be written to.";
    const auto files = read_machine_files(folders.space);
    const auto place = files ? place_of(*files, machine.id) : Place{};
    if (!place.there)
        return "The machine cannot be found in the space library.";
    const auto &old = *place.there;
    if (old.air_cut == "outstanding")
        return std::nullopt; // they are warned already
    if (content_of(old) != machine.shared_as)
        return (old.history.empty() ? std::string("Somebody") : old.history.back().who) + " has changed the machine in the space library since, and this test says nothing of that version.";
    if (air_cut_key(old) != air_cut_key(tested))
        return "The space library has other values than those that you tested.";
    if (auto refusal = keep_earlier(folders.space, old))
        return refusal->reason;
    auto now = old;
    now.version = next_version(folders.space, old, machine);
    now.air_cut = "outstanding";
    now.air_cut_of.clear();
    now.history.push_back(failure);
    now.history.back().version = now.version;
    if (auto refusal = write_machine(folders.space, FOLDER, place.name, now))
        return refusal->reason;
    machine.version = now.version;
    machine.shared_as = content_of(now);
    return std::nullopt;
}

} // namespace

// trace: R-CAM-029.C9, R-CAM-029.C11, R-CAM-029.C12
Shared share_machine(const MachineFolders &folders, Machine &machine, const Sharing &sharing) {
    const auto open = open_values(machine);
    if (!open.empty()) {
        std::string missing;
        for (const auto &one : open)
            missing += (missing.empty() ? "" : ", ") + one.text;
        return {.refusal = Refusal{"Only a ready machine can be saved to the space library. Still open: " + missing + "."}};
    }
    if (sharing.who.empty())
        return {.refusal = Refusal{"The space library needs your name with a machine."}};
    if (auto refusal = library::refuse_space_folder(folders.space, FOLDER, "Keep the machine in your own library"))
        return {.refusal = std::move(refusal)};
    if (machine.id.empty())
        if (auto refusal = keep_machine(folders, machine))
            return {.refusal = std::move(refusal)};
    const auto lock = lock_sharing(folders.space);
    if (!lock)
        return {.refusal = Refusal{"Somebody else is saving a machine in the space library at this moment, or that folder cannot be written to. Nothing was saved: try again in a moment."}};
    const auto files = read_machine_files(folders.space);
    if (!files)
        return {.refusal = Refusal{"The space folder cannot be reached."}};
    const auto place = place_of(*files, machine.id);
    if (place.taken)
        return {.refusal = not_readable(place.name)};
    auto now = machine;
    now.version = 1;
    MachineChange change{.version = 1, .who = sharing.who, .date = sharing.date};
    if (place.there) {
        const auto &old = *place.there;
        const auto content = content_of(old);
        if (content != machine.shared_as && content != sharing.replaces) {
            auto newer = old;
            newer.shared_as = content;
            newer.owner = MachineOwner::space;
            newer.file = place.name;
            return {.newer = std::move(newer)};
        }
        if (auto refusal = keep_earlier(folders.space, old))
            return {.refusal = std::move(refusal)};
        now.version = next_version(folders.space, old, machine);
        now.history = old.history;
        change.version = now.version;
        change.values = differences(old, now);
    }
    now.history.push_back(std::move(change));
    now.shared_as.clear();
    if (auto refusal = write_machine(folders.space, FOLDER, place.name, now))
        return {.refusal = std::move(refusal)};
    // The member's own copy would hide what others change from now on.
    const auto own = read_machine_files(folders.member).value_or(std::vector<ProfileFile>{});
    std::error_code error;
    if (const auto mine = place_of(own, now.id); !folders.member.empty() && mine.there)
        fs::remove(disk::native(folders.member) / FOLDER / disk::native(mine.name), error);
    if (!error) // else an old copy that says it is ready would come back
        release(folders.member, now.id);
    now.owner = MachineOwner::space;
    now.file = place.name;
    now.shared_as = content_of(now);
    machine = std::move(now);
    return {};
}

namespace {

AirReport report_of(const json::Value &value) {
    using json_fields::number_of;
    using json_fields::yes;
    const auto said = [&](const char *name) { return value.member(name) ? std::optional(yes(value, name, false)) : std::nullopt; };
    return {.number = text_of(value, "test"),
            .right_way = {said("x"), said("y"), said("z")},
            .too_far = yes(value, "tooFar", false),
            .round = said("round"),
            .width = number_of(value, "width", 0),
            .depth = number_of(value, "depth", 0),
            .height = number_of(value, "height", 0)};
}

constexpr const char *name_of(AirResult::Outcome outcome) {
    using enum AirResult::Outcome;
    return outcome == confirmed ? "confirmed" : outcome == again ? "again" : outcome == units ? "units" : "refused";
}

json::Value list_of(const std::vector<std::string> &all) {
    json::Array result;
    for (const auto &one : all)
        result.push_back(text(one));
    return {std::move(result)};
}

/** The test files of a machine that are in a folder already. */
std::vector<std::string> tests_in(const std::string &folder, const Machine &machine) {
    std::vector<std::string> result;
    std::error_code error;
    for (fs::directory_iterator at(disk::native(folder), error), end; !error && at != end; at.increment(error))
        if (auto name = disk::utf8(at->path().filename()); name.starts_with(air_cut_stem(machine)))
            result.push_back(std::move(name));
    std::ranges::sort(result);
    return result;
}

/** One step of the wizard: what the answer has beside the machine goes into `more`. */
struct Action {
    const json::Value &request;
    Machine machine;
    json::Object more = {};

    std::string given(const char *name) const { return text_of(request, name); }
    MachineFolders folders() const { return {.member = given("member"), .space = given("space")}; }

    bool refuse(const std::optional<Refusal> &refusal) {
        if (refusal)
            more.insert_or_assign("refusal", text(refusal->reason));
        return refusal.has_value();
    }

    void set() {
        json::Object problems;
        if (const auto *values = request.member("values"); values && values->as<json::Object>()) {
            const auto &all = *values->as<json::Object>();
            // The units come first: a number without one is in those that are chosen at the same time.
            for (const bool units : {true, false})
                for (const auto &[field, value] : all)
                    if ((field == "units") == units && value.as<std::string>())
                        if (auto problem = set_value(machine, field, *value.as<std::string>(), given("date")))
                            problems.emplace(field, text(*std::move(problem)));
        }
        more.emplace("problems", json::Value{std::move(problems)});
    }

    // trace: R-CAM-030.C1
    void test() {
        const auto there = tests_in(given("folder"), machine);
        const auto number = new_number(machine.air_cut_test, there);
        const auto made = air_cut_file(machine, number, given("date"), given("version"));
        if (const auto *reason = std::get_if<std::string>(&made)) {
            refuse(Refusal{*reason});
            return;
        }
        const auto &file = std::get<NamedText>(made);
        const auto saving = save_files(given("folder"), {file}, file.name.rfind('.'), Existing::ask, disk::real());
        if (saving.state != Saving::State::saved) {
            refuse(Refusal{saving.state == Saving::State::exists ? "There is a file " + file.name + " already. Save the test file again." : saving.problem});
            return;
        }
        more.emplace("files", list_of(saving.names));
        if (!there.empty())
            more.emplace("earlier", list_of(there));
        const auto key = air_cut_key(machine);
        if (machine.air_cut == "confirmed" && machine.air_cut_of != key)
            machine.air_cut = "outstanding"; // changed in its file: what was confirmed is another machine
        machine.air_cut_of = key;
        machine.air_cut_test = number;
        // trace: R-CAM-030.C13
        if (!machine.space_failure.empty()) { // from here on it counts what this test shows
            machine.air_cut = "outstanding";
            machine.version = std::max(machine.version, machine.space_failure_version);
            machine.space_failure.clear();
            machine.space_failure_version = 0;
        }
        refuse(keep_machine(folders(), machine));
    }

    void report() {
        const auto tested = machine;
        auto result = report_air_cut(machine, report_of(*request.member("report")));
        const bool is_bad = result.outcome == AirResult::Outcome::again || result.outcome == AirResult::Outcome::units;
        if (is_bad)
            if (auto sentence = warning_of(tested, result.failure); !sentence.empty())
                result.sentences.push_back(std::move(sentence));
        if (result.outcome == AirResult::Outcome::confirmed && !machine.space_failure.empty()) // that file is from before
            result.sentences.push_back("It is still not ready: another member tested this machine, and the test " + machine.space_failure + ". Save a new test file and run that.");
        more.emplace("outcome", text(name_of(result.outcome)));
        more.emplace("sentences", list_of(result.sentences));
        if (result.outcome == AirResult::Outcome::refused)
            return;
        if (!is_bad)
            machine.origins.insert_or_assign("airCut", Origin{.origin = "measured", .source = "Air-cut test" + (given("who").empty() ? "" : " by " + given("who")), .link = {}, .date = given("date")});
        auto refusal = keep_machine(folders(), machine);
        // trace: R-CAM-030.C14
        if (refusal && is_bad) {
            hold_back(folders().member, machine);
            refusal->reason = "The result of the test could not be saved: " + refusal->reason + " HackCAD counts this machine as not ready, but only until HackCAD is closed: after that its old values are back. Do not use the machine before the result is saved.";
        }
        refuse(refusal);
    }

    // trace: R-CAM-030.C13
    /** What a bad test means for the others who use the machine, in a sentence; empty when it is only the member's own. */
    std::string warning_of(const Machine &tested, const std::string &failure) {
        std::optional<std::string> problem;
        if (!machine.shared_as.empty())
            problem = warn_space(folders(), machine, tested, {.who = given("who").empty() ? "a member without a name" : given("who"), .date = given("date"), .values = {{AIR_CUT_TEST, tested.air_cut == "confirmed" ? "confirmed" : "not confirmed", "failed: " + failure}}});
        else if (find(make_machines({}).machines, machine.id))
            problem = "This machine comes with HackCAD, and your result is only in your own library.";
        else
            return {};
        return problem ? "The others are not warned and can still make files for this machine. " + *problem + " Tell them." : "The machine in the space library is not ready any more, and neither is a version of it that a member changed, until a new test confirms it. "
                                                                                                                             "HackCAD shows this to the others when it reads the library the next time. Tell those who have HackCAD open now, who made a new machine from this one, or who have files for it already.";
    }

    void share() {
        const auto shared = share_machine(folders(), machine, {.who = given("who"), .date = given("date"), .replaces = given("replaces")});
        refuse(shared.refusal);
        if (shared.newer)
            more.emplace("newer", to_json(*shared.newer));
    }
};

} // namespace

json::Value set_up_machine(const json::Value &request) {
    const auto action = text_of(request, "action");
    const auto *given = request.member("machine");
    const auto from = given ? machine_of(*given) : generic_machine();
    Action step{.request = request, .machine = action == "copy" ? copy_of(from) : from};
    if (action == "set")
        step.set();
    else if (action == "keep")
        step.refuse(keep_machine(step.folders(), step.machine));
    else if (action == "test")
        step.test();
    else if (action == "report" && request.member("report"))
        step.report();
    else if (action == "share")
        step.share();
    return json_fields::joined(step.more, *setup_json(step.machine).as<json::Object>());
}

} // namespace core::cam
