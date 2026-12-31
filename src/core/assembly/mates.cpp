#include "core/assembly/mates.h"

#include "core/assembly/instances.h"
#include "core/assembly/motion_links.h"
#include "core/command_support.h"
#include "core/json.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace assembly {
namespace {

using core::Model;

constexpr double UNMOVED = 1e-7; ///< mm and degrees: what lies closer is the same place, so that solving again changes nothing.

std::vector<std::string> split(const std::string &place) {
    std::vector<std::string> ids;
    for (std::size_t from = 0; from <= place.size();) {
        const auto to = std::min(place.find('/', from), place.size());
        ids.push_back(place.substr(from, to - from));
        from = to + 1;
    }
    return ids;
}
std::string join(const std::vector<std::string> &ids) {
    std::string place;
    for (const auto &id : ids)
        place += (place.empty() ? "" : "/") + id;
    return place;
}

/** The instances of a model by their ID, for when many are asked for. */
using ById = std::map<std::string_view, const Instance *, std::less<>>;
ById by_id(const Model &model) {
    ById all;
    for (const auto &one : model.instances)
        all.emplace(one->id, one.get());
    return all;
}

struct Way {
    const Instance *last = nullptr; ///< Null when the place leads nowhere.
    kernel::Motion in_body;
};
Way way(const ById &all, std::string parent, const std::string &place) {
    Way result;
    for (std::size_t from = 0; from <= place.size();) {
        const auto to = std::min(place.find('/', from), place.size());
        const auto found = all.find(std::string_view(place).substr(from, to - from));
        if (found == all.end() || found->second->parent != parent || (to < place.size() && found->second->kind != "assembly"))
            return {};
        result.last = found->second;
        if (from > 0)
            result.in_body = kernel::then(motion_of(result.last->at), result.in_body);
        parent = result.last->source;
        from = to + 1;
    }
    return result;
}

solver::Range range_of(const Limits &limits) {
    solver::Range range;
    if (limits.lowest)
        range.lowest = limits.lowest->value;
    if (limits.highest)
        range.highest = std::max(limits.highest->value, limits.lowest ? range.lowest : limits.highest->value);
    return range;
}

bool same_place(const kernel::Motion &a, const kernel::Motion &b) {
    for (std::size_t i = 0; i < a.turn.size(); ++i)
        if (std::abs(a.turn[i] - b.turn[i]) > UNMOVED / 100)
            return false;
    return std::abs(a.shift.x - b.shift.x) <= UNMOVED && std::abs(a.shift.y - b.shift.y) <= UNMOVED && std::abs(a.shift.z - b.shift.z) <= UNMOVED;
}

/** The joints that contradict each other, as people read it (R-ASM-004 C5). */
Clash clash_of(const Model &model, const Held &held, std::size_t newest) {
    Clash clash{"These joints contradict each other, so nothing was moved: "};
    const auto set = solver::contradiction(held.assembly, newest);
    for (std::size_t i = 0; i < set.size(); ++i) {
        const auto &id = held.mates[set[i]];
        clash.reason += (i == 0 ? "" : i + 1 == set.size() ? " and " : ", ") + words(model, *find_mate(model, id));
        clash.mates.push_back(id);
    }
    clash.reason += ".";
    if (set.empty())
        clash.reason = "The joints cannot all be held together, so nothing was moved.";
    return clash;
}

/** Changes every joint of a model; one for which nothing comes back is taken out. */
void change_mates(Model &model, const std::function<std::optional<Mate>(const Mate &)> &edit) {
    std::vector<std::shared_ptr<const Mate>> kept;
    for (const auto &mate : model.mates)
        if (auto changed = edit(*mate))
            kept.push_back(json::write(to_json(*changed)) == json::write(to_json(*mate)) ? mate : std::make_shared<const Mate>(std::move(*changed)));
    model.mates = std::move(kept);
}

/** Puts a joint into the innermost sub-assembly that has both ends; nothing when they are one part, or one contains the other. */
std::optional<Mate> inwards(const Model &model, Mate mate) {
    auto still = split(mate.still.place), moving = split(mate.moving.place);
    while (still.front() == moving.front()) {
        const auto around = find(model, still.front());
        if (!around || still.size() == 1 || moving.size() == 1)
            return std::nullopt;
        mate.parent = around->source;
        still.erase(still.begin());
        moving.erase(moving.begin());
    }
    mate.still.place = join(still);
    mate.moving.place = join(moving);
    return mate;
}

} // namespace

std::shared_ptr<const Mate> find_mate(const Model &model, std::string_view id) {
    const auto found = std::ranges::find_if(model.mates, [id](const auto &one) { return one->id == id; });
    return found == model.mates.end() ? nullptr : *found;
}

std::optional<Reached> reached(const Model &model, const std::string &parent, const std::string &place) {
    const auto found = way(by_id(model), parent, place);
    if (!found.last)
        return std::nullopt;
    return Reached{find(model, found.last->id), found.in_body};
}

std::string still_in(const Model &model, const std::string &parent) {
    const Instance *first = nullptr;
    for (const auto &one : model.instances) {
        if (one->parent != parent)
            continue;
        if (one->grounded)
            return one->id;
        first = first ? first : one.get();
    }
    return first ? first->id : std::string();
}

std::optional<std::size_t> Held::body(std::string_view id) const {
    const auto found = std::ranges::find(bodies, id);
    return found == bodies.end() ? std::nullopt : std::optional(static_cast<std::size_t>(std::distance(bodies.begin(), found)));
}
std::optional<std::size_t> Held::link(std::string_view id) const {
    const auto found = std::ranges::find(mates, id);
    return found == mates.end() ? std::nullopt : std::optional(static_cast<std::size_t>(std::distance(mates.begin(), found)));
}

Held held(const Model &model, const std::string &parent) {
    Held result;
    const auto all = by_id(model);
    std::map<std::string_view, std::size_t, std::less<>> places;
    for (const auto &one : model.instances)
        if (one->parent == parent) {
            places.emplace(one->id, result.bodies.size());
            result.bodies.push_back(one->id);
            result.assembly.bodies.push_back(motion_of(one->at));
        }
    const auto still = places.find(still_in(model, parent));
    result.assembly.still = still == places.end() ? 0 : still->second;
    for (const auto &mate : model.mates) {
        if (mate->parent != parent)
            continue;
        const auto one = way(all, parent, mate->still.place), other = way(all, parent, mate->moving.place);
        if (!one.last || !other.last || mate->still.body() == mate->moving.body())
            continue;
        solver::Link link{.still = places.find(mate->still.body())->second,
                          .moving = places.find(mate->moving.body())->second,
                          .type = mate->type,
                          .on_still = kernel::then(motion_of(mate->still.frame), one.in_body),
                          .on_moving = kernel::then(back(motion_of(mate->offset)), kernel::then(motion_of(mate->moving.frame), other.in_body)),
                          .pivot = {},
                          .ranges = {},
                          .values = mate->values};
        if (mate->type == solver::Type::planar)
            link.pivot = {mate->offset[9], mate->offset[10], 0};
        std::ranges::transform(mate->limits, link.ranges.begin(), &range_of);
        result.assembly.links.push_back(link);
        result.mates.push_back(mate->id);
    }
    result.assembly.ratios = ratios(model, result, parent);
    return result;
}

std::vector<std::string> jointed(const Model &model) {
    std::vector<std::string> all;
    for (const auto &mate : model.mates)
        if (std::ranges::find(all, mate->parent) == all.end())
            all.push_back(mate->parent);
    return all;
}

void put_body(core::Model &model, const std::string &id, const kernel::Motion &at) {
    for (auto &one : model.instances)
        if (one->id == id) {
            auto moved = *one;
            moved.at = at_of(at);
            one = std::make_shared<const Instance>(std::move(moved));
        }
}

void put(Model &model, const Held &held, const solver::Solved &solved) {
    std::map<std::string_view, std::size_t, std::less<>> bodies, links;
    for (std::size_t i = 0; i < held.bodies.size(); ++i)
        bodies.emplace(held.bodies[i], i);
    for (std::size_t i = 0; i < held.mates.size(); ++i)
        links.emplace(held.mates[i], i);
    for (auto &one : model.instances)
        if (const auto at = bodies.find(one->id); at != bodies.end() && !same_place(motion_of(one->at), solved.bodies[at->second])) {
            auto moved = *one;
            moved.at = at_of(solved.bodies[at->second]);
            one = std::make_shared<const Instance>(std::move(moved));
        }
    for (auto &mate : model.mates)
        if (const auto at = links.find(mate->id); at != links.end()) {
            const auto &now = solved.values[at->second];
            if (std::ranges::equal(now, mate->values, [](double a, double b) { return std::abs(a - b) <= UNMOVED; }))
                continue;
            auto moved = *mate;
            moved.values = now;
            mate = std::make_shared<const Mate>(std::move(moved));
        }
}

std::optional<Clash> solve(Model &model, const std::string &parent, std::string_view newest) {
    auto there = held(model, parent);
    if (there.mates.empty())
        return std::nullopt;
    auto solved = solver::settle(there.assembly);
    const bool loosened = !solved.holds && !there.assembly.ratios.empty();
    if (loosened) { // a changed model comes before a link, which then goes on from where the parts are
        there.assembly.ratios.clear();
        solved = solver::settle(there.assembly);
    }
    if (!solved.holds)
        return clash_of(model, there, there.link(newest).value_or(there.mates.size() - 1));
    put(model, there, solved);
    if (loosened)
        hold_where_they_stand(model, parent);
    return std::nullopt;
}

std::optional<Clash> move(Model &model, const std::vector<std::string> &ids, const kernel::Motion &by, const std::optional<kernel::Vec3> &grip) {
    const auto moves = [&](std::string_view id) { return std::ranges::find(ids, id) != ids.end(); };
    std::erase_if(model.mates, [&](const auto &mate) { return mate->automatic && moves(mate->moving.body()) && !moves(mate->still.body()); });
    const auto parent = find(model, ids.front())->parent;
    const auto there = held(model, parent);
    if (there.mates.empty()) {
        for (auto &one : model.instances)
            if (moves(one->id)) {
                auto moved = *one;
                moved.at = at_of(kernel::then(motion_of(one->at), by));
                one = std::make_shared<const Instance>(std::move(moved));
            }
        return std::nullopt;
    }
    const auto roots = solver::roots(there.assembly);
    auto start = there.assembly;
    std::vector<solver::Pull> pulls;
    for (std::size_t i = 0; i < there.bodies.size(); ++i) {
        if (moves(there.bodies[roots[i]])) { // the one that this one is reckoned from is moved, so all go along
            start.bodies[i] = kernel::then(there.assembly.bodies[i], by);
            continue;
        }
        if (!moves(there.bodies[i]))
            continue;
        const auto &at = there.assembly.bodies[i];
        const auto pull = [&](const kernel::Vec3 &point) { pulls.push_back({.body = i, .point = point, .to = kernel::applied(by, kernel::applied(at, point))}); };
        if (grip) {
            pull(kernel::applied(back(at), *grip));
        } else {
            for (const kernel::Vec3 point : {kernel::Vec3{0, 0, 0}, kernel::Vec3{100, 0, 0}, kernel::Vec3{0, 100, 0}})
                pull(point);
        }
    }
    const auto solved = pulls.empty() ? solver::settle(start) : solver::pull(start, pulls);
    if (!solved.holds)
        return clash_of(model, there, there.mates.size() - 1);
    put(model, there, solved);
    return std::nullopt;
}

std::string name_at(const Model &model, const std::string &place) {
    const auto id = place.substr(place.rfind('/') + 1);
    const auto one = find(model, id);
    return one ? one->name : id;
}

std::string pair_words(const Model &model, const Mate &mate) { return name_at(model, mate.moving.place) + " on " + name_at(model, mate.still.place); }
std::string words(const Model &model, const Mate &mate) { return said(mate.type) + ": " + pair_words(model, mate); }

void settle(const Model &before, Model &after) {
    settle_links(before, after);
    if (after.mates.empty())
        return;
    if (before.instances == after.instances && before.mates == after.mates && before.links == after.links)
        return;
    for (const auto &parent : jointed(after))
        solve(after, parent); // joints that no longer hold leave every part at its last place; the view says which they are
}

std::string value_words(const Model &model, std::string_view freedom, double value) {
    return solver::is_turn(freedom) ? stock::decimals(value) + "\xC2\xB0" : stock::length_text(value, model.units);
}

std::vector<std::string> notices(const Model &before, const Model &after) {
    std::vector<std::string> all;
    if (before.mates == after.mates)
        return all;
    for (const auto &mate : after.mates) {
        const auto was = find_mate(before, mate->id);
        if (!was || was == mate || was->type != mate->type)
            continue;
        const auto &names = solver::freedoms(mate->type);
        for (std::size_t i = 0; i < names.size(); ++i) {
            const auto old_range = range_of(was->limits[i]), range = range_of(mate->limits[i]);
            if (old_range.lowest == range.lowest && old_range.highest == range.highest)
                continue;
            const double value = was->values[i];
            if (value >= range.lowest - UNMOVED && value <= range.highest + UNMOVED)
                continue;
            const auto now = mate->values[i];
            all.push_back(name_at(after, mate->moving.place) + " was outside its new limits and moved to " + value_words(after, names[i], now) + ".");
        }
    }
    return all;
}

void sweep_mates(Model &model) {
    if (model.mates.empty())
        return;
    const auto all = by_id(model);
    std::erase_if(model.mates, [&](const auto &mate) {
        return !way(all, mate->parent, mate->still.place).last || !way(all, mate->parent, mate->moving.place).last || mate->still.body() == mate->moving.body();
    });
}

void mates_grouped(Model &model, const std::vector<std::string> &ids, const std::string &placed) {
    change_mates(model, [&](const Mate &mate) {
        auto changed = mate;
        for (auto *end : {&changed.still, &changed.moving}) {
            std::vector<std::string> longer;
            for (auto &id : split(end->place)) {
                if (std::ranges::find(ids, id) != ids.end())
                    longer.push_back(placed);
                longer.push_back(std::move(id));
            }
            end->place = join(longer);
        }
        return inwards(model, std::move(changed));
    });
}

void mates_dissolved(Model &model, const Model &before, const Instance &group, const std::map<std::string, std::string> &became) {
    const auto now = [&](const std::string &id) {
        const auto found = became.find(id);
        return found == became.end() ? id : found->second;
    };
    const auto first = std::ranges::find_if(before.instances, [&](const auto &one) { return one->parent == group.source; });
    // A joint that held the sub-assembly as a whole holds its first member, which stays where it is to the others.
    change_mates(model, [&](const Mate &mate) -> std::optional<Mate> {
        auto changed = mate;
        for (auto *end : {&changed.still, &changed.moving}) {
            auto ids = split(end->place);
            for (std::size_t i = 0; i < ids.size(); ++i) {
                if (ids[i] != group.id)
                    continue;
                if (i + 1 == ids.size()) {
                    if (first == before.instances.end())
                        return std::nullopt;
                    end->frame = at_of(kernel::then(motion_of(end->frame), back(motion_of((*first)->at))));
                    ids[i] = now((*first)->id);
                } else {
                    ids.erase(ids.begin() + static_cast<std::ptrdiff_t>(i));
                    ids[i] = now(ids[i]);
                }
            }
            end->place = join(ids);
        }
        return changed;
    });
    const bool elsewhere = !became.empty();
    std::vector<std::shared_ptr<const Mate>> copies;
    std::map<std::string, std::string> renamed;
    for (auto &mate : model.mates) {
        if (mate->parent != group.source)
            continue;
        auto moved = *mate;
        moved.parent = group.parent;
        for (auto *end : {&moved.still, &moved.moving}) {
            auto ids = split(end->place);
            ids.front() = now(ids.front());
            end->place = join(ids);
        }
        if (elsewhere) {
            moved.id = "mate-" + core::command_support::next_number(model, "mate");
            renamed.emplace(mate->id, moved.id);
            copies.push_back(std::make_shared<const Mate>(std::move(moved)));
        } else {
            mate = std::make_shared<const Mate>(std::move(moved));
        }
    }
    model.mates.insert(model.mates.end(), copies.begin(), copies.end());
    copy_links(model, renamed, became);
}

void mates_regrouped(Model &model, const Model &before, const std::vector<std::string> &ids, const std::string &from, const std::string &into) {
    const auto old_way = from.empty() ? std::vector<std::string>() : split(from);
    const auto new_way = into.empty() ? std::vector<std::string>() : split(into);
    std::vector<std::string> around{{}}; // the sub-assemblies on the way, that of the project first
    for (const auto &id : old_way)
        around.push_back(find(before, id)->source);
    change_mates(model, [&](const Mate &mate) -> std::optional<Mate> {
        const auto touches = [&](const End &end) {
            return std::ranges::any_of(split(end.place), [&](const auto &id) { return std::ranges::find(ids, id) != ids.end(); });
        };
        if (!touches(mate.still) && !touches(mate.moving))
            return mate;
        const auto level = std::ranges::find(around, mate.parent);
        if (level == around.end())
            return std::nullopt; // it was made from another place where the same sub-assembly stands
        const auto depth = std::distance(around.begin(), level);
        auto changed = mate;
        changed.parent.clear();
        for (auto *end : {&changed.still, &changed.moving}) {
            std::vector<std::string> full(old_way.begin(), old_way.begin() + depth);
            for (auto &id : split(end->place))
                full.push_back(std::move(id));
            if (full.size() > old_way.size() && std::ranges::find(ids, full[old_way.size()]) != ids.end() &&
                std::equal(old_way.begin(), old_way.end(), full.begin())) {
                full.erase(full.begin(), full.begin() + static_cast<std::ptrdiff_t>(old_way.size()));
                full.insert(full.begin(), new_way.begin(), new_way.end());
            }
            end->place = join(full);
        }
        return inwards(model, std::move(changed));
    });
    sweep_mates(model);
}

} // namespace assembly
