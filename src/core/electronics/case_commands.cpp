#include "core/electronics/case_commands.h"

#include "core/attach/body.h"
#include "core/command_support.h"
#include "core/electronics/case_links.h"
#include "core/electronics/change_layout.h"
#include "core/json_fields.h"
#include "core/kernel/measure.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using Outcome = std::variant<Applied, Refusal>;
using json_fields::text_of;
using State = naming::Outcome::State;

/** Changes the links of the part that `args.part` names; `change(result, placement)` returns why not. */
template <typename Change> Outcome with_part(const Model &before, const json::Value &args, Change change) {
    const auto name = text_of(args, "part");
    return change_layout(before, args, Boards::milled, name, [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        const auto found = std::ranges::find(layout.placements, name, &Placement::part);
        if (found == layout.placements.end())
            return Refusal{name + " is not on the board."};
        return change(result, *found);
    });
}

/** The link that is meant: to the opening that is named, or the only one. */
std::variant<CaseLink *, Refusal> link_of(Placement &placement, const json::Value &args) {
    const auto asked = attach::part_name_from(args.member("opening"));
    auto &links = placement.case_links;
    if (!asked && links.size() == 1)
        return &links.front();
    const auto found = std::ranges::find_if(links, [&](const CaseLink &one) { return asked ? one.opening.path == asked->path && one.opening.feature == asked->feature : one.drives; });
    if (found == links.end())
        return Refusal{links.empty() ? placement.part + " is not tied to an opening in the case." : "Name the opening that is meant: " + placement.part + " has several."};
    return &*found;
}

Outcome place_from_case(const Model &before, const json::Value &args) {
    return with_part(before, args, [&](Applied &result, Placement &placement) -> std::optional<Refusal> {
        const auto name = attach::part_name_from(args.member("opening"));
        const auto bodies = attach::bodies_of(before);
        const auto body = name ? bodies(name->feature) : nullptr;
        const auto outcome = body ? body->find(kernel::Part::edge, *name) : naming::Outcome{};
        const auto opening = outcome.state == State::found ? kernel::opening_of(body->shape(), outcome.numbers.front()) : std::nullopt;
        if (!opening)
            return Refusal{"There is no opening in the case where you clicked. Pick one that lights up."};
        if (std::abs(std::abs(opening->normal.z) - 1) > 1e-6)
            return Refusal{"This opening does not face the board. Pick one in a wall that is parallel to the board."};
        const auto part = placed_part(before, placement);
        if (!part)
            return Refusal{placement.part + " has no footprint to place."};
        CaseLink link{.opening = *name, .drives = true};
        link.opening.seen = body->looks(kernel::Part::edge, outcome.numbers, name->path);
        const auto looks = kernel::looks(body->shape(), kernel::Part::edge, outcome.numbers);
        const auto all = kernel::flat_openings(body->shape(), {0, 0, 1});
        link.round = looks && all && std::ranges::any_of(*all, [&](const kernel::FlatOpening &one) {
            return one.round && std::ranges::find(one.edges, outcome.numbers.front()) != one.edges.end();
        });
        const auto middle = middle_of(*part, link.round);
        placement.spot->at.x += opening->centre.x - middle.x;
        placement.spot->at.y += opening->centre.y - middle.y;
        std::erase_if(placement.case_links, [&](const CaseLink &one) { return one.drives || (one.opening.feature == name->feature && one.opening.path == name->path); });
        placement.case_links.push_back(std::move(link));
        result.name = placement.part;
        return std::nullopt;
    });
}

Outcome reverse_case_link(const Model &before, const json::Value &args) {
    return with_part(before, args, [&](Applied & /*result*/, Placement &placement) -> std::optional<Refusal> {
        const auto found = link_of(placement, args);
        if (const auto *refusal = std::get_if<Refusal>(&found))
            return *refusal;
        auto &link = *std::get<CaseLink *>(found);
        if (!link.drives) {
            if (const auto *other = placed_by(placement)) {
                const auto cutter = cutter_of(before, other->opening.path);
                return Refusal{placement.part + " takes its place from " + (cutter ? cutter->name : "another opening") + " already. Turn that round or end it first."};
            }
            link.drives = true;
            return std::nullopt;
        }
        const auto sketch = moved_by_part(before, link);
        if (const auto *reason = std::get_if<std::string>(&sketch)) {
            const auto cutter = cutter_of(before, link.opening.path);
            return Refusal{(cutter && cutter->type == "board_cutouts" ? "drive_cycle: " : "") + *reason};
        }
        const auto &its = std::get<std::shared_ptr<const Feature>>(sketch);
        for (const auto &layout : before.layouts)
            for (const auto &other : layout->placements)
                for (const auto &one : other.case_links) {
                    if (one.drives)
                        continue;
                    const auto moved = moved_by_part(before, one);
                    const auto *same = std::get_if<std::shared_ptr<const Feature>>(&moved);
                    if (same && (*same)->id == its->id)
                        return Refusal{other.part + " moves this opening already. Only one part can."};
                }
        link.drives = false;
        return std::nullopt;
    });
}

Outcome drop_case_link(const Model &before, const json::Value &args) {
    return with_part(before, args, [&](Applied & /*result*/, Placement &placement) -> std::optional<Refusal> {
        const auto found = link_of(placement, args);
        if (const auto *refusal = std::get_if<Refusal>(&found))
            return *refusal;
        placement.case_links.erase(placement.case_links.begin() + (std::get<CaseLink *>(found) - placement.case_links.data()));
        return std::nullopt;
    });
}

Outcome settle_case_links(const Model &before, const json::Value & /*args*/) {
    Applied result{before, "Place from case"};
    result.follows = true;
    auto read = links_read_again(before);
    result.model.layouts = std::move(read.layouts);
    result.model.parts = std::move(read.parts);
    return result;
}

} // namespace

std::vector<Command> case_commands() {
    return {{"place_from_case", &place_from_case, &always_needs_bodies},
            {"reverse_case_link", &reverse_case_link, &always_needs_bodies},
            {"drop_case_link", &drop_case_link, &always_needs_bodies},
            {"settle_case_links", &settle_case_links, &always_needs_bodies}};
}

} // namespace core::electronics
