#include "core/electronics/modules.h"

#include "core/electronics/model_parts.h"
#include "core/electronics/mounting_plate.h"
#include "core/electronics/placed.h"
#include "core/electronics/standoffs.h"
#include "core/electronics/stop_rule.h"
#include "core/electronics/typed_board.h"
#include "core/eval/model_steps.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using eval::model_steps::numbers_of;
using eval::model_steps::text_of;
using kernel::Point2;

const json::Value *member(const json::Object &from, std::string_view name) {
    const auto found = from.find(name);
    return found == from.end() ? nullptr : &found->second;
}

kernel::Motion place_of(const json::Object &params) {
    kernel::Motion at;
    if (const auto list = numbers_of(member(params, "at"), 12); list.size() == 12) {
        std::copy_n(list.begin(), 9, at.turn.begin());
        at.shift = {list[9], list[10], list[11]};
    }
    if (const auto list = numbers_of(member(params, "move"), 3); list.size() == 3)
        at.shift = eval::model_steps::plus(at.shift, {list[0], list[1], list[2]});
    return at;
}

/** A module of the library; nothing for any other part, and for one of which only the holes are cut. */
std::optional<Module> from_library(const Model &model, const Feature &feature) {
    const auto *id = text_of(feature.params, "part");
    const auto *as = text_of(feature.params, "as");
    const auto part = id && !(as && *as == "footprint") ? electronic_part(model, *id) : nullptr;
    if (!part || !part->electronic->board)
        return std::nullopt;
    const auto &facts = *part->electronic;
    const auto &board = *facts.board;
    Module module{.feature = feature.id, .name = feature.name, .part = *id, .version = board.version, .outline = {}, .holes = facts.holes, .ports = facts.ports, .at = {}};
    module.outline = corners_around(board.corners.empty() ? facts.outline : board.corners);
    module.underside = board.underside;
    module.thickness = board.thickness;
    module.height = facts.height.value_or(board.underside + board.thickness);
    module.warm = facts.warm;
    module.picture = facts.picture;
    if (facts.picture)
        module.picture_at = facts.picture_middle();
    module.joined = member(feature.params, "joint") != nullptr;
    return module;
}

std::optional<Module> from_typed(const Model &model, const Feature &feature) {
    auto made = typed_board(feature.params, model.units);
    auto *board = std::get_if<TypedBoard>(&made);
    if (!board)
        return std::nullopt;
    Module module{.feature = feature.id, .name = feature.name, .part = {}, .version = {}, .outline = board->outline(), .holes = std::move(board->holes),
                  .ports = std::move(board->ports), .at = {}};
    module.thickness = board->thickness;
    module.height = board->thickness + board->above;
    module.below = board->below;
    return module;
}

/** Two rectangles that have to stay apart along one axis: how far apart their middles are at least. */
struct Apart {
    std::size_t first, second;
    double least;
    double pressed = 0; ///< How far the pair was pushed so far.
};

/** Moves the middles as little as possible until all pairs are far enough apart (Hildreth's method for a quadratic programme). */
void settle(std::vector<double> &moves, const std::vector<double> &middles, std::vector<Apart> &pairs) {
    constexpr int MOST_ROUNDS = 100000;
    constexpr double STILL = 1e-11;
    for (std::size_t i = 0; i < moves.size(); ++i)
        moves[i] = 0;
    for (auto &pair : pairs)
        pair.pressed = 0;
    for (int round = 0; round < MOST_ROUNDS; ++round) {
        double largest = 0;
        for (auto &[first, second, least, pressed] : pairs) {
            const double lacks = least - (middles[second] + moves[second] - middles[first] - moves[first]);
            const double push = std::max(-pressed, lacks / 2);
            pressed += push;
            moves[first] -= push;
            moves[second] += push;
            largest = std::max(largest, std::abs(push));
        }
        if (largest < STILL)
            return;
    }
}

void add_ports(json::Array &ports, const Module &module) {
    for (const auto &port : module.ports) {
        json::Object one{{"name", json::Value{port.name}}, {"width", json::Value{port.width}}, {"height", json::Value{port.height}}};
        const auto at = kernel::applied(module.at, {port.at.x, port.at.y, port.up.value_or(module.underside + module.thickness)});
        const auto out = kernel::turned_by(module.at, {port.direction.x, port.direction.y, 0});
        one.emplace("at", eval::model_steps::numbers({at.x, at.y, at.z}));
        one.emplace("direction", eval::model_steps::numbers({out.x, out.y, out.z}));
        one.emplace("heightKnown", json::Value{port.up.has_value()});
        one.emplace("feature", json::Value{module.feature});
        ports.push_back({std::move(one)});
    }
}

json::Object row(const Module &module, const char *kind) {
    const auto box = covered(module);
    json::Array ports;
    add_ports(ports, module);
    return {{"feature", json::Value{module.feature}},
            {"name", json::Value{module.name}},
            {"kind", json::Value{std::string(kind)}},
            {"part", json::Value{module.part}},
            {"version", json::Value{module.version}},
            {"holes", json::Value{static_cast<double>(module.holes.size())}},
            {"width", json::Value{box.width()}},
            {"length", json::Value{box.length()}},
            {"height", json::Value{module.height}},
            {"warm", json::Value{module.warm}},
            {"free", json::Value{!module.joined && module.upright()}},
            {"ports", {std::move(ports)}}};
}

} // namespace

bool Module::upright() const { return at.turn[8] > 1 - 1e-9; }

std::optional<Module> module_of(const Model &model, const Feature &feature) {
    auto module = feature.type == "library_part"    ? from_library(model, feature)
                  : feature.type == REFERENCE_BOARD ? from_typed(model, feature)
                                                    : std::nullopt;
    if (module)
        module->at = place_of(feature.params);
    return module;
}

std::vector<Module> modules_in(const Model &model) {
    std::vector<Module> modules;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (auto module = feature->suppressed ? std::nullopt : module_of(model, *feature))
                modules.push_back(std::move(*module));
    return modules;
}

const Feature *step_named(const Model &model, std::string_view id) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->id == id)
                return feature.get();
    return nullptr;
}

Box covered(const Module &module) {
    std::vector<Point2> corners;
    for (const auto &corner : module.outline) {
        const auto at = kernel::applied(module.at, {corner.x, corner.y, 0});
        corners.push_back({at.x, at.y});
    }
    const auto all = corners_around(corners);
    return {all[0], all[2]};
}

Box around(const std::vector<Box> &boxes) {
    auto all = boxes.front();
    for (const auto &[low, high] : boxes) {
        all.low = {std::min(all.low.x, low.x), std::min(all.low.y, low.y)};
        all.high = {std::max(all.high.x, high.x), std::max(all.high.y, high.y)};
    }
    return all;
}

std::vector<Point2> spread(const std::vector<Box> &boxes, double spacing) {
    constexpr double NEARLY = 1e-9;
    const auto count = boxes.size();
    std::vector<double> across(count), along(count), move_x(count), move_y(count);
    for (std::size_t i = 0; i < count; ++i) {
        across[i] = (boxes[i].low.x + boxes[i].high.x) / 2;
        along[i] = (boxes[i].low.y + boxes[i].high.y) / 2;
    }
    std::vector<Apart> in_x, in_y;
    // Each round finds the pairs that are too near as they stand now; a pair that has its axis once stays apart along it.
    for (std::size_t round = 0; round <= count * count; ++round) {
        bool found = false;
        for (std::size_t i = 0; i < count; ++i)
            for (std::size_t j = i + 1; j < count; ++j) {
                const double long_enough = (boxes[i].length() + boxes[j].length()) / 2 + spacing, wide = (boxes[i].width() + boxes[j].width()) / 2 + spacing;
                const double dx = across[j] + move_x[j] - across[i] - move_x[i], dy = along[j] + move_y[j] - along[i] - move_y[i];
                const double lacks_x = long_enough - std::abs(dx), lacks_y = wide - std::abs(dy);
                if (lacks_x <= NEARLY || lacks_y <= NEARLY)
                    continue;
                found = true;
                if (lacks_x <= lacks_y)
                    in_x.push_back(across[j] >= across[i] ? Apart{i, j, long_enough} : Apart{j, i, long_enough});
                else
                    in_y.push_back(along[j] >= along[i] ? Apart{i, j, wide} : Apart{j, i, wide});
            }
        if (!found)
            break;
        settle(move_x, across, in_x);
        settle(move_y, along, in_y);
    }
    std::vector<Point2> moves(count);
    for (std::size_t i = 0; i < count; ++i)
        moves[i] = {move_x[i], move_y[i]};
    return moves;
}

namespace {

/** Whether the design check has something to say of the circuit: a part of it in the model, a cable, or a motor or an emergency stop. */
bool has_circuit_to_check(Model model) {
    adopt_parts(model);
    return model.netlist && (!model.netlist->cables.empty() || std::ranges::any_of(model.netlist->parts, [](const Part &part) { return !part.body.empty(); }) ||
                             !check_stops(model).empty());
}

} // namespace

json::Value read_modules(const Model &model) {
    json::Array rows;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features) {
            if (feature->suppressed)
                continue;
            if (const auto module = module_of(model, *feature))
                rows.push_back({row(*module, module->part.empty() ? "reference" : "module")});
            else if (const auto plate = plate_of(model, *feature)) {
                auto one = plate_row(*plate);
                json::Array ports;
                for (const auto &module : plate->modules)
                    add_ports(ports, module);
                one["ports"] = {std::move(ports)};
                rows.push_back({std::move(one)});
            }
        }
    const bool checks = !rows.empty() || has_circuit_to_check(model);
    return {json::Object{{"boards", {std::move(rows)}}, {"checks", {checks}}}};
}

} // namespace core::electronics
