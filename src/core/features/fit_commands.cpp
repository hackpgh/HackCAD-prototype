/**
 * @file
 * The commands and the view of fits, sockets and test pieces (R-FEAT-023 to R-FEAT-025).
 */
#include "core/features/fit_commands.h"

#include "core/attach/body.h"
#include "core/project_commands.h"
#include "core/features/fits.h"
#include "core/features/shape_commands.h"
#include "core/kernel/kernel.h"
#include "core/params/parameters.h"
#include "core/session.h"
#include "core/sketch/args.h"

#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::fit_commands {
namespace {

using Outcome = std::variant<Applied, Refusal>;

/** How far the five test pieces reach either side of the gap (R-FEAT-025 C2): 0.10 mm, in steps of 0.05. */
constexpr double REACH = 0.10;

/** A setting, or null. */
const json::Value *param(const json::Object &params, const char *name) {
    const auto found = params.find(name);
    return found == params.end() ? nullptr : &found->second;
}

/** A text setting, or empty. */
std::string text_of(const json::Object &params, const char *name) {
    const auto *value = param(params, name);
    const auto *text = value ? value->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

/** Why the settings of a socket do not go together (R-FEAT-024); nothing when they do. */
std::optional<Refusal> socket_refused(const Model &, const std::string &, const json::Object &params) {
    if (!features::fit_named(text_of(params, "fit")))
        return Refusal{"`args.fit` is clearance, running, slip or press."};
    if (text_of(params, "holds").empty())
        return Refusal{"A socket names the body it `holds`."};
    if (!param(params, "face"))
        return Refusal{"A socket starts on a flat `face`."};
    if (!param(params, "depth"))
        return Refusal{"A socket takes a `depth`."};
    return std::nullopt;
}

/** A test piece is made by add_fit_test only, which gives it everything it needs. */
std::optional<Refusal> piece_refused(const Model &, const std::string &, const json::Object &params) {
    if (!features::fit_named(text_of(params, "fit")) || text_of(params, "holds").empty())
        return Refusal{"A test piece takes a `fit` and the body it `holds`."};
    return std::nullopt;
}

Outcome add_socket(const Model &before, const json::Value &args) {
    return shape_commands::add_step(before, args, "socket", "Socket", &socket_refused);
}

Outcome edit_socket(const Model &before, const json::Value &args) {
    return shape_commands::edit_step(before, args, "socket", &socket_refused);
}

/** The part with an ID; null when there is none. */
const Part *part_with(const Model &model, const std::string &id) {
    for (const auto &part : model.parts)
        if (part->id == id)
            return part.get();
    return nullptr;
}

/**
 * Five test pieces of the part `holds` in a part of their own, `Test fit · <fit>`, the gap from 0.10 below to 0.10 above
 * the one in use (R-FEAT-025 C1 to C3); the parts of the project are left as they are.
 */
Outcome add_fit_test(const Model &before, const json::Value &args) {
    const auto &given = *args.as<json::Object>();
    const auto fit = features::fit_named(text_of(given, "fit"));
    if (!fit)
        return Refusal{"`args.fit` is clearance, running, slip or press."};
    const auto holds = text_of(given, "holds");
    if (!attach::part_of(before, holds))
        return Refusal{"`args.holds` names no feature in this document: " + holds};
    const auto gap = features::gap_of(before, part_with(before, text_of(given, "part")), *fit).value;
    Applied made{before, "Test fit · " + std::string(features::label(*fit))};
    const auto id = "part-" + project_commands::next_number(made.model, "part");
    made.model.parts.push_back(std::make_shared<const Part>(Part{id, made.name, {}}));
    Outcome outcome = made;
    for (int i = 0; i < 5; ++i) {
        // The bores of a press fit get larger as its gap gets smaller: they are made in the order of their size.
        const double step = REACH * (i - 2) / 2;
        const double piece_gap = *fit == features::Fit::press ? gap - step : gap + step;
        const auto *applied = std::get_if<Applied>(&outcome);
        if (!applied)
            break;
        outcome = shape_commands::add_step(applied->model,
                                           json::Value{json::Object{{"part", json::Value{id}},
                                                                    {"holds", json::Value{holds}},
                                                                    {"fit", json::Value{std::string(features::name(*fit))}},
                                                                    {"gap", json::Value{std::round(piece_gap * 1000) / 1000}},
                                                                    {"index", json::Value{static_cast<double>(i)}}}},
                                           "fit_piece", "Test fit", &piece_refused);
    }
    if (auto *applied = std::get_if<Applied>(&outcome))
        applied->name = made.name;
    return outcome;
}

/**
 * Keeps the gap that fitted best (R-FEAT-025 C4): in the machine of a part made on one, else in the printer, which is made
 * for this project when there is none; marked with the date of the test, and every use of the fit follows (R-FEAT-023 C5).
 */
Outcome save_fit(const Model &before, const json::Value &args) {
    const auto &given = *args.as<json::Object>();
    const auto fit = features::fit_named(text_of(given, "fit"));
    if (!fit)
        return Refusal{"`args.fit` is clearance, running, slip or press."};
    const auto *gap = param(given, "gap");
    const auto *value = gap ? gap->as<double>() : nullptr;
    if (!value || !std::isfinite(*value))
        return Refusal{"`args.gap` is the gap in mm."};
    const auto scope = text_of(given, "scope");
    if (!scope.empty() && scope != "printer" && scope != "project")
        return Refusal{"`args.scope` is printer or project."};
    Applied result{before, "Test fit"};
    const bool machine = features::on_machine(before);
    const auto &old = machine ? before.machine : before.printer;
    Source source = old ? *old : Source{"project", "This project", {}};
    const std::string key(features::gap_name(*fit));
    source.values[key] = *value;
    json::Object marks;
    if (const auto *kept = param(source.unknown, "testFit"); kept && kept->as<json::Object>())
        marks = *kept->as<json::Object>();
    marks[key] = json::Value{json::Object{{"date", json::Value{text_of(given, "date")}}}};
    source.unknown["testFit"] = json::Value{std::move(marks)};
    (machine ? result.model.machine : result.model.printer) = std::make_shared<const Source>(std::move(source));
    params::settle(result.model, {machine ? "machine" : "printer"});
    return result;
}

/** Chooses the machine of a machining project, whose gaps its parts take (R-FEAT-023 C6), or none. */
Outcome set_machine(const Model &before, const json::Value &args) {
    Applied result{before, "Machine"};
    const auto *machine = args.member("machine");
    result.model.machine = machine && machine->as<json::Object>() ? read_source(*machine) : nullptr;
    params::settle(result.model, {"machine"});
    return result;
}

/** How many places use a fit (SCR-MODEL-09 S3): each position of a hole and each socket. */
double uses_of(const Model &model, std::string_view fit) {
    double count = 0;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features) {
            if (text_of(feature->params, "fit") != fit)
                continue;
            if (feature->type == "socket")
                ++count;
            else if (feature->type == "hole")
                if (const auto *positions = param(feature->params, "positions"); positions && positions->as<json::Array>())
                    count += static_cast<double>(positions->as<json::Array>()->size());
        }
    return count;
}

} // namespace

json::Value read_fit(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &holds = sketch_args::text(args, "holds");
    const auto fit = features::fit_named(sketch_args::text(args, "fit"));
    if (!fit)
        return sketch_args::problem("There is no fit " + sketch_args::text(args, "fit") + ".");
    const auto body = attach::bodies_of(*model)(holds);
    if (!body)
        return sketch_args::problem("There is no body " + holds + ".");
    const auto *part = part_with(*model, sketch_args::text(args, "part"));
    const auto round = features::round_size(body->shape());
    double size = 0;
    std::string said;
    if (round) {
        size = *round;
        said = "Ø" + features::number_text(size);
    } else {
        const auto box = kernel::volume_and_box(body->shape());
        if (!box)
            return sketch_args::problem(box.failure().reason);
        size = box->high.x - box->low.x;
        said = features::number_text(size) + " × " + features::number_text(box->high.y - box->low.y);
    }
    const auto gap = features::gap_of(*model, part, *fit);
    json::Array fits;
    for (const auto one : {features::Fit::clearance, features::Fit::running, features::Fit::slip, features::Fit::press}) {
        const auto its = features::gap_of(*model, part, one);
        fits.push_back(json::Value{json::Object{{"fit", json::Value{std::string(features::name(one))}},
                                                {"label", json::Value{std::string(features::label(one))}},
                                                {"feel", json::Value{std::string(features::feel(one))}},
                                                {"gap", json::Value{its.value}},
                                                {"result", json::Value{features::fitted(size, one, its.value)}}}});
    }
    return json::Value{json::Object{{"part", json::Value{said}},
                                    {"size", json::Value{size}},
                                    {"round", json::Value{round.has_value()}},
                                    {"fit", json::Value{std::string(features::name(*fit))}},
                                    {"gapName", json::Value{std::string(features::gap_name(*fit))}},
                                    {"gap", json::Value{gap.value}},
                                    {"from", json::Value{gap.from}},
                                    {"result", json::Value{features::fitted(size, *fit, gap.value)}},
                                    {"source", json::Value{gap.source}},
                                    {"sum", json::Value{features::sum_text(size, *fit, gap.value, round.has_value())}},
                                    {"tested", json::Value{gap.tested}},
                                    {"uses", json::Value{uses_of(*model, features::name(*fit))}},
                                    {"fits", json::Value{std::move(fits)}},
                                    {"problem", json::Value{std::string()}}}};
}

std::vector<Command> commands() {
    return {{"add_socket", &add_socket, &always_needs_bodies},
            {"edit_socket", &edit_socket, &always_needs_bodies},
            {"add_fit_test", &add_fit_test},
            {"save_fit", &save_fit},
            {"set_machine", &set_machine}};
}

std::vector<NamedView> views() { return {{"fit", &read_fit, true}}; }

} // namespace core::fit_commands
