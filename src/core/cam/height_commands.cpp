#include "core/cam/height_commands.h"

#include "core/cam/height_map.h"
#include "core/cam/job.h"
#include "core/cam/machine.h"
#include "core/drawing/change_sheet.h"
#include "core/eval/model_steps.h"
#include "core/json_fields.h"
#include "core/project_commands.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {
namespace {

using Outcome = std::variant<Applied, Refusal>;
using drawing::field_in;
using drawing::text_in;

constexpr double INCH = 25.4;

/** Runs `change(job, setup)` for the setup that is named, which gives a reason when it refuses. */
template <typename Change> Outcome with_heights(const Model &before, const json::Value &args, Change change) {
    const auto id = text_in(args, "setup");
    for (std::size_t i = 0; i < before.jobs.size(); ++i) {
        Job job = *before.jobs[i];
        const auto setup = std::ranges::find(job.setups, id, &Setup::id);
        if (setup == job.setups.end())
            continue;
        if (std::string refused = change(job, *setup); !refused.empty())
            return Refusal{std::move(refused)};
        if (job == *before.jobs[i])
            return Refusal{"That is how it is already."};
        Applied result{before, "Height map " + setup->name};
        result.model.jobs[i] = std::make_shared<const Job>(std::move(job));
        return result;
    }
    return project_commands::unknown("setup", id);
}

bool is_count(int value) { return value >= FEWEST_POINTS && value <= MOST_POINTS; }

// trace: R-CAM-037.C1, R-CAM-037.C11
Outcome change_height_map(const Model &before, const json::Value &args) {
    return with_heights(before, args, [&](Job &, Setup &setup) -> std::string {
        auto &map = setup.height_map;
        map.on = field_in<bool>(args, "on").value_or(map.on);
        const auto count = [&](const char *name, int now) { return static_cast<int>(std::lround(field_in<double>(args, name).value_or(now))); };
        const int columns = count("columns", map.columns), rows = count("rows", map.rows);
        if (!is_count(columns) || !is_count(rows))
            return "A height map has 2 to 20 columns and 2 to 20 rows.";
        const bool other = columns != map.columns || rows != map.rows;
        map.columns = columns;
        map.rows = rows;
        if (field_in<bool>(args, "clear").value_or(false))
            map.clear();
        else if (other && !map.heights.empty())
            map.clear("The grid was changed after the heights were measured, so they do not count any more. Measure the points again.");
        return {};
    });
}

/** What the heights are for, as the member saw it in the view: the area, the place of the blank and the machine. */
struct Seen {
    cutting::Box area;
    std::string place;
    Machine machine;
};

std::variant<Seen, std::string> seen_in(const json::Value &args, const Job &job) {
    const auto machines = machines_in(args);
    const auto *machine = find(machines, job.machine.id);
    if (!machine)
        return "Choose a machine for the job first. The heights count for that machine only.";
    if (machine->units != "mm" && machine->units != "in")
        return "Nobody has said whether " + machine->name + " works in mm or inches. Finish its setup first.";
    const auto box = eval::model_steps::numbers_of(args.member("area"), 4);
    if (box.size() != 4 || !std::ranges::all_of(box, [](double one) { return std::isfinite(one); }) || box[2] - box[0] < SMALLEST_GRID - 1e-6 || box[3] - box[1] < SMALLEST_GRID - 1e-6)
        return "There is no area to measure. Add an isolation cut that can be worked out first.";
    return Seen{.area = {{box[0], box[1]}, {box[2], box[3]}}, .place = text_in(args, "place"), .machine = *machine};
}

json::Object key_of(const Job &job, const Setup &setup, const Seen &seen) {
    auto key = stamp_of(job, setup);
    key.insert_or_assign("place", json::Value{seen.place});
    key.insert_or_assign("reading", json::Value{reading_key(seen.machine)});
    key.merge(reading_stamp(seen.machine));
    return key;
}

bool same_area(const cutting::Box &a, const cutting::Box &b) { return cutting::apart(a.low, b.low) < 1e-6 && cutting::apart(a.high, b.high) < 1e-6; }

// trace: R-CAM-037.C22
/** Notes that somebody looked again at what was asked; only what is asked now can be answered. */
std::string answer(HeightMap &map, const std::string &question, Units units) {
    for (const auto &one : open_questions(map))
        if (question_text(map, one, units) == question) {
            confirm(map, one);
            return {};
        }
    if (std::ranges::any_of(questions_of(map), [&](const Question &one) { return question_text(map, one, units) == question; }))
        return "This was confirmed already. It does not have to be confirmed again.";
    return "This question is not open any more, because the heights or the units of the project were changed. Look at them again.";
}

// trace: R-CAM-037.C28
/** Why what was sent does not belong to the points as they are now: their numbers stand for other places in another grid. */
std::string other_grid(const json::Value &args, const HeightMap &map) {
    if (field_in<double>(args, "columns") == map.columns && field_in<double>(args, "rows") == map.rows)
        return {};
    const auto now = "The grid has " + std::to_string(map.columns) + " columns and " + std::to_string(map.rows) + " rows now, so ";
    const auto *points = args.member("points");
    const auto *all = points ? points->as<json::Array>() : nullptr;
    if (!all || all->empty())
        return now + "this was meant for other points. Nothing was taken. Look at the points as they are now.";
    return now + "point " + std::to_string(std::lround(field_in<double>(all->front(), "point").value_or(0))) + " is at another place. Nothing was taken. Measure it at its new place.";
}

bool is_in_inches(const json::Value &args) { return field_in<bool>(args, "inches").value_or(false); }
/** What is wrong with a reading is said in its own unit, not in the one of the project. */
Units units_of(const json::Value &args) { return is_in_inches(args) ? Units::inch_decimals : Units::mm; }

/** Changes heights with what the member saw when they were measured. */
template <typename Change> Outcome with_measured(const Model &before, const json::Value &args, const Change &change) {
    return with_heights(before, args, [&](Job &job, Setup &setup) -> std::string {
        auto read = seen_in(args, job);
        if (auto *fault = std::get_if<std::string>(&read))
            return std::move(*fault);
        if (auto fault = other_grid(args, setup.height_map); !fault.empty())
            return fault;
        return change(job, setup, std::get<Seen>(read));
    });
}

// trace: R-CAM-037.C6, R-CAM-037.C7
Outcome set_heights(const Model &before, const json::Value &args) {
    return with_measured(before, args, [&](const Job &job, Setup &setup, const Seen &seen) -> std::string {
        auto &map = setup.height_map;
        auto key = key_of(job, setup, seen);
        if (map.heights.empty()) {
            map.heights.assign(map.size(), std::nullopt);
            map.area = seen.area;
            map.measured_for = std::move(key);
            map.unknown.clear(); // they would make the new heights unreadable
        } else if (!same_area(map.area, seen.area) || json::write(json::Value{map.measured_for}) != json::write(json::Value{std::move(key)})) {
            return "The other points were measured for another place of the blank or other settings of the machine. Clear the heights and measure all points again.";
        }
        const double factor = is_in_inches(args) ? INCH : 1;
        map.inches.resize(map.size());
        const auto *points = args.member("points")->as<json::Array>();
        for (const auto &one : *points) {
            const auto number = field_in<double>(one, "point").value_or(0);
            if (!(number >= 1 && number <= static_cast<double>(map.size())))
                return "There is no point with this number in the grid.";
            const auto at = static_cast<std::size_t>(std::lround(number)) - 1;
            const auto z = field_in<double>(one, "z");
            if (!z) {
                if (map.heights[at])
                    map.forget_confirmed();
                map.heights[at].reset();
                map.inches[at].reset();
                continue;
            }
            const double height = height_of(*z * factor, seen.machine);
            if (auto fault = height_fault(at, height, units_of(args)); !fault.empty())
                return fault;
            if (map.heights[at] && std::abs(*map.heights[at] - height) < 1e-9 && map.inches[at].has_value() == is_in_inches(args))
                continue; // the same number again, back from the unit of the machine
            map.heights[at] = height;
            map.inches[at] = is_in_inches(args) ? z : std::nullopt;
            map.forget_confirmed();
        }
        if (std::ranges::none_of(map.inches, [](const auto &one) { return one.has_value(); }))
            map.inches.clear();
        if (const auto question = field_in<std::string>(args, "confirm"))
            if (auto fault = answer(map, *question, before.units); !fault.empty())
                return fault;
        map.dropped.clear();
        if (map.count() == 0)
            map.clear();
        return {};
    });
}

/** Another side of the job with exactly these heights: then somebody took its file. An even blank gives the same zeros on both. */
const Setup *with_same(const Job &job, const Setup &setup, const std::vector<double> &heights) {
    if (std::ranges::all_of(heights, [&](double one) { return one == heights.front(); }))
        return nullptr;
    for (const auto &other : job.setups)
        if (other.id != setup.id && std::ranges::equal(other.height_map.heights, heights, [](const std::optional<double> &a, double b) { return a && std::abs(*a - b) < 1e-9; }))
            return &other;
    return nullptr;
}

// trace: R-CAM-037.C6, R-CAM-037.C7
Outcome load_heights(const Model &before, const json::Value &args) {
    return with_measured(before, args, [&](const Job &job, Setup &setup, const Seen &seen) -> std::string {
        auto &map = setup.height_map;
        auto loaded = heights_in(text_in(args, "text"), seen.area, map.columns, map.rows, seen.machine, is_in_inches(args), units_of(args));
        if (auto *fault = std::get_if<std::string>(&loaded))
            return std::move(*fault);
        const auto &heights = std::get<std::vector<double>>(loaded);
        if (const auto *other = with_same(job, setup, heights))
            return "These are the heights of setup " + other->name + ". The blank lies the other way round now, so setup " + setup.name + " has to be measured by itself.";
        map.area = seen.area;
        map.heights.assign(heights.begin(), heights.end());
        map.measured_for = key_of(job, setup, seen);
        map.inches.clear();
        if (is_in_inches(args))
            for (const double one : heights)
                map.inches.emplace_back(reading_of(one, seen.machine) / INCH);
        map.forget_confirmed();
        map.unknown.clear();
        map.dropped.clear();
        return {};
    });
}

} // namespace

std::vector<Command> height_commands() { return {{"change_height_map", &change_height_map}, {"set_heights", &set_heights}, {"load_heights", &load_heights}}; }

} // namespace core::cam
