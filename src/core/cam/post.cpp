#include "core/cam/post.h"

#include "core/cam/gcode_reader.h"
#include "core/cam/gcode_writer.h"
#include "core/cam/height_spot.h"
#include "core/cam/made.h"
#include "core/cam/milled_board.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

/** The setups of a job as they are called in file names, no two alike. */
std::vector<std::string> setup_slugs(const Program &program) {
    std::vector<std::string> result;
    for (std::size_t i = 0; i < program.setups.size(); ++i) {
        const auto &name = program.setups[i].name;
        const bool letter = name.size() == 1 && name[0] >= 'A' && name[0] <= 'Z';
        auto one = letter ? name : file_slug(name);
        const auto is_taken = [&](const std::string &wanted) { return std::ranges::any_of(result, [&](const std::string &other) { return same_name(other, wanted); }); };
        const auto first = one;
        for (std::size_t number = i + 1; is_taken(one); ++number)
            one = first + "-" + std::to_string(number);
        result.push_back(one);
    }
    return result;
}

/** Collects what goes into the answer once nothing stands in the way. */
class Writing {
  public:
    Writing(const Model &model, const Job &job, Course course, const Wish &wish) : model_(model), job_(job), course_(std::move(course)), wish_(wish), parts_(parts_of(course_)) {}

    void files(Posting &result, const std::function<void(std::string &)> &damage) const {
        auto stem = file_slug(wish_.written.project);
        if (model_.jobs.size() > 1)
            stem += "-" + file_slug(job_.name);
        result.stem = stem.size();
        const auto names = setup_slugs(course_.program);
        for (std::size_t i = 0; i < parts_.size(); ++i) {
            const auto &part = parts_[i];
            PostFile file{.name = stem + "_" + names[part.setup], .text = {}, .heading = heading_of(course_, job_, parts_, i, wish_.written), .setup = course_.program.setups[part.setup].id, .number = part.number};
            if (course_.machine.file_mode == "bit")
                file.name += (part.number < 10 ? "_0" : "_") + std::to_string(part.number);
            // trace: R-CAM-027.C6
            file.name += (course_.dry_run ? "-DRYRUN." : ".") + course_.machine.dialect.extension;
            file.bits = fitted(part);
            file.seconds = course_.steps[part.last - 1].end - (part.first ? course_.steps[part.first - 1].end : 0);
            file.text = write_gcode(course_, part, file.heading);
            if (damage)
                damage(file.text);
            // trace: R-CAM-024.C18, R-CAM-024.C19
            if (const auto fault = read_back(course_, part, file.text))
                result.reasons.push_back({.code = "read_back", .text = "The file that was written does not do what the simulation showed (" + file.name + ", line " + std::to_string(fault->line) + ": " + fault->text + "), so there is none. This is a mistake in HackCAD: please report it.", .setup = file.setup});
            result.files.push_back(std::move(file));
        }
    }

    // trace: R-CAM-028.C2
    Clearance room(std::size_t setup) const {
        const auto &program = course_.program;
        const auto &one = program.setups[setup];
        const double raise = raise_of(course_, setup);
        Clearance room{.setup = one.id, .up = safe_height(program, setup) + raise, .down = -std::min({0.0, blank_bottom(program, setup), lowest_in(course_, setup) + raise}), .raised = raise};
        const auto hold = [&](double x, double y, double beside) {
            room.right = std::max(room.right, x + beside);
            room.left = std::max(room.left, beside - x);
            room.back = std::max(room.back, y + beside);
            room.front = std::max(room.front, beside - y);
        };
        for (const auto &corner : {program.blank.low, program.blank.high}) {
            const auto at = one.frame.in_machine(corner);
            hold(at.x, at.y, 0);
        }
        for (const auto &step : course_.steps) {
            if (step.setup != setup)
                continue;
            const double radius = course_.operation(step).bit.width() / 2;
            hold(step.move.to.x, step.move.to.y, radius);
            // All of the circle, for an arc may go farther than its ends.
            if (step.move.sweep != 0)
                hold(step.move.centre.x, step.move.centre.y, cutting::apart(step.move.to, step.move.centre) + radius);
        }
        return room;
    }

    std::vector<std::string> notes(const Proof &proof) const {
        std::vector<std::string> result = not_checked();
        if (auto uncut = uncut_reliefs(model_, job_.body); !uncut.empty())
            result.push_back(std::move(uncut));
        const bool changes = std::ranges::any_of(parts_, [&](const FilePart &part) { return bits_in(course_, part).size() > 1; });
        // Grbl moves nothing by hand while a file is held: https://github.com/gnea/grbl/blob/master/grbl/system.c (checked 2026-12-31).
        if (changes && !measures_bits(course_.machine))
            result.emplace_back("The file stops for every bit, and Z has to be set again at that stop. Not every program that sends files lets you do that. Try it in the dry run. If it does not work, do not cut with this file: the profile of the machine then has to say one file for each bit.");
        heights(result);
        if (course_.by_hand() && !course_.dry_run)
            result.emplace_back("The file stops where the spindle has to be switched on or off, and says so. Nobody but you can see whether it runs.");
        for (const auto &setup : job_.setups)
            for (const auto &operation : setup.operations)
                if (!operation.on)
                    result.push_back(operation.name + " in setup " + setup.name + " is switched off and is in no file.");
        if (board_copper(model_, job_.body))
            of_board(result);
        std::set<std::string> told;
        for (const auto &one : proof.unknown)
            if (told.insert(one.text).second)
                result.push_back(one.text);
        return result;
    }

  private:
    // trace: R-CAM-037.C21, R-CAM-037.C26
    /** Of each setup that follows its heights: between which they lie, and where Z has to be set. */
    void heights(std::vector<std::string> &result) const {
        bool any = false;
        for (const auto &part : parts_) {
            const auto *surface = followed_in(course_, part.first, part.last);
            if (!surface)
                continue;
            const auto &name = course_.program.setups[part.setup].name;
            result.push_back("The isolation of setup " + name + " follows the measured heights. " + span_text(*surface, course_.machine.units == "in"));
            result.push_back(same_spot_text(job_, name, measures_bits(course_.machine), model_.units));
            any = true;
        }
        if (any)
            result.push_back(spot_gone_text());
    }

    // trace: R-CAM-036.C7, R-CAM-038.C4, R-CAM-038.C13, R-CAM-036.C14
    /** What changed in the job of a board, and what its paths leave undone. */
    void of_board(std::vector<std::string> &result) const {
        result.insert(result.end(), job_.board_changes.begin(), job_.board_changes.end());
        for (const auto &setup : course_.program.setups)
            for (const auto &operation : setup.operations)
                for (const auto &one : operation.path.warnings)
                    result.push_back(operation.name + ": " + one);
    }

    std::vector<FittedBit> fitted(const FilePart &part) const {
        std::vector<FittedBit> result;
        for (std::size_t i = part.first; i < part.last; ++i) {
            const auto &operation = course_.operation(course_.steps[i]);
            if (i > part.first && same_bit(course_, course_.steps[i], course_.steps[i - 1]))
                continue;
            result.push_back({.number = operation.tool, .name = operation.bit.name, .drawer = operation.bit.drawer, .speed = operation.path.numbers.speed, .out = operation.bit.mm(operation.bit.reach)});
        }
        return result;
    }

    const Model &model_;
    const Job &job_;
    Course course_;
    const Wish &wish_;
    std::vector<FilePart> parts_;
};

json::Value text(std::string value) { return {std::move(value)}; }
json::Value number(double value) { return {value}; }

json::Value to_json(const Reason &reason) {
    json::Object result{{"code", text(reason.code)}, {"text", text(reason.text)}, {"setup", text(reason.setup)}, {"operation", text(reason.operation)}, {"value", text(reason.value)}};
    if (reason.moment)
        result.emplace("moment", number(*reason.moment));
    return {std::move(result)};
}

json::Value to_json(const PostFile &file, Units units) {
    json::Array heading, bits;
    for (const auto &line : file.heading)
        heading.push_back(text(line));
    for (const auto &bit : file.bits)
        bits.push_back({json::Object{{"number", number(bit.number)}, {"name", text(bit.name)}, {"drawer", text(bit.drawer)}, {"speed", number(std::round(bit.speed))}, {"out", text(stock::length_text(bit.out, units))}}});
    return {json::Object{{"name", text(file.name)}, {"setup", text(file.setup)}, {"number", number(file.number)}, {"heading", {std::move(heading)}}, {"bits", {std::move(bits)}}, {"seconds", number(file.seconds)}, {"time", text(time_text(file.seconds))}}};
}

json::Value to_json(const Clearance &room, Units units) {
    const auto shown = [&](double value) { return text(stock::length_text(value, units)); };
    return {json::Object{{"setup", text(room.setup)}, {"right", shown(room.right)}, {"left", shown(room.left)}, {"back", shown(room.back)}, {"front", shown(room.front)}, {"up", shown(room.up)}, {"down", shown(room.down)}, {"raised", shown(room.raised)}}};
}

} // namespace

Posting post(const Model &model, const Job &job, const std::vector<Machine> &machines, Proof *proof, const Wish &wish, const Stop &stop, const std::function<void(std::string &)> &damage) {
    Posting result{.dry_run = wish.dry_run};
    const auto *machine = find(machines, job.machine.id);
    const auto planning = program_of(model, job, machine, paths(), stop);
    if (planning.stopped || stop())
        return {.dry_run = wish.dry_run, .stopped = true};
    const auto steps = planning.program ? steps_of(*planning.program) : std::vector<Step>{};
    result.reasons = reasons_against({.model = model, .job = job, .machine = machine, .planning = planning, .steps = steps, .dry_run = wish.dry_run}, proof, stop);
    if (stop())
        return {.dry_run = wish.dry_run, .stopped = true};
    if (machine) {
        result.by_hand = machine->control != "gcode";
        result.measures = measures_bits(*machine);
        result.untested = untested(*machine).value_or(std::string());
    }
    if (result.reasons.empty() && (!proof || !machine || steps.empty()))
        result.reasons.push_back({.code = "operation", .text = "This job has nothing to cut. Add an operation first."});
    if (!result.reasons.empty())
        return result;
    const Writing writing(model, job, {.program = *planning.program, .steps = steps, .machine = *machine, .dry_run = wish.dry_run, .name = plain(wish.written.project), .same_spot = spot_again_text(job)}, wish);
    writing.files(result, damage);
    if (!result.reasons.empty()) {
        result.files.clear();
        return result;
    }
    for (std::size_t i = 0; i < planning.program->setups.size(); ++i)
        result.room.push_back(writing.room(i));
    result.notes = writing.notes(*proof);
    return result;
}

json::Value to_json(const Posting &posting, Units units) {
    json::Array reasons, files, room, notes;
    for (const auto &one : posting.reasons)
        reasons.push_back(to_json(one));
    for (const auto &one : posting.files)
        files.push_back(to_json(one, units));
    for (const auto &one : posting.room)
        room.push_back(to_json(one, units));
    for (const auto &one : posting.notes)
        notes.push_back(text(one));
    json::Object result{{"state", text(posting.stopped ? "stopped" : posting.reasons.empty() ? "ready" : "blocked")},
                         {"dryRun", {posting.dry_run}},
                         {"byHand", {posting.by_hand}},
                         {"measures", {posting.measures}},
                         {"reasons", {std::move(reasons)}},
                         {"files", {std::move(files)}},
                         {"room", {std::move(room)}},
                         {"notes", {std::move(notes)}}};
    if (!posting.untested.empty())
        result.emplace("untested", text(posting.untested));
    return {std::move(result)};
}

} // namespace core::cam
