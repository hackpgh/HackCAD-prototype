#include "core/attach/body.h"
#include "core/cam/cam.h"
#include "core/cam/depth.h"
#include "core/cam/feeds.h"
#include "core/cam/grip.h"
#include "core/cam/order.h"
#include "core/cam/proposals.h"
#include "core/cam/remaining.h"
#include "core/cam/toolpath.h"
#include "core/cam/turn.h"
#include "core/drawing/change_sheet.h"
#include "core/json_fields.h"
#include "core/naming/stored.h"
#include "core/project_commands.h"

#include <algorithm>
#include <cstddef>
#include <functional>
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

/** What holds the blank; null when nobody has chosen it any more. */
void take_holding(Setup &setup, const json::Value &args) {
    if (const auto *holding = args.member("workholding"))
        setup.holding = holding->as<std::monostate>() ? Workholding{} : workholding_of(*holding);
}

Setup new_setup(Model &model, const Job &job) { return {.id = "setup-" + next_number(model, "setup"), .name = setup_name(job.setups.size())}; }

/** Puts an operation where it belongs in the order of the cuts. */
void put_in_order(std::vector<Operation> &operations, Operation one) {
    const auto place = place_for(operations, one);
    operations.insert(operations.begin() + static_cast<std::ptrdiff_t>(place), std::move(one));
}

// trace: R-CAM-009.C1, R-CAM-009.C2
/** Adds what the shapes ask for in a setup and nothing cuts yet; how many that were. */
std::size_t take_from_model(const Model &before, Model &after, Job &job, std::size_t place) {
    const auto piece = workpiece_in(before, job, job.setups[place]);
    if (!piece)
        return 0;
    auto found = proposals(before, job, job.setups[place], *piece).operations;
    for (auto &one : found) {
        one.id = "operation-" + next_number(after, "operation");
        put_in_order(job.setups[place].operations, std::move(one));
    }
    return found.size();
}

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
    take_holding(job.setups.front(), args);
    if (field_in<bool>(args, "fromModel").value_or(false))
        take_from_model(before, result.model, job, 0);
    result.name = job.name;
    result.model.jobs.push_back(std::make_shared<const Job>(std::move(job)));
    return result;
}

/** Whether a change of a job moves its blank or its zero; its name can change while the part is broken. */
bool moves_blank(const json::Value &args) {
    return std::ranges::any_of(std::initializer_list<const char *>{"machine", "body", "blank", "zero"}, [&](const char *name) { return args.member(name) != nullptr; });
}

/** Keeps the pins at their places of the blank when it or the zero is another one. */
void move_pins(const Model &model, const Job &was, Job &job) {
    if (std::ranges::all_of(job.setups, [](const Setup &one) { return one.pins.empty(); }))
        return;
    const auto before = place(model, was.body, was.blank), after = place(model, job.body, job.blank);
    if (before.blank && after.blank)
        carry_pins(job, *before.blank, was.zero, *after.blank);
}

/** Whether what holds the blank names the face that sits in the jaws. */
bool names_jaw_face(const json::Value &args) {
    const auto *holding = args.member("workholding");
    return holding && holding->member("face");
}

bool moves_blank_or_jaws(const json::Value &args) { return moves_blank(args) || names_jaw_face(args); }

Outcome change_job(const Model &before, const json::Value &args) {
    return with_job(before, args, [&](Job &job, Applied &result) -> Problem {
        const auto was = job;
        take_job(job, args);
        result.name = job.name;
        if (const auto id = field_in<std::string>(args, "setup")) {
            const auto place = setup_place(job, *id);
            if (place == job.setups.size())
                return Refusal{"This job has no such setup any more."};
            take_holding(job.setups[place], args);
        }
        if (!moves_blank(args))
            return {};
        if (auto refused = check_blank(before, job, reach_in(args)))
            return refused;
        move_pins(before, was, job);
        return {};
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
    take_holding(setup, args);
}

bool confirms_grip(const json::Value &args) { return field_in<bool>(args, "confirmGrip").value_or(false); }

bool judges_grip(const json::Value &args) { return confirms_grip(args) || names_jaw_face(args); }

// trace: R-CAM-022.C4, R-CAM-022.C5
/** Keeps that a member has checked the grip as it is now: by its key, so that it counts no longer when the blank, the face or what holds it changes. */
Problem confirm_grip(const Model &model, Job &job, std::size_t place) {
    const auto placed = cam::place(model, job.body, job.blank);
    if (!placed.problem.empty())
        return Refusal{placed.problem};
    job.setups[place].holding.confirmed = grip_of(model, job, place, remaining(model, job, *placed.blank, job.setups[place])).key;
    return {};
}

/** Whether a setup is given pins, or a way to work them out; that needs the body. */
bool gives_pins(const json::Value &args) { return args.member("pins") || args.member("diameter") || args.member("margin"); }

/** Whether a change of a setup asks for the shapes: its pins and what holds the blank do. */
bool names_shapes(const json::Value &args) { return gives_pins(args) || judges_grip(args); }

/** The drilling of the pin holes comes first, and nothing of it stays when the last pin is gone. */
void settle_pins(Job &job, Applied &result) {
    auto counted = result.model;
    if (settle_pin_drilling(job, "operation-" + next_number(counted, "operation")))
        result.model = std::move(counted);
}

// trace: R-CAM-017.C2, R-CAM-017.C3, R-CAM-017.C4, R-CAM-017.C7
/** The pins of a setup: those that are given, or two of a diameter in the margin, which can be made wide enough for them in the same step. */
Problem take_pins(const Model &model, Job &job, std::size_t place_in_job, const json::Value &args, Applied &result) {
    if (!gives_pins(args))
        return {};
    if (const auto margin = field_in<double>(args, "margin")) {
        if (job.blank.kind != "margin")
            return Refusal{"This blank has no margin that can be changed. Take a larger one instead."};
        const auto was = job;
        job.blank.margin = *margin;
        if (auto refused = check_blank(model, job, reach_in(args)))
            return refused;
        // Pins that are given are for the new margin already.
        auto given = job.setups[place_in_job].pins;
        move_pins(model, was, job);
        if (args.member("pins"))
            job.setups[place_in_job].pins = std::move(given);
    }
    if (const auto diameter = field_in<double>(args, "diameter"); diameter && !args.member("pins")) {
        auto found = new_pins(model, job, place_in_job, *diameter);
        if (!found.problem.empty())
            return Refusal{std::move(found.problem)};
        job.setups[place_in_job].pins = std::move(found.pins);
    }
    if (auto problem = typed_pins_problem(model, job, place_in_job, place(model, job.body, job.blank)); !problem.empty())
        return Refusal{std::move(problem)};
    settle_pins(job, result);
    if (!job.setups[place_in_job].pins.empty())
        outline_last(model, job);
    return {};
}

Outcome add_setup(const Model &before, const json::Value &args) {
    return with_job(before, args, [&](Job &job, Applied &result) -> Problem {
        auto setup = new_setup(result.model, job);
        take_setup(setup, args);
        result.name = "Setup " + setup.name;
        job.setups.push_back(std::move(setup));
        return take_pins(before, job, job.setups.size() - 1, args, result);
    });
}

Outcome change_setup(const Model &before, const json::Value &args) {
    return with_setup(before, args, [&](Job &job, std::size_t place, Applied &result) -> Problem {
        take_setup(job.setups[place], args);
        if (auto refused = take_pins(before, job, place, args, result))
            return refused;
        return confirms_grip(args) ? confirm_grip(before, job, place) : Problem{};
    });
}

Outcome delete_setup(const Model &before, const json::Value &args) {
    return with_setup(before, args, [](Job &job, std::size_t place, Applied &result) -> Problem {
        if (job.setups.size() == 1)
            return Refusal{"A job needs at least one setup. Delete the job instead."};
        const bool had_pins = !job.setups[place].pins.empty();
        job.setups.erase(job.setups.begin() + static_cast<std::ptrdiff_t>(place));
        if (had_pins)
            settle_pins(job, result);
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

// trace: R-CAM-011.C1, R-CAM-011.C6
/** What the shape says about a contour: the side when nobody chose one, and whether the tabs that somebody typed find their place. */
Problem fit_contour(const Model &model, const Job &job, const Setup &setup, Operation &operation, const json::Value &args) {
    const auto *given = args.member("settings");
    const bool new_shape = args.member("geometry") && !(given && given->member("side"));
    if (!new_shape && !(given && given->member("tabs")))
        return {};
    if (operation.type != "contour" && operation.type != "outline")
        return {};
    const auto piece = workpiece_in(model, job, setup);
    if (!piece)
        return {};
    if (new_shape)
        if (auto side = side_for(operation, *piece); !side.empty())
            operation.settings.insert_or_assign("side", json::Value{std::move(side)});
    const std::function<bool()> never = [] { return false; };
    const Shop shop{.model = model, .job = job, .material = {}, .limits = {}, .store = paths(), .stop = never};
    if (auto problem = tabs_problem(shop, operation, *piece); !problem.empty())
        return Refusal{std::move(problem)};
    return {};
}

// trace: R-CAM-013.C5
/** A tap goes in by one pitch with every turn, so its feed is no choice: another one breaks the tap or the thread. */
bool sets_feed(const json::Object &settings) {
    return std::ranges::any_of(settings, [](const auto &one) { return (one.first == "feed" || one.first == "plungeFeed") && !one.second.template as<std::monostate>(); });
}

// trace: R-CAM-040.C3, R-CAM-040.C4
/** A depth from the top of the blank, which is kept as one from the top of the part. */
Problem take_depth(const Model &model, const Job &job, const Setup &setup, Operation &operation, const json::Value &args) {
    const auto typed = field_in<double>(args, "depthFromBlank");
    if (!typed)
        return {};
    const auto piece = workpiece_in(model, job, setup);
    if (!piece)
        return Refusal{"The body of this job cannot be built or placed in its blank now, so nobody knows where the depth counts from. Repair it first."};
    const auto *tool = tool_in(job, operation.tool);
    if (auto problem = settle_depth(model, *piece, operation, *typed, tool && tool->bit ? &*tool->bit : nullptr); !problem.empty())
        return Refusal{std::move(problem)};
    return {};
}

/** The fields of an operation that `add_operation` and `change_operation` share. */
Problem take_operation(const Model &model, Job &job, const Setup &setup, Operation &operation, const json::Value &args) {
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
    if (operation.tool != tool)
        operation.settings.erase("acceptedDifference");
    if (settings && operation.type == "tap" && sets_feed(*settings->as<json::Object>()))
        return Refusal{"The feed of a tap is its pitch times the spindle speed. Change the spindle speed instead."};
    if (settings)
        if (auto problem = limit_problem(*settings->as<json::Object>(), limits_in(args), model.units))
            return Refusal{*std::move(problem)};
    const auto *chosen = tool_in(job, operation.tool);
    if (settings)
        if (auto problem = cut_problem(*settings->as<json::Object>(), chosen && chosen->bit ? &*chosen->bit : nullptr, model.units))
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
    if (auto refused = fit_contour(model, job, setup, operation, args))
        return refused;
    return take_depth(model, job, setup, operation, args);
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
        if (auto refused = take_operation(before, job, job.setups[place], operation, args))
            return refused;
        result.name = operation.name;
        put_in_order(job.setups[place].operations, std::move(operation));
        return {};
    });
}

Outcome add_model_operations(const Model &before, const json::Value &args) {
    return with_setup(before, args, [&](Job &job, std::size_t place, Applied &result) -> Problem {
        if (!take_from_model(before, result.model, job, place))
            return Refusal{"Every shape that this side reaches has its operation already."};
        return {};
    });
}

Outcome change_operation(const Model &before, const json::Value &args) {
    return with_operation(before, args, [&](Job &job, Setup &setup, std::size_t place, Applied &) -> Problem {
        if (auto refused = take_operation(before, job, setup, setup.operations[place], args))
            return refused;
        // An opening that became an outline, or the other way round, has another place in the order.
        if (order_problem(setup.operations, place).empty())
            return {};
        auto operation = std::move(setup.operations[place]);
        setup.operations.erase(setup.operations.begin() + static_cast<std::ptrdiff_t>(place));
        put_in_order(setup.operations, std::move(operation));
        return {};
    });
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
        if (auto problem = order_problem(operations, to); !problem.empty())
            return Refusal{std::move(problem)};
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

/** Whether the shape of the body says something about a change: what is cut, where a depth counts from, or whether typed tabs find their place. */
bool names_geometry(const json::Value &args) {
    const auto *settings = args.member("settings");
    return args.member("geometry") || args.member("depthFromBlank") || (settings && settings->member("tabs"));
}

} // namespace

std::optional<std::string> renew_geometry(const Model &model, const std::string &body, json::Array &geometry) {
    if (geometry.empty())
        return {};
    const auto now = attach::bodies_of(model)(body);
    if (!now)
        return "The body of this job cannot be built now. Repair it first.";
    for (const auto &one : geometry) {
        const std::string word = one.member("face") ? "face" : "edge";
        if (const auto name = attach::part_name_from(one.member(word)); !name || name->feature != body)
            return "This " + word + " is not on the body that the job cuts.";
    }
    auto target = target_of(*now, geometry);
    if (!target.problem.empty())
        return std::move(target.problem);
    geometry = std::move(target.geometry);
    return {};
}

std::vector<Command> commands() {
    return {{"add_job", &add_job, &always_needs_bodies},
            {"change_job", &change_job, &moves_blank_or_jaws},
            {"delete_job", &delete_job},
            {"add_setup", &add_setup, &names_shapes},
            {"change_setup", &change_setup, &names_shapes},
            {"delete_setup", &delete_setup},
            {"add_operation", &add_operation, &names_geometry},
            {"add_model_operations", &add_model_operations, &always_needs_bodies},
            {"change_operation", &change_operation, &names_geometry},
            {"move_operation", &move_operation},
            {"delete_operation", &delete_operation},
            {"renumber_tools", &renumber}};
}

} // namespace core::cam
