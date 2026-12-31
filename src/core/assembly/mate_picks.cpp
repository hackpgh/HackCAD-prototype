#include "core/assembly/mate_picks.h"

#include "core/assembly/mate_commands.h"
#include "core/assembly/mate_frames.h"

#include <optional>
#include <string>
#include <utility>
#include <variant>

namespace assembly {

using core::Model;
using solver::Type;
using State = naming::Outcome::State;

std::string text_in(const json::Value &args, const char *name) {
    const auto *given = args.member(name);
    return given ? *given->as<std::string>() : std::string();
}

std::variant<Picked, Clash> picked(const Model &model, const core::attach::Bodies &bodies, const std::string &parent, Type type, const json::Value &pick,
                                   const char *field, bool &unsuited) {
    Picked result;
    result.end.place = text_in(pick, "place");
    const auto there = reached(model, parent, result.end.place);
    if (!there)
        return missing(field, result.end.place);
    result.source = there->instance->source;
    result.in_body = there->in_body;
    result.body = motion_of(find(model, result.end.body())->at);
    if (pick.member("on"))
        result.end.on = text_in(pick, "on");
    const auto kind = part_named(result.end.on);
    if (!kind)
        return result;
    const auto name = core::attach::part_name_from(pick.member("name"));
    if (!name)
        return Clash{"`args." + std::string(field) + "` says no name of what was picked."};
    const auto *part = core::attach::part_of(model, name->feature);
    if (!part || part->id != result.source)
        return Clash{"What was picked is not on " + there->instance->name + "."};
    const auto body = bodies(name->feature);
    if (!body)
        return Clash{there->instance->name + " has no shape to join."};
    const auto outcome = body->find(*kind, *name);
    if (outcome.state != State::found)
        return Clash{"What was picked on " + there->instance->name + " is no longer there. Pick it again."};
    auto found = found_on(*body, *kind, outcome.numbers.front());
    found = found ? suited(type, std::move(*found)) : std::nullopt;
    if (!found) {
        unsuited = true;
        return result;
    }
    result.end.name = *name;
    result.end.name.seen = body->looks(*kind, outcome.numbers, name->path);
    result.end.sort = found->sort;
    result.end.frame = found->frame;
    result.centred = found->centred;
    return result;
}

} // namespace assembly
