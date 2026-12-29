#include "core/attach/body.h"
#include "core/cam/cam.h"
#include "core/cam/feeds.h"
#include "core/drawing/change_sheet.h"
#include "core/json_fields.h"
#include "core/naming/stored.h"
#include "core/project_commands.h"

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {
namespace {

using drawing::field_in;
using drawing::text_in;
using project_commands::next_number;
using Outcome = std::variant<Applied, Refusal>;
using Problem = std::optional<Refusal>;

constexpr const char *SAME_ALREADY = "Nothing of this is different.";

/** Changes the job with a place in a copy of the model; one that stays as it was is refused. */
template <typename Change> Outcome with_job_at(const Model &before, std::size_t place, Change change) {
    Applied result{before, before.jobs[place]->name};
    Job job = *before.jobs[place];
    if (Problem refused = change(job, result))
        return *refused;
    sort_out_tools(job);
    if (job == *before.jobs[place])
        return Refusal{SAME_ALREADY};
    result.model.jobs[place] = std::make_shared<const Job>(std::move(job));
    return result;
}

template <typename Change> Outcome with_job(const Model &before, const json::Value &args, Change change) {
    const auto id = text_in(args, "job");
    const auto place = project_commands::place(before.jobs, id);
    return place == before.jobs.size() ? Outcome(project_commands::unknown("job", id)) : with_job_at(before, place, change);
}

std::size_t setup_place(const Job &job, const std::string &id) {
    return static_cast<std::size_t>(std::ranges::find(job.setups, id, &Setup::id) - job.setups.begin());
}

/** Where an operation is: the places of its setup and of itself in it. */
std::optional<std::pair<std::size_t, std::size_t>> operation_place(const Job &job, const std::string &id) {
    for (std::size_t s = 0; s < job.setups.size(); ++s) {
        const auto &operations = job.setups[s].operations;
        if (const auto found = std::ranges::find(operations, id, &Operation::id); found != operations.end())
            return std::pair{s, static_cast<std::size_t>(found - operations.begin())};
    }
    return {};
}

/** Runs `change(job, place of the setup, result)` for the setup that `args.setup` names. */
template <typename Change> Outcome with_setup(const Model &before, const json::Value &args, Change change) {
    const auto id = text_in(args, "setup");
    for (std::size_t i = 0; i < before.jobs.size(); ++i)
        if (const auto place = setup_place(*before.jobs[i], id); place < before.jobs[i]->setups.size())
            return with_job_at(before, i, [&](Job &job, Applied &result) {
                result.name = "Setup " + job.setups[place].name;
                return Problem(change(job, place, result));
            });
    return project_commands::unknown("setup", id);
}

/** Runs `change(job, setup, place in it, result)` for the operation that `args.operation` names. */
template <typename Change> Outcome with_operation(const Model &before, const json::Value &args, Change change) {
    const auto id = text_in(args, "operation");
    for (std::size_t i = 0; i < before.jobs.size(); ++i)
        if (const auto place = operation_place(*before.jobs[i], id))
            return with_job_at(before, i, [&](Job &job, Applied &result) {
                auto &setup = job.setups[place->first];
                result.name = setup.operations[place->second].name;
                return Problem(change(job, setup, place->second, result));
            });
    return project_commands::unknown("operation", id);
}

/** How far the machine moves, as whoever sends the command read it in its profile; what is missing there is not known (R-CAM-002 C7). */
Reach reach_in(const json::Value &args) {
    const auto *travel = args.member("travel");
    return travel ? Reach{.x = field_in<double>(*travel, "x"), .y = field_in<double>(*travel, "y")} : Reach{};
}

/** Refuses a blank that does not hold the part or that the machine cannot reach, and a zero beside it (R-CAM-002 C3 to C5). */
Problem check_blank(const Model &model, const Job &job, const Reach &reach) {
    const auto placed = place(model, job.body, job.blank);
    if (!placed.problem.empty())
        return Refusal{placed.problem};
    if (const auto fit = fit_of(*placed.blank, reach, job.machine.name, model.units); fit.state == Fit::State::large)
        return Refusal{fit.text};
    if (auto problem = zero_problem(*placed.blank, job.zero))
        return Refusal{*std::move(problem)};
    return {};
}

/** The fields of a job that `add_job` and `change_job` share. */
void take_job(Job &job, const json::Value &args) {
    if (auto name = field_in<std::string>(args, "name"))
        job.name = *std::move(name);
    if (const auto *machine = args.member("machine"))
        job.machine = {.id = text_in(*machine, "id"), .name = text_in(*machine, "name")};
    if (auto body = field_in<std::string>(args, "body"))
        job.body = *std::move(body);
    if (const auto *blank = args.member("blank"))
        job.blank = blank_of(*blank);
    if (const auto *zero = args.member("zero"))
        job.zero = zero_of(*zero);
    if (auto material = field_in<std::string>(args, "material"))
        job.material = *std::move(material);
}

Setup new_setup(Model &model, const Job &job) { return {.id = "setup-" + next_number(model, "setup"), .name = setup_name(job.setups.size())}; }

Outcome add_job(const Model &before, const json::Value &args) {
    Applied result{before, {}};
    Job job;
    const auto number = next_number(result.model, "job");
    job.id = "job-" + number;
    job.name = "Job " + number;
    job.blank.margin = usual_margin(before.units);
    take_job(job, args);
    if (auto refused = check_blank(before, job, reach_in(args)))
        return *refused;
    job.setups.push_back(new_setup(result.model, job));
    result.name = job.name;
    result.model.jobs.push_back(std::make_shared<const Job>(std::move(job)));
    return result;
}

/** Whether a change of a job moves its blank or its zero; its name can change while the part is broken. */
bool moves_blank(const json::Value &args) {
    return std::ranges::any_of(std::initializer_list<const char *>{"machine", "body", "blank", "zero"}, [&](const char *name) { return args.member(name) != nullptr; });
}

Outcome change_job(const Model &before, const json::Value &args) {
    return with_job(before, args, [&](Job &job, Applied &result) -> Problem {
        take_job(job, args);
        result.name = job.name;
        return moves_blank(args) ? check_blank(before, job, reach_in(args)) : Problem{};
    });
}

Outcome delete_job(const Model &before, const json::Value &args) {
    const auto id = text_in(args, "job");
    const auto place = project_commands::place(before.jobs, id);
    if (place == before.jobs.size())
        return project_commands::unknown("job", id);
    Applied result{before, before.jobs[place]->name};
    result.model.jobs.erase(result.model.jobs.begin() + static_cast<std::ptrdiff_t>(place));
    return result;
}

void take_setup(Setup &setup, const json::Value &args) {
    if (auto name = field_in<std::string>(args, "name"))
        setup.name = *std::move(name);
    if (auto flip = field_in<std::string>(args, "flip"))
        setup.flip = *std::move(flip);
    if (const auto *pins = args.member("pins")) {
        setup.pins.clear();
        for (const auto &pin : *pins->as<json::Array>())
            setup.pins.push_back(pin_of(pin));
    }
}

Outcome add_setup(const Model &before, const json::Value &args) {
    return with_job(before, args, [&](Job &job, Applied &result) -> Problem {
        auto setup = new_setup(result.model, job);
        take_setup(setup, args);
        result.name = "Setup " + setup.name;
        job.setups.push_back(std::move(setup));
        return {};
    });
}

Outcome change_setup(const Model &before, const json::Value &args) {
    return with_setup(before, args, [&](Job &job, std::size_t place, Applied &) -> Problem {
        take_setup(job.setups[place], args);
        return {};
    });
}

Outcome delete_setup(const Model &before, const json::Value &args) {
    return with_setup(before, args, [](Job &job, std::size_t place, Applied &) -> Problem {
        if (job.setups.size() == 1)
            return Refusal{"A job needs at least one setup. Delete the job instead."};
        job.setups.erase(job.setups.begin() + static_cast<std::ptrdiff_t>(place));
        return {};
    });
}

/** Writes the settings that are given over those that are there; null takes one away. */
void take_settings(json::Object &settings, const json::Value &args) {
    if (const auto *given = args.member("settings"))
        for (const auto &[name, value] : *given->as<json::Object>()) {
            if (value.as<std::monostate>())
                settings.erase(name);
            else
                settings.insert_or_assign(name, value);
        }
}

/** Gives an operation a bit of the library, which the job keeps a copy of; one that cannot be right is refused. */
Problem take_bit(Job &job, Operation &operation, const json::Value &given) {
    auto bit = bit_of(given);
    if (auto problem = problem_of(bit))
        return Refusal{*std::move(problem)};
    operation.tool = bit.id;
    tool_for(job, operation.tool).bit = std::move(bit);
    return {};
}

/** Another bit or a preset means other numbers: what was typed over the ones before does not count for them. */
void forget_typed_numbers(json::Object &settings) {
    for (const auto *name : {"feed", "plungeFeed", "spindleSpeed", "depthPerPass"})
        settings.erase(name);
}

/** The fields of an operation that `add_operation` and `change_operation` share. */
Problem take_operation(const Model &model, Job &job, Operation &operation, const json::Value &args) {
    if (auto name = field_in<std::string>(args, "name"))
        operation.name = *std::move(name);
    const auto tool = operation.tool;
    if (auto id = field_in<std::string>(args, "tool"))
        operation.tool = *std::move(id);
    if (const auto *bit = args.member("bit"))
        if (auto refused = take_bit(job, operation, *bit))
            return refused;
    const auto *settings = args.member("settings");
    if (operation.tool != tool || (settings && settings->member("preset")))
        forget_typed_numbers(operation.settings);
    if (settings)
        if (auto problem = limit_problem(*settings->as<json::Object>(), limits_in(args), model.units))
            return Refusal{*std::move(problem)};
    if (auto need = field_in<json::Object>(args, "need"))
        operation.need = *std::move(need);
    if (const auto on = field_in<bool>(args, "on"))
        operation.on = *on;
    take_settings(operation.settings, args);
    if (auto geometry = field_in<json::Array>(args, "geometry")) {
        if (auto problem = renew_geometry(model, job.body, *geometry))
            return Refusal{*std::move(problem)};
        operation.geometry = *std::move(geometry);
    }
    return {};
}

/** What an operation is called at first. */
std::string type_name(const std::string &type) {
    auto name = type;
    std::ranges::replace(name, '_', ' ');
    name.front() = static_cast<char>(name.front() - 'a' + 'A');
    return name;
}

Outcome add_operation(const Model &before, const json::Value &args) {
    return with_setup(before, args, [&](Job &job, std::size_t place, Applied &result) -> Problem {
        Operation operation;
        operation.id = "operation-" + next_number(result.model, "operation");
        operation.type = text_in(args, "type");
        operation.name = type_name(operation.type);
        if (auto refused = take_operation(before, job, operation, args))
            return refused;
        result.name = operation.name;
        job.setups[place].operations.push_back(std::move(operation));
        return {};
    });
}

Outcome change_operation(const Model &before, const json::Value &args) {
    return with_operation(before, args, [&](Job &job, Setup &setup, std::size_t place, Applied &) { return take_operation(before, job, setup.operations[place], args); });
}

Outcome move_operation(const Model &before, const json::Value &args) {
    return with_operation(before, args, [&](Job &job, Setup &from, std::size_t place, Applied &) -> Problem {
        const auto wanted = text_in(args, "setup");
        const auto into = wanted.empty() ? setup_place(job, from.id) : setup_place(job, wanted);
        if (into == job.setups.size())
            return project_commands::unknown("setup", wanted);
        auto operation = std::move(from.operations[place]);
        from.operations.erase(from.operations.begin() + static_cast<std::ptrdiff_t>(place));
        auto &operations = job.setups[into].operations;
        const auto to = std::min(static_cast<std::size_t>(*field_in<double>(args, "to")), operations.size());
        operations.insert(operations.begin() + static_cast<std::ptrdiff_t>(to), std::move(operation));
        return {};
    });
}

Outcome delete_operation(const Model &before, const json::Value &args) {
    return with_operation(before, args, [](const Job &, Setup &setup, std::size_t place, Applied &) -> Problem {
        setup.operations.erase(setup.operations.begin() + static_cast<std::ptrdiff_t>(place));
        return {};
    });
}

/** A gap is the only reason to do this: numbers that are right are refused as no change. */
Outcome renumber(const Model &before, const json::Value &args) {
    return with_job(before, args, [](Job &job, Applied &) -> Problem {
        renumber_tools(job);
        return {};
    });
}

bool names_geometry(const json::Value &args) { return args.member("geometry") != nullptr; }

} // namespace

std::optional<std::string> renew_geometry(const Model &model, const std::string &body, json::Array &geometry) {
    if (geometry.empty())
        return {};
    const auto now = attach::bodies_of(model)(body);
    if (!now)
        return "The body of this job cannot be built now. Repair it first.";
    for (auto &one : geometry) {
        const bool face = one.member("face") != nullptr;
        const std::string word = face ? "face" : "edge";
        const auto kind = face ? kernel::Part::face : kernel::Part::edge;
        auto name = attach::part_name_from(one.member(word));
        if (!name || name->feature != body)
            return "This " + word + " is not on the body that the job cuts.";
        const auto found = now->find(kind, *name);
        if (found.state == naming::Outcome::State::lost || found.numbers.empty())
            return "A " + word + " that is cut here is gone. Choose it again.";
        if (found.state == naming::Outcome::State::likely)
            return "The part changed, and a " + word + " that is cut here is only likely the same. Choose it again.";
        name->seen = now->looks(kind, found.numbers, name->path);
        one = json::Value{json::Object{{word, attach::to_json(*name)}}};
    }
    return {};
}

std::vector<Command> commands() {
    return {{"add_job", &add_job, &always_needs_bodies},
            {"change_job", &change_job, &moves_blank},
            {"delete_job", &delete_job},
            {"add_setup", &add_setup},
            {"change_setup", &change_setup},
            {"delete_setup", &delete_setup},
            {"add_operation", &add_operation, &names_geometry},
            {"change_operation", &change_operation, &names_geometry},
            {"move_operation", &move_operation},
            {"delete_operation", &delete_operation},
            {"renumber_tools", &renumber}};
}

} // namespace core::cam
