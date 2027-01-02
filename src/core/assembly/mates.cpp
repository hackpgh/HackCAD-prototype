#include "core/assembly/mates.h"

#include "core/assembly/instances.h"
#include "core/assembly/motion_links.h"
#include "core/assembly/motion_study.h"
#include "core/assembly/placing_rules.h"
#include "core/assembly/shelf_parts.h"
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
/** @param find gives the instance with an ID, or null */
template <class Find> Way way_by(const Find &find, std::string parent, const std::string &place) {
    Way result;
    for (std::size_t from = 0; from <= place.size();) {
        const auto to = std::min(place.find('/', from), place.size());
        const Instance *found = find(std::string_view(place).substr(from, to - from));
        if (!found || found->parent != parent || (to < place.size() && found->kind != "assembly"))
            return {};
        result.last = found;
        if (from > 0)
            result.in_body = kernel::then(motion_of(result.last->at), result.in_body);
        parent = result.last->source;
        from = to + 1;
    }
    return result;
}
Way way(const ById &all, const std::string &parent, const std::string &place) {
    const auto in_all = [&](std::string_view id) {
        const auto found = all.find(id);
        return found == all.end() ? nullptr : found->second;
    };
    return way_by(in_all, parent, place);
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

/** The joints and placings that contradict each other, as people read it (R-ASM-004 C5, R-ASM-011 C7). `newest` counts links, then rules. */
Clash clash_of(const Model &model, const Held &held, std::size_t newest) {
    Clash clash{"The joints cannot all be held together, so nothing was moved."};
    std::vector<std::string> names;
    for (const auto one : solver::contradiction(held.assembly, newest)) {
        const auto links = held.assembly.links.size();
        const bool joint = one < held.mates.size();
        const auto &id = joint ? held.mates[one] : one < links ? held.by[one - held.mates.size()] : held.placings[one - links];
        auto &list = joint ? clash.mates : clash.placings;
        if (std::ranges::find(list, id) != list.end())
            continue;
        list.push_back(id);
        names.push_back(joint ? words(model, *find_mate(model, id)) : quoted(model, *find_placing(model, id)));
    }
    if (!clash.placings.empty())
        clash.reason = listed(names) + (names.size() == 1 ? " cannot be reached from here" : " contradict each other") + ", so nothing was moved.";
    else if (!clash.mates.empty())
        clash.reason = "These joints contradict each other, so nothing was moved: " + listed(names) + ".";
    else if (!held.placings.empty())
        clash.reason = "The constraints and joints cannot all be held together, so nothing was moved.";
    return clash;
}

/** The number of what came last, as clash_of() counts; the last of all when it is not there. */
std::size_t number_of(const Held &held, std::string_view newest) {
    if (const auto mate = held.link(newest))
        return *mate;
    const auto links = held.assembly.links.size();
    const auto placing = std::ranges::find(held.placings, newest);
    if (placing != held.placings.end())
        return links + static_cast<std::size_t>(std::distance(held.placings.begin(), placing));
    return held.placings.empty() ? held.mates.size() - 1 : links + held.placings.size() - 1;
}

std::vector<End *> ends_of(Mate &mate) { return {&mate.still, &mate.moving}; }
std::vector<End *> ends_of(Placing &placing) {
    std::vector<End *> all;
    for (auto &spot : placing.ends)
        all.push_back(&spot.end);
    return all;
}
std::string kind_word(const Mate &) { return "mate"; }
std::string kind_word(const Placing &) { return "placing"; }

/** Changes every joint, or every placing; one for which nothing comes back is taken out. */
template <class Kind, class Edit> void change_each(std::vector<std::shared_ptr<const Kind>> &all, const Edit &edit) {
    std::vector<std::shared_ptr<const Kind>> kept;
    for (const auto &one : all)
        if (std::optional<Kind> changed = edit(*one))
            kept.push_back(json::write(to_json(*changed)) == json::write(to_json(*one)) ? one : std::make_shared<const Kind>(std::move(*changed)));
    all = std::move(kept);
}
/** The same edit for both. */
template <class Edit> void change_all(Model &model, const Edit &edit) {
    change_each(model.mates, edit);
    change_each(model.placings, edit);
}

/** Puts a joint or a placing into the innermost sub-assembly that has all its ends; nothing when they are one part, or one contains another. */
template <class Kind> std::optional<Kind> inwards(const Model &model, Kind one) {
    std::vector<std::vector<std::string>> ways;
    for (const auto *end : ends_of(one))
        ways.push_back(split(end->place));
    while (std::ranges::all_of(ways, [&](const auto &way) { return way.front() == ways.front().front(); })) {
        const auto around = find(model, ways.front().front());
        if (!around || std::ranges::any_of(ways, [](const auto &way) { return way.size() == 1; }))
            return std::nullopt;
        one.parent = around->source;
        for (auto &way : ways)
            way.erase(way.begin());
    }
    const auto ends = ends_of(one);
    for (std::size_t i = 0; i < ends.size(); ++i)
        ends[i]->place = join(ways[i]);
    return one;
}

/** An end that held a sub-assembly as a whole goes on with its first member, which stands at `first` in it. */
void hold_first(Mate &mate, const End &end, const kernel::Motion &first) {
    auto &its = &end == &mate.still ? mate.still : mate.moving;
    its.frame = at_of(kernel::then(motion_of(its.frame), back(first)));
}
void hold_first(Placing &placing, const End &end, const kernel::Motion &first) {
    auto &base = placing.ends[placing.base()];
    for (auto &spot : placing.ends)
        if (&spot.end == &end) {
            spot.end.frame = at_of(kernel::then(motion_of(spot.end.frame), back(first)));
            spot.end.sort = Sort::point; // the middle of what is no longer one part
            spot.seat = at_of(kernel::then(first, motion_of(spot.seat)));
        }
    if (&base.end != &end)
        return;
    for (auto &spot : placing.ends)
        spot.seat = at_of(kernel::then(motion_of(spot.seat), back(first)));
    auto plane = kernel::then(motion_of(placing.plane), back(first));
    plane.shift = {};
    placing.plane = at_of(plane);
}

/** Those of a sub-assembly go to the one around it. With `copied` they stay as well, and the new ones get IDs of their own. */
template <class Kind, class Now>
std::map<std::string, std::string> outwards(Model &model, std::vector<std::shared_ptr<const Kind>> &all, const Instance &group, const Now &now, bool copied) {
    std::map<std::string, std::string> renamed;
    std::vector<std::shared_ptr<const Kind>> copies;
    for (auto &one : all) {
        if (one->parent != group.source)
            continue;
        auto moved = *one;
        moved.parent = group.parent;
        for (auto *end : ends_of(moved)) {
            auto ids = split(end->place);
            ids.front() = now(ids.front());
            end->place = join(ids);
        }
        if (!copied) {
            one = std::make_shared<const Kind>(std::move(moved));
            continue;
        }
        const auto kind = kind_word(moved);
        moved.id = kind + "-" + core::command_support::next_number(model, kind);
        renamed.emplace(one->id, moved.id);
        copies.push_back(std::make_shared<const Kind>(std::move(moved)));
    }
    all.insert(all.end(), copies.begin(), copies.end());
    return renamed;
}

} // namespace

std::shared_ptr<const Mate> find_mate(const Model &model, std::string_view id) {
    const auto found = std::ranges::find_if(model.mates, [id](const auto &one) { return one->id == id; });
    return found == model.mates.end() ? nullptr : *found;
}

std::optional<Reached> reached(const Model &model, const std::string &parent, const std::string &place) {
    std::shared_ptr<const Instance> last;
    const auto found = way_by([&](std::string_view id) { return (last = find(model, id)).get(); }, parent, place);
    return found.last ? std::optional(Reached{std::move(last), found.in_body}) : std::nullopt;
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
    hold_placings(model, parent, result);
    return result;
}

std::vector<std::string> jointed(const Model &model) {
    std::vector<std::string> all;
    for (const auto &mate : model.mates)
        if (std::ranges::find(all, mate->parent) == all.end())
            all.push_back(mate->parent);
    for (const auto &placing : model.placings)
        if (std::ranges::find(all, placing->parent) == all.end())
            all.push_back(placing->parent);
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
    if (!held.placings.empty())
        note_depths(model, find(model, held.bodies.front())->parent);
}

std::optional<Clash> solve(Model &model, const std::string &parent, std::string_view newest) {
    auto there = held(model, parent);
    if (there.assembly.links.empty())
        return std::nullopt;
    auto unturned = there.assembly;
    auto solved = hold_turns(model, there, unturned) ? solver::settle(unturned) : solver::Solved{.holds = false, .bodies = {}, .values = {}};
    if (!solved.holds)
        solved = solver::settle(there.assembly);
    const bool loosened = !solved.holds && !there.assembly.ratios.empty();
    if (loosened) { // a changed model comes before a link, which then goes on from where the parts are
        there.assembly.ratios.clear();
        solved = solver::settle(there.assembly);
    }
    if (!solved.holds)
        return clash_of(model, there, number_of(there, newest));
    put(model, there, solved);
    if (loosened)
        hold_where_they_stand(model, parent);
    return std::nullopt;
}

std::optional<Clash> move(Model &model, const std::vector<std::string> &ids, const kernel::Motion &by, const std::optional<kernel::Vec3> &grip) {
    const auto moves = [&](std::string_view id) { return std::ranges::find(ids, id) != ids.end(); };
    std::erase_if(model.mates, [&](const auto &mate) { return mate->automatic && moves(mate->moving.body()) && !moves(mate->still.body()); });
    const auto parent = find(model, ids.front())->parent;
    if (!grip)
        shift_depths(model, ids, by.shift);
    const auto there = held(model, parent);
    if (there.assembly.links.empty()) {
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
    std::vector<bool> joined(there.bodies.size()); // what only placings hold keeps its turn while it is dragged
    for (std::size_t i = 0; i < there.mates.size(); ++i)
        joined[start.links[i].still] = joined[start.links[i].moving] = true;
    for (std::size_t i = 0; i < there.bodies.size(); ++i) {
        if (moves(there.bodies[roots[i]])) { // the one that this one is reckoned from is moved, so all go along
            start.bodies[i] = kernel::then(there.assembly.bodies[i], by);
            continue;
        }
        if (!moves(there.bodies[i]))
            continue;
        const auto &at = there.assembly.bodies[i];
        const auto pull = [&](const kernel::Vec3 &point) { pulls.push_back({.body = i, .point = point, .to = kernel::applied(by, kernel::applied(at, point))}); };
        if (grip && joined[i]) {
            pull(kernel::applied(back(at), *grip));
        } else {
            // Evenly round the point that a placing holds, so that it slides along rather than turns about its corner.
            const auto by_placing = joined[i] ? std::nullopt : held_by(model, parent, there.bodies[i]);
            const auto middle = by_placing ? kernel::applied(back(at), by_placing->at) : kernel::Vec3{100.0 / 3, 100.0 / 3, 0};
            for (const auto &[x, y] : {std::pair{-100.0 / 3, -100.0 / 3}, std::pair{200.0 / 3, -100.0 / 3}, std::pair{-100.0 / 3, 200.0 / 3}})
                pull({middle.x + x, middle.y + y, middle.z});
        }
    }
    const auto solved = pulls.empty() ? solver::settle(start) : solver::pull(start, pulls);
    if (!solved.holds)
        return clash_of(model, there, number_of(there, {}));
    put(model, there, solved);
    return std::nullopt;
}

std::optional<Clash> disagreement(const Model &model, const std::string &parent) {
    const auto there = held(model, parent);
    return there.assembly.links.empty() || solver::settle(there.assembly).holds ? std::nullopt : std::optional(clash_of(model, there, number_of(there, {})));
}

Against against_one(const Model &model, const Clash &clash, const std::string &id) {
    Against others;
    const auto add_all = [&](const auto &ids, const auto &named) {
        for (const auto &one : ids)
            if (one != id) {
                others.words += (others.ids.empty() ? "" : ", ") + named(one);
                others.ids.push_back(one);
            }
    };
    if (std::ranges::find(clash.mates, id) == clash.mates.end() && std::ranges::find(clash.placings, id) == clash.placings.end())
        return others;
    add_all(clash.mates, [&](const std::string &one) { return words(model, *find_mate(model, one)); });
    add_all(clash.placings, [&](const std::string &one) { return quoted(model, *find_placing(model, one)); });
    return others;
}

std::string name_at(const Model &model, const std::string &place) {
    const auto id = place.substr(place.rfind('/') + 1);
    const auto one = find(model, id);
    return one ? one->name : id;
}

std::string pair_words(const Model &model, const Mate &mate) {
    return mate.name.empty() ? name_at(model, mate.moving.place) + " on " + name_at(model, mate.still.place) : mate.name;
}
std::string words(const Model &model, const Mate &mate) { return said(mate.type) + ": " + pair_words(model, mate); }

void settle(const Model &before, Model &after) {
    settle_links(before, after);
    settle_placings(before, after);
    settle_studies(before, after);
    if (after.mates.empty() && after.placings.empty())
        return;
    if (before.instances == after.instances && before.mates == after.mates && before.links == after.links && before.placings == after.placings)
        return;
    for (const auto &parent : jointed(after))
        solve(after, parent); // joints that no longer hold leave every part at its last place; the view says which they are
}

std::string value_words(const Model &model, std::string_view freedom, double value) {
    return solver::is_turn(freedom) ? stock::decimals(value) + "\xC2\xB0" : stock::length_text(value, model.units);
}

std::string stopped_words(const Model &model, const Held &held, const solver::Way &way, const solver::Solved &solved) {
    const auto mate = find_mate(model, held.mates[way.link]);
    const auto at = value_words(model, solver::freedoms(mate->type)[way.freedom], solved.values[way.link][way.freedom]);
    const auto said = words(model, *mate) + " stopped at " + at;
    const auto *stop = solved.stop && solved.arrived ? &*solved.stop : nullptr;
    if (!stop)
        return said + ": the parts cannot move further that way.";
    const auto held_by = find_mate(model, held.mates[stop->way.link]);
    if (held_by == mate)
        return said + ", its " + (stop->highest ? "highest" : "lowest") + " value.";
    const auto &range = held.assembly.links[stop->way.link].ranges[stop->way.freedom];
    const auto end = value_words(model, solver::freedoms(held_by->type)[stop->way.freedom], stop->highest ? range.highest : range.lowest);
    return said + ", because " + words(model, *held_by) + " is at its limit of " + end + ".";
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
    change_all(model, [&]<class Kind>(const Kind &one) {
        auto changed = one;
        for (auto *end : ends_of(changed)) {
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
    // What held the sub-assembly as a whole holds its first member, which stays where it is to the others.
    change_all(model, [&]<class Kind>(const Kind &one) -> std::optional<Kind> {
        auto changed = one;
        for (auto *end : ends_of(changed)) {
            auto ids = split(end->place);
            for (std::size_t i = 0; i < ids.size(); ++i) {
                if (ids[i] != group.id)
                    continue;
                if (i + 1 == ids.size()) {
                    if (first == before.instances.end())
                        return std::nullopt;
                    hold_first(changed, *end, motion_of((*first)->at));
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
    const auto renamed = outwards(model, model.mates, group, now, elsewhere);
    outwards(model, model.placings, group, now, elsewhere);
    copy_links(model, renamed, became);
    rename_in_studies(model, renamed);
}

void mates_regrouped(Model &model, const Model &before, const std::vector<std::string> &ids, const std::string &from, const std::string &into) {
    const auto old_way = from.empty() ? std::vector<std::string>() : split(from);
    const auto new_way = into.empty() ? std::vector<std::string>() : split(into);
    std::vector<std::string> around{{}}; // the sub-assemblies on the way, that of the project first
    for (const auto &id : old_way)
        around.push_back(find(before, id)->source);
    change_all(model, [&]<class Kind>(const Kind &one) -> std::optional<Kind> {
        auto changed = one;
        const auto ends = ends_of(changed);
        const auto touches = [&](const End *end) {
            return std::ranges::any_of(split(end->place), [&](const auto &id) { return std::ranges::find(ids, id) != ids.end(); });
        };
        if (std::ranges::none_of(ends, touches))
            return changed;
        const auto level = std::ranges::find(around, changed.parent);
        if (level == around.end())
            return std::nullopt; // it was made from another place where the same sub-assembly stands
        const auto depth = std::distance(around.begin(), level);
        changed.parent.clear();
        for (auto *end : ends) {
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
