#include "core/electronics/enclosure_commands.h"

#include "core/artwork/outlines.h"
#include "core/command_support.h"
#include "core/electronics/enclosure.h"
#include "core/electronics/modules.h"
#include "core/electronics/placed.h"
#include "core/electronics/previews.h"
#include "core/eval/model_steps.h"
#include "core/eval/plan.h"
#include "core/features/fits.h"
#include "core/features/shape_commands.h"
#include "core/stock/cut.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using command_support::Outcome;
using command_support::text;
using eval::model_steps::numbers;
using features::joint::Piece;
using kernel::Vec3;

constexpr double LIFTED = 20; ///< How far the preview shows the lid above the base.

std::optional<Refusal> refused_by(const Model &model, const Feature &feature) {
    const auto made = enclosure_of(model, feature);
    const auto *refusal = std::get_if<Refusal>(&made);
    return refusal ? std::optional(*refusal) : std::nullopt;
}

Outcome add_board_enclosure(const Model &before, const json::Value &args) {
    auto outcome = stock::add_part(before, with_zeros(before, args, {"clearance"}), {.type = BOARD_ENCLOSURE, .step = "Enclosure", .part = "Enclosure base"}, nullptr,
                                   [](Model &model, Feature &feature) { return refused_by(model, feature); });
    auto *done = std::get_if<Applied>(&outcome);
    if (!done)
        return outcome;
    auto &model = done->model;
    const auto main = *model.parts.back()->features.back();
    project_commands::PartNames names(before);
    project_commands::replace(model.parts.back(), [&](core::Part &part) { part.name = names.take("Enclosure base"); });
    const auto called = names.take("Enclosure lid");
    core::Part lid{"part-" + project_commands::next_number(model, "part"), called, {}};
    model.parts.push_back(std::make_shared<const core::Part>(std::move(lid)));
    Feature feature{std::string(BOARD_ENCLOSURE_LID) + "-" + project_commands::next_number(model, BOARD_ENCLOSURE_LID), BOARD_ENCLOSURE_LID, main.name + " lid", {}};
    feature.params.emplace("of", json::Value{main.id});
    command_support::append(*done, model.parts.size() - 1, std::move(feature));
    done->name = main.name;
    return outcome;
}

Outcome edit_board_enclosure(const Model &before, const json::Value &args) {
    auto outcome = shape_commands::edit_step(before, with_zeros(before, args, {"clearance"}), BOARD_ENCLOSURE,
                                             [](const Model &, const std::string &, const json::Object &) -> std::optional<Refusal> { return std::nullopt; });
    if (const auto *done = std::get_if<Applied>(&outcome)) {
        const auto id = text(args, "feature");
        if (auto refusal = refused_by(done->model, *step_named(done->model, id)))
            return *refusal;
        if (auto refusal = stock::refused(done->model, id))
            return *refusal;
    }
    return outcome;
}

/** Lines in the project, for the preview. */
struct Lines {
    const Enclosure &all;
    json::Array list;

    Vec3 there(double x, double y, double z) const { return kernel::applied(all.carrier.at, {x, y, z}); }
    void add(const std::vector<Vec3> &points) {
        json::Array line;
        for (const auto &at : points)
            line.push_back(numbers({at.x, at.y, at.z}));
        list.push_back({std::move(line)});
    }
    void outline(double by, double z) {
        const auto rim = grown_rim(all.carrier.shape.outer, by);
        if (!rim)
            return;
        std::vector<Vec3> points;
        for (const auto &at : rim->corners)
            points.push_back(there(at.x, at.y, z));
        points.push_back(points.front());
        add(points);
    }
    /** One end of a piece. */
    std::vector<Vec3> end(const Piece &piece, const Vec3 &at, double lift) const {
        const int count = piece.round ? 24 : 4;
        std::vector<Vec3> points;
        for (int i = 0; i <= count; ++i) {
            const double angle = (i + (piece.round ? 0 : 0.5)) * 2 * std::numbers::pi / count, size = piece.round ? 0.5 : std::sqrt(0.5);
            const double a = std::cos(angle) * size * piece.wide, b = std::sin(angle) * size * piece.high;
            points.push_back(there(at.x + piece.u.x * a + piece.v.x * b, at.y + piece.u.y * a + piece.v.y * b, at.z + piece.u.z * a + piece.v.z * b + lift));
        }
        return points;
    }
};

bool begins(const std::string &text, std::string_view with) { return text.starts_with(with); }

/** What people call parts of its kind: the name in the library, or its own. */
std::string kind_of(const Model &model, const CarrierBody &body) {
    const auto *step = step_named(model, body.id); // a module; a part on a board is none
    const auto *id = step ? eval::model_steps::text_of(step->params, "part") : nullptr;
    const auto part = id ? electronic_part(model, *id) : nullptr;
    return part ? part->name : body.name;
}

/** The boards and plates that can go into a case. */
json::Array boards_of(const Model &model) {
    json::Array boards;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (is_carrier(*feature)) {
                const auto read = carrier_of(model, feature->id);
                if (const auto *carrier = std::get_if<Carrier>(&read))
                    boards.push_back({json::Object{{"feature", {feature->id}}, {"name", {carrier->name}}, {"plate", {carrier->plate}}}});
            }
    return boards;
}

json::Array texts(const std::vector<std::string> &all) { return {all.begin(), all.end()}; }

/** `view:board_enclosure_preview` in the schema. */
json::Value preview(const Model &model, const json::Value &args, const std::function<bool()> & /*stop*/) {
    const auto &settings = *args.member("args");
    json::Object answer{{"boards", {boards_of(model)}}, {"leastWall", {2 * features::printer_value(model, "nozzle", 0.4)}}};
    json::Array screws;
    for (const auto &fixing : fixings())
        screws.push_back({fixing.size});
    answer.emplace("sizes", json::Value{std::move(screws)});
    if (!settings.member("board") && !settings.member("feature"))
        return {std::move(answer)};
    auto outcome = settings.member("feature") ? edit_board_enclosure(model, settings) : add_board_enclosure(model, settings);
    if (const auto *refusal = std::get_if<Refusal>(&outcome)) {
        answer.emplace("problem", json::Value{refusal->reason});
        if (begins(refusal->reason, WALL_TOO_THIN))
            answer.emplace("field", json::Value{std::string("wall")});
        return {std::move(answer)};
    }
    const auto &after = std::get<Applied>(outcome).model;
    const auto &main = settings.member("feature") ? *step_named(after, text(settings, "feature")) : *after.parts[after.parts.size() - 2]->features.back();
    const auto all = std::get<Enclosure>(enclosure_of(after, main));
    const double wall = all.settings.wall, outside = all.clearance + wall, top = all.top();

    Lines base{all, {}}, lid{all, {}};
    for (const double z : {all.floor() - wall, top})
        base.outline(outside, z);
    for (const double z : {all.floor(), top})
        base.outline(all.clearance, z);
    for (const auto &piece : all.base.add)
        base.add(base.end(piece, piece.to, 0));
    for (const double z : {top, top + wall})
        lid.outline(outside, z + LIFTED);
    for (const auto &piece : all.lid.add)
        if (begins(piece.part, "post-"))
            lid.add(lid.end(piece, piece.to, LIFTED));
    for (const auto &piece : all.lid.cut)
        if (!begins(piece.part, "port-"))
            lid.add(lid.end(piece, {piece.to.x, piece.to.y, top + wall}, LIFTED));

    json::Array ports, warm;
    for (std::size_t i = 0; i < all.ports.size(); ++i)
        ports.push_back(port_json(all.carrier.ports[i], all.ports[i], all.carrier.at, all.ports[i].facing.gap + wall / all.ports[i].facing.lean));
    std::map<std::string, int> counts;
    for (const auto &body : all.carrier.bodies)
        if (body.warm && body.top)
            ++counts[kind_of(after, body)];
    for (const auto &[name, count] : counts)
        warm.push_back({json::Object{{"name", {name}}, {"count", {static_cast<double>(count)}}}});

    const auto inner = artwork::box_of(all.carrier.shape.outer.line);
    answer.emplace("size", numbers({inner.width() + 2 * outside, inner.height() + 2 * outside, top + 2 * wall - all.floor()}));
    answer.emplace("inside", json::Value{top - all.floor()});
    answer.emplace("plate", json::Value{all.carrier.plate});
    answer.emplace("clearance", json::Value{all.clearance});
    answer.emplace("standoff", json::Value{all.standoff});
    answer.emplace("corners", json::Value{all.corners()});
    answer.emplace("screws", json::Value{texts(all.screws)});
    answer.emplace("slip", json::Value{all.slip});
    answer.emplace("unknown", json::Value{texts(all.carrier.unknown)});
    answer.emplace("ports", json::Value{std::move(ports)});
    answer.emplace("warm", json::Value{std::move(warm)});
    answer.emplace("slots", json::Value{static_cast<double>(all.vent_slots)});
    answer.emplace("base", json::Value{std::move(base.list)});
    answer.emplace("lid", json::Value{std::move(lid.list)});
    return {std::move(answer)};
}

} // namespace

std::vector<Command> enclosure_commands() {
    return {{"add_board_enclosure", &add_board_enclosure, &always_needs_bodies}, {"edit_board_enclosure", &edit_board_enclosure, &always_needs_bodies}};
}

std::vector<NamedView> enclosure_views() { return {{"board_enclosure_preview", &beside<&preview>, true}}; }

std::vector<ApartView> enclosure_apart_views() { return {{"board_enclosure_preview", &preview}}; }

} // namespace core::electronics
