#include "core/electronics/battery_check.h"

#include "core/assembly/instances.h"
#include "core/command_support.h"
#include "core/electronics/design_check.h"
#include "core/electronics/modules.h"
#include "core/electronics/placed.h"
#include "core/electronics/typed_board.h"
#include "core/eval/model_steps.h"
#include "core/kernel/motion.h"
#include "core/kernel/sharp.h"
#include "core/library/insert_commands.h"
#include "core/project_commands.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using assembly::PlacedBody;
using eval::model_steps::text_of;

/** What the bodies are; each library part is read once. */
class Kinds {
  public:
    explicit Kinds(const Model &model) : model_(model) {}

    /** The library part of a body; null for any other body. */
    const library::Part *part(const PlacedBody &body) {
        const auto *step = step_named(model_, body.body);
        const auto *id = step && step->type == "library_part" ? text_of(step->params, "part") : nullptr;
        if (!id)
            return nullptr;
        const auto found = parts_.find(*id);
        const auto &kept = found == parts_.end() ? parts_.emplace(*id, library_commands::kept_part(model_, *id)).first->second : found->second;
        return kept ? &*kept : nullptr;
    }

    /** A finished board, one that is milled, or something that stands on one. */
    bool board(const PlacedBody &body) {
        const auto *step = step_named(model_, body.body);
        if (!step)
            return false;
        const auto *of = part(body);
        return step->type == "board" || step->type == "board_component" || step->type == REFERENCE_BOARD || (of && of->electronic);
    }

    /** Something that ends in a point: the check takes all of it, because nobody says which end is the sharp one. */
    bool screw(const PlacedBody &body) {
        const auto *of = part(body);
        return of && std::ranges::any_of(of->tags, [](const std::string &tag) { return tag == "screw" || tag == "insert"; });
    }

    bool battery(const PlacedBody &body) {
        const auto *of = part(body);
        return of && of->electronic && of->electronic->has_rule(library::BATTERY);
    }

  private:
    const Model &model_;
    std::map<std::string, std::optional<library::Part>, std::less<>> parts_;
};

/** What makes a battery another one: its part, its size and the measures that a member gave it. */
std::string kind_of(const Feature &battery) {
    std::string kind;
    for (const char *name : {"part", "size"}) {
        const auto *text = text_of(battery.params, name);
        kind += (text ? *text : std::string()) + "|";
    }
    for (const char *name : {"set.length", "set.width", "set.height"})
        if (const auto found = battery.formulas.find(name); found != battery.formulas.end())
            kind += std::string(name) + "=" + json::write(found->second) + "|";
    return kind;
}

} // namespace

std::optional<std::vector<BatteryFinding>> check_batteries(const Model &model, const assembly::PlacedParts &parts, const std::function<bool()> &stop) {
    using Kind = BatteryFinding::Kind;
    std::vector<BatteryFinding> findings;
    Kinds kinds(model);
    for (const auto &own : parts.bodies) {
        if (!own.solid || !kinds.battery(own))
            continue;
        const auto middle = assembly::middle(own.box);
        const auto made = [&](Kind kind) { return BatteryFinding{.feature = own.body, .name = own.name, .kind = kind, .at = middle}; };
        auto room = made(Kind::room);
        for (const auto &other : parts.bodies) {
            if (stop())
                return std::nullopt;
            if (&other == &own || !other.solid)
                continue;
            const bool board = kinds.board(other), screw = kinds.screw(other), close = assembly::share(own.box, other.box, -NEAR_BATTERY);
            if (!board && !close)
                continue;
            auto unknown = made(Kind::unknown);
            unknown.other = other.body;
            const auto lying = kernel::placed(own.solid->shape, kernel::then(own.at, assembly::back(other.at))); // the battery in the axes of the other
            const auto *step = step_named(model, other.body);
            const auto module = board && step ? module_of(model, *step) : std::nullopt;
            const auto shape = module ? room_of(*module, other) : kernel::Result<kernel::Shape>(other.solid->shape);
            const auto apart = lying && shape ? kernel::gap(lying->shape, *shape) : kernel::Result<double>(kernel::Failure{kernel::Error::kernel_failure, {}});
            if (!apart || other.solid->mesh) {
                findings.push_back(unknown);
                continue;
            }
            if (board && (room.other.empty() || *apart < room.distance)) {
                room.other = other.body;
                room.distance = *apart;
            }
            if (screw && *apart < NEAR_BATTERY) {
                auto near_screw = made(Kind::screw);
                near_screw.other = other.body;
                near_screw.distance = *apart;
                near_screw.at = assembly::middle(other.box);
                findings.push_back(near_screw);
            }
            if (board || screw || !close)
                continue;
            const auto edges = kernel::sharp_edges(other.solid->shape, lying->shape, NEAR_BATTERY);
            if (!edges) {
                findings.push_back(unknown);
                continue;
            }
            for (const auto &edge : *edges) {
                auto sharp = made(Kind::edge);
                sharp.other = other.body;
                sharp.distance = edge.distance;
                sharp.angle = edge.angle;
                sharp.at = kernel::applied(other.at, edge.at);
                findings.push_back(sharp);
            }
        }
        findings.push_back(room);
        auto points = made(Kind::points);
        points.confirmed = confirmed_points(*step_named(model, own.body));
        findings.push_back(points);
    }
    return findings;
}

std::vector<std::string> confirmed_points(const Feature &battery) {
    const auto found = battery.params.find("confirmed");
    if (found == battery.params.end() || !found->second.member("for") || !found->second.member("points"))
        return {};
    const auto *kind = found->second.member("for")->as<std::string>();
    const auto *points = found->second.member("points")->as<json::Array>();
    std::vector<std::string> confirmed;
    if (kind && points && *kind == kind_of(battery))
        for (const auto &point : *points)
            if (const auto *text = point.as<std::string>(); text && std::ranges::find(BATTERY_POINTS, *text) != BATTERY_POINTS.end())
                confirmed.push_back(*text);
    return confirmed;
}

std::variant<Applied, Refusal> confirm_battery(const Model &before, const json::Value &args) {
    const auto &id = command_support::text(args, "feature");
    const auto *step = step_named(before, id);
    if (!step)
        return project_commands::unknown("feature", id);
    const auto *part_id = step->type == "library_part" ? text_of(step->params, "part") : nullptr;
    const auto part = part_id ? library_commands::kept_part(before, *part_id) : std::optional<library::Part>();
    if (!part || !part->electronic || !part->electronic->has_rule(library::BATTERY))
        return Refusal{step->name + " is no battery."};
    json::Array points;
    for (const auto point : BATTERY_POINTS) // in this order, whatever the order they were given in
        if (std::ranges::any_of(*args.member("points")->as<json::Array>(), [&](const json::Value &one) { return *one.as<std::string>() == point; }))
            points.push_back({std::string(point)});
    return command_support::with_feature(before, id, [&](Applied & /*result*/, auto &features, std::size_t i) {
        project_commands::replace(features[i], [&](Feature &feature) {
            if (points.empty())
                feature.params.erase("confirmed");
            else
                feature.params.insert_or_assign("confirmed", json::Value{json::Object{{"for", {kind_of(feature)}}, {"points", {points}}}});
        });
    });
}

} // namespace core::electronics
