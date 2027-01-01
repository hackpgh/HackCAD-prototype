#include "core/attach/commands.h"

#include "core/assembly/interfaces.h"
#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/attach/copies.h"
#include "core/attach/links.h"
#include "core/attach/named_features.h"
#include "core/attach/overlay_commands.h"
#include "core/attach/projection_commands.h"
#include "core/command_support.h"
#include "core/project_commands.h"
#include "core/sketch/sketch.h"
#include "core/sketch/solver.h"

#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::attach {

using namespace command_support;

std::optional<Refusal> attachment_problem(const Model &model, const json::Value &args) {
    const auto refused = [](const char *name, const std::string &why) {
        return Refusal{std::string("`args.") + name + "` cannot carry a sketch: " + why};
    };
    if (const auto *attachment = args.member("attachment")) {
        if (attachment->member("blank"))
            return refused("attachment", "A turning profile is made with start_turning.");
        if (attachment->member("joint"))
            return refused("attachment", "The interface sketch of a joint is made with add_interface_sketch.");
        const auto place = resolve(model, *attachment);
        if (const auto *why = std::get_if<std::string>(&place))
            return refused("attachment", *why);
    }
    if (const auto *onto = args.member("onto")) {
        const auto name = part_name_from(onto);
        const auto body = name ? bodies_of(model)(name->feature) : nullptr;
        if (!body || body->find(kernel::Part::face, *name).state != naming::Outcome::State::found)
            return refused("onto", "There is no such face.");
    }
    return {};
}

bool attached_to_a_face(const json::Value &args) {
    const auto *attachment = args.member("attachment");
    return attachment && attachment->member("face");
}

namespace {

using project_commands::replace;

/** Whether a new sketch lies on a face of a body, or is projected onto one (`onto`). */
bool add_sketch_needs_bodies(const json::Value &args) { return args.member("onto") || attached_to_a_face(args); }

/** Adds a sketch to a part, solved; refused when its constraints do not fit its entities. */
Outcome add_sketch(const Model &before, const json::Value &args) {
    json::Object params;
    take_params(params, args, "part");
    auto read = sketch::from_json(params);
    if (const auto *why = std::get_if<std::string>(&read))
        return Refusal{"`args." + why->substr(1)};
    const auto &drawn = std::get<sketch::Sketch>(read);
    if (auto found = sketch::problem(drawn))
        return Refusal{"The sketch cannot be solved: " + *found};
    if (auto refused = attachment_problem(before, args))
        return *refused;
    const auto solved = sketch::solve(drawn);
    return with_part(before, text(args, "part"), [&](Applied &result, std::size_t i) {
        const auto number = next_number(result.model, "sketch");
        Feature feature{"sketch-" + number, "sketch", "Sketch " + number,
                        sketch::to_json(solved.status == sketch::Status::solved ? solved.sketch : drawn)};
        for (const char *name : {"attachment", "onto"})
            if (const auto *value = args.member(name))
                feature.params.emplace(name, *value);
        result.name = feature.name;
        append(result, i, std::move(feature));
    });
}

/** Puts a sketch on another plane or face. Its entities and constraints stay as they are (R-SKT-006 C5). */
Outcome attach_sketch(const Model &before, const json::Value &args) {
    const auto sketch = feature_of(before, text(args, "feature"));
    if (sketch && sketch->type != "sketch")
        return Refusal{"`args.feature` is not a sketch: " + sketch->id};
    if (sketch && (is_turning(*sketch) || args.member("attachment")->member("blank")))
        return Refusal{"A turning profile stays on the axis of its blank."};
    if (sketch && !assembly::joint_of_sketch(*sketch).empty())
        return Refusal{sketch->name + " stays where the two parts of its joint meet."};
    if (auto refused = attachment_problem(before, args))
        return *refused;
    return with_feature(before, text(args, "feature"), [&](Applied &, auto &features, std::size_t i) {
        replace(features[i], [&](Feature &feature) {
            feature.params.erase("lastPlane");
            feature.params.insert_or_assign("attachment", *args.member("attachment"));
            if (const auto placement = feature.params.find("placement"); placement != feature.params.end())
                if (const auto *fields = placement->second.as<json::Object>()) { // a placed copy notes its face (R-SKT-039 C5)
                    auto moved = *fields;
                    moved.insert_or_assign("face", *args.member("attachment"));
                    placement->second = json::Value{std::move(moved)};
                }
        });
    });
}

} // namespace

std::vector<Command> commands() {
    std::vector<Command> all{{"add_sketch", &add_sketch, &add_sketch_needs_bodies}, {"attach_sketch", &attach_sketch, &attached_to_a_face}};
    for (const auto &command : projection_commands())
        all.push_back(command);
    for (const auto &command : named_feature_commands())
        all.push_back(command);
    for (const auto &command : link_commands())
        all.push_back(command);
    for (const auto &command : copy_commands())
        all.push_back(command);
    for (const auto &command : overlay_commands())
        all.push_back(command);
    return all;
}

} // namespace core::attach
