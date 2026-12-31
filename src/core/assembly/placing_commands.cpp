#include "core/assembly/placing_commands.h"

#include "core/assembly/instances.h"
#include "core/assembly/lists.h"
#include "core/assembly/mate_frames.h"
#include "core/assembly/mate_picks.h"
#include "core/assembly/placing_ends.h"
#include "core/assembly/placing_rules.h"
#include "core/assembly/scene.h"
#include "core/assembly/shelf_parts.h"
#include "core/attach/body.h"
#include "core/command_support.h"
#include "core/kernel/face.h"
#include "core/params/names.h"
#include "core/params/sizes.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using core::Applied;
using core::Model;
using core::command_support::next_number;
using core::command_support::text;

constexpr double SAME = 1e-9;

Clash no(std::string reason) { return {std::move(reason)}; }

/** `Centre on`, as it stands within a sentence. */
std::string quoted(Holds kind) { return "\xE2\x80\x9C" + said(kind) + "\xE2\x80\x9D"; }

// ------------------------------------------------------------------------------------------------------------- the plane

bool parallel(const Vec3 &a, const Vec3 &b) { return std::abs(dot(a, b)) > 1 - 1e-6; }

/** Towards people who look from nowhere special: from above, from the front or from the right. */
Vec3 usual(const Vec3 &n) {
    for (const double leaning : {n.z, -n.y, n.x})
        if (std::abs(leaning) > 0.5)
            return leaning > 0 ? n : Vec3{-n.x, -n.y, -n.z};
    return n;
}

/** The normal of the plane of an earlier placing that moves the same part, in the axes of the sub-assembly. */
std::optional<Vec3> earlier(const Model &model, const Placing &placing) {
    for (const auto &one : model.placings) {
        if (one->id == placing.id || one->parent != placing.parent || !one->active())
            continue;
        const auto stands = stands_in(model, one->parent, one->ends[one->base()].end.place);
        for (const auto end : movers(placing))
            if (stands && moves(*one, placing.ends[end].end.body()))
                return kernel::turned_by(*stands, column(motion_of(one->plane), 2));
    }
    return std::nullopt;
}

/** The plane that a placing works in: that of an opening or something round, else that of the part's other placings, else the one looked at. */
Vec3 normal_of(const Model &model, const Placing &placing, const std::vector<SpotPicked> &picks, const std::optional<Vec3> &facing) {
    const auto before = earlier(model, placing);
    const auto towards = [&](const Vec3 &n) {
        if (before && parallel(n, *before))
            return *before;
        return facing && std::abs(dot(n, *facing)) > SAME ? (dot(n, *facing) > 0 ? n : Vec3{-n.x, -n.y, -n.z}) : usual(n);
    };
    const bool round = placing.kind == Holds::centre || placing.kind == Holds::concentric;
    for (const auto end : {placing.base(), std::size_t{0}}) {
        const auto &pick = picks[end];
        if (pick.faces && (round || (placing.kind == Holds::distance && pick.spot.opening)))
            return towards(unit(kernel::turned_by(pick.part(), *pick.faces)));
    }
    if (before)
        return *before;
    if (!facing)
        return {0, 0, 1};
    const std::array<double, 3> each{std::abs(facing->x), std::abs(facing->y), std::abs(facing->z)};
    const auto most = std::distance(each.begin(), std::ranges::max_element(each));
    return towards({most == 0 ? 1.0 : 0.0, most == 1 ? 1.0 : 0.0, most == 2 ? 1.0 : 0.0});
}

At plane_of(const Vec3 &normal, const kernel::Motion &base) {
    auto right = cross({0, 0, 1}, normal);
    right = dot(right, right) > 1e-6 ? unit(right) : Vec3{1, 0, 0};
    auto plane = kernel::then(motion_of(frame_of({}, normal, right)), back(base));
    plane.shift = {};
    return at_of(plane);
}

// ------------------------------------------------------------------------------------------------------------- the words

/** `left edge` rather than `straight edge`: on which side of its part something lies, as one looks at the plane. */
void name_side(const Model &model, const core::attach::Bodies &bodies, const Placing &placing, Spot &spot, const OnPlane &there) {
    const bool corner = spot.end.sort == Sort::point && spot.words == "corner";
    if (spot.opening || spot.end.on == "part" || !(there.line || corner))
        return;
    const auto middle = middle_in(model, bodies, placing.parent, spot.end.place);
    const auto seat = seat_now(model, placing, spot);
    if (!middle || !seat)
        return;
    const auto plane = motion_of(placing.plane);
    const auto at = kernel::applied(*seat, *middle);
    const double right = there.at[0] - dot(at, column(plane, 0)), up = there.at[1] - dot(at, column(plane, 1));
    constexpr double OFF = 1e-3;
    const std::string of_right = right < -OFF ? "left" : right > OFF ? "right" : "", of_up = up < -OFF ? "bottom" : up > OFF ? "top" : "";
    std::string side;
    if (corner)
        side = of_up + (of_up.empty() || of_right.empty() ? "" : " ") + of_right;
    else if (std::abs(there.way[1]) > 0.99)
        side = of_right;
    else if (std::abs(there.way[0]) > 0.99)
        side = of_up;
    if (!side.empty())
        spot.words = side + (corner ? " corner" : spot.end.on == "face" ? " side" : " edge");
}

// ------------------------------------------------------------------------------------------------------------- the ends

/** How many things a kind needs, in words. */
std::optional<Clash> wrong_number(Holds kind, std::size_t given, bool spread) {
    const auto need = kind == Holds::lock ? 1U : kind == Holds::symmetric || (kind == Holds::spacing && spread) ? 3U : 2U;
    if (given == need || (kind == Holds::spacing && given > need))
        return std::nullopt;
    switch (kind) {
    case Holds::lock:
        return no(quoted(kind) + " takes one part.");
    case Holds::symmetric:
        return no(quoted(kind) + " takes two parts and what they mirror each other about: a part, an edge or a face.");
    case Holds::spacing:
        return no(spread ? quoted(kind) + " needs three parts or more, or two and the distance between them." : quoted(kind) + " needs two parts or more.");
    default:
        return no(quoted(kind) + " takes the part to position and what it goes by.");
    }
}

std::optional<Clash> wrong_parts(const Model &model, const Placing &placing) {
    const auto base = placing.ends[placing.base()].end.body();
    for (const auto end : movers(placing))
        for (std::size_t other = 0; other < placing.ends.size(); ++other)
            if (other != end && placing.ends[other].end.body() == placing.ends[end].end.body())
                return no(name_at(model, placing.ends[end].end.body()) + " cannot be positioned by itself. Pick two different parts.");
    if (placing.kind == Holds::symmetric && placing.ends[1].end.body() == placing.ends[0].end.body())
        return no("Pick two different parts to mirror each other.");
    return std::nullopt;
}

/** Puts a row in the order in which its parts stand along it. */
void in_order(const Model &model, Placing &placing, const std::string &along) {
    const auto there = *on_plane(model, placing);
    std::array<double, 2> wide{};
    for (const std::size_t axis : {0, 1}) {
        const auto [low, high] = std::ranges::minmax(there, {}, [&](const auto &one) { return one.at[axis]; });
        wide[axis] = high.at[axis] - low.at[axis];
    }
    placing.along = !along.empty() ? along : wide[1] > wide[0] + 1e-6 ? "y" : "x";
    const std::size_t axis = placing.along == "y" ? 1 : 0;
    std::vector<std::size_t> order(there.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::ranges::stable_sort(order, {}, [&](auto one) { return there[one].at[axis]; });
    std::vector<Spot> sorted;
    for (const auto one : order)
        sorted.push_back(placing.ends[one]);
    const auto was = stands_in(model, placing.parent, placing.ends.front().end.place), now = stands_in(model, placing.parent, sorted.front().end.place);
    auto plane = kernel::then(kernel::then(motion_of(placing.plane), *was), back(*now));
    plane.shift = {};
    placing.plane = at_of(plane);
    placing.ends = std::move(sorted);
    placing.side = 1;
}

/** Sets in which way a placing works, on which side its part is, and the turn that it keeps, from how the parts stand. */
void as_it_stands(const Model &model, Placing &placing, const std::string &along) {
    if (placing.kind == Holds::spacing)
        in_order(model, placing, along);
    const auto there = *on_plane(model, placing);
    const std::array apart{there[0].at[0] - there[1].at[0], there[0].at[1] - there[1].at[1]};
    const bool upright = std::abs(apart[1]) > std::abs(apart[0]);
    placing.side = 1;
    switch (placing.kind) {
    case Holds::distance:
        placing.along = there[0].line || there[1].line ? "" : !along.empty() ? along : upright ? "y" : "x";
        if (measured(model, placing).value_or(0) < 0)
            placing.side = -1;
        break;
    case Holds::align:
        placing.along = !along.empty() ? along : upright ? "y" : "x";
        break;
    case Holds::symmetric: {
        placing.along = there[2].line ? "" : along.empty() ? "y" : along;
        const double line = there[2].line ? there[2].turn : placing.along == "y" ? 90 : 0;
        placing.turn = std::remainder(std::round((there[0].turn + there[1].turn - 2 * line) / 90) * 90, 360);
        break;
    }
    default:
        break;
    }
}

void seat_all(const Model &model, Placing &placing) {
    for (auto &spot : placing.ends)
        if (const auto seat = seat_now(model, placing, spot))
            spot.seat = at_of(*seat);
}

/** Makes the ends and the plane of a placing from what was picked. */
std::optional<Clash> make(const Model &model, Placing &placing, const json::Value &picks, const json::Value &args, const std::string &along) {
    const auto &all = *picks.as<json::Array>();
    if (auto wrong = wrong_number(placing.kind, all.size(), !placing.value))
        return wrong;
    const auto bodies = core::attach::bodies_of(model);
    std::vector<SpotPicked> read;
    placing.ends.clear();
    for (const auto &pick : all) {
        auto one = spot_picked(model, bodies, placing.parent, pick, "ends", placing.kind == Holds::centre);
        if (auto *clash = std::get_if<Clash>(&one))
            return std::move(*clash);
        read.push_back(std::get<SpotPicked>(std::move(one)));
        placing.ends.push_back(read.back().spot);
    }
    if (placing.kind == Holds::lock) {
        auto &spot = placing.ends.front();
        spot = {};
        spot.end.place = read.front().spot.end.body();
        spot.end.sort = Sort::point;
    } else if (auto wrong = wrong_parts(model, placing)) {
        return wrong;
    }
    std::optional<Vec3> facing;
    if (const auto *given = args.member("facing")) {
        facing = core::attach::vector_from(given);
        if (!facing || dot(*facing, *facing) < SAME)
            return no("`facing` must be three numbers that say a direction.");
    }
    const auto normal = normal_of(model, placing, read, facing);
    if (placing.kind == Holds::lock) {
        const auto still = stands_in(model, placing.parent, still_in(model, placing.parent));
        placing.plane = plane_of(normal, *still);
        if (!lock_here(model, placing))
            return no(name_at(model, placing.ends.front().end.place) + " stays still already: all other parts are positioned by it.");
        return std::nullopt;
    }
    placing.plane = plane_of(normal, read[placing.base()].part());
    const auto there = *on_plane(model, placing);
    for (std::size_t i = 0; i < there.size(); ++i)
        name_side(model, bodies, placing, placing.ends[i], there[i]);
    as_it_stands(model, placing, along);
    seat_all(model, placing);
    return std::nullopt;
}


// ----------------------------------------------------------------------------------------------------------- the value

/** Takes the value of the arguments; null spreads a row between its ends. */
std::optional<Clash> value(Model &model, Placing &placing, const json::Value &args) {
    const auto *given = args.member("value");
    if (!given)
        return std::nullopt;
    if (placing.kind != Holds::distance && placing.kind != Holds::angle && placing.kind != Holds::spacing)
        return no(quoted(placing.kind) + " has no value.");
    const bool turn = placing.kind == Holds::angle;
    if (const auto *number = given->as<double>()) {
        placing.value = Limit{*number};
    } else if (const auto *formula = given->as<std::string>()) {
        auto taken = core::params::take_place(model, core::params::PROJECT, *formula, turn ? core::params::Kind::angle : core::params::Kind::length);
        if (const auto *refused = std::get_if<core::Refusal>(&taken))
            return no(refused->reason);
        auto &kept = std::get<core::params::Taken>(taken);
        placing.value = Limit{kept.value, std::move(kept.kept)};
    } else if (placing.kind == Holds::spacing) {
        placing.value.reset();
    } else {
        return no(quoted(placing.kind) + " needs a value.");
    }
    if (placing.kind == Holds::spacing && placing.value && placing.value->value <= 0)
        return no("The distance between the parts of a row must be more than 0.");
    return std::nullopt;
}

/** A length typed with a minus puts the part on the other side. */
void other_side(Placing &placing) {
    if (placing.kind != Holds::distance || !placing.value || placing.value->formula || placing.value->value >= 0)
        return;
    placing.value->value = -placing.value->value;
    placing.side = placing.along == "straight" ? 1 : -placing.side;
}

// ----------------------------------------------------------------------------------------------------------- the commands

/** Takes away what the arguments say is in the way: joints and other placings. */
std::optional<Clash> without(Model &model, const json::Value &args) {
    const auto *given = args.member("without");
    if (!given)
        return std::nullopt;
    for (const auto &one : *given->as<json::Array>()) {
        const auto &id = *one.as<std::string>();
        const auto named = [&](const auto &its) { return its->id == id; };
        if (std::erase_if(model.placings, named) + std::erase_if(model.mates, named) == 0)
            return missing("without", id);
    }
    return std::nullopt;
}

/** Takes away the joints that HackCAD made by itself and that hold a part which is positioned now. */
void drop_automatic(Model &model, const Placing &placing) {
    const auto its = [&](const std::string &body) { return std::ranges::any_of(placing.ends, [&](const auto &spot) { return spot.end.body() == body; }); };
    std::erase_if(model.mates, [&](const auto &mate) {
        const auto still = mate->still.body(), moving = mate->moving.body();
        return mate->automatic && mate->parent == placing.parent && (moves(placing, moving) || (moves(placing, still) && its(moving)));
    });
}

/** Keeps a placing, and brings its part; the outcome of either command. */
Tried held_now(Applied result, Placing placing) {
    result.name = short_words(result.model, placing);
    if (placing.active())
        drop_automatic(result.model, placing);
    const auto id = placing.id;
    keep(result.model, std::move(placing));
    auto clash = bring(result.model, id);
    if (!clash)
        return result;
    clash->measured = measured(result.model, *find_placing(result.model, id));
    std::erase(clash->placings, id);
    return std::move(*clash);
}

Tried delete_placings(const Model &before, const json::Value &args) {
    Applied result{before, {}};
    const auto &ids = *args.member("placings")->as<json::Array>();
    if (ids.empty())
        return no("`args.placings` is empty.");
    for (const auto &one : ids) {
        const auto &id = *one.as<std::string>();
        const auto placing = find_placing(before, id);
        if (!placing)
            return missing("placings", id);
        result.name = ids.size() == 1 ? short_words(before, *placing) : std::to_string(ids.size()) + " constraints";
        std::erase_if(result.model.placings, [&](const auto &its) { return its->id == id; });
    }
    return result;
}

template <Tried (*TRY)(const Model &, const json::Value &)> core::command_support::Outcome run(const Model &before, const json::Value &args) {
    return plain(TRY(before, args));
}

/** Whether ends are read on their shapes. */
bool names_ends(const json::Value &args) { return args.member("ends"); }

} // namespace

Tried add_placing(const Model &before, const json::Value &args) {
    Applied result{before, {}};
    Placing placing{.parent = text_in(args, "into"), .kind = *holds_named(text(args, "kind")), .off = flag(args, "off")};
    if (!placing.parent.empty() && !find_group(before, placing.parent))
        return missing("into", placing.parent);
    if (auto clash = without(result.model, args))
        return std::move(*clash);
    if (auto clash = value(result.model, placing, args))
        return std::move(*clash);
    if (auto clash = make(result.model, placing, *args.member("ends"), args, text_in(args, "along")))
        return std::move(*clash);
    if (!placing.value && (placing.kind == Holds::distance || placing.kind == Holds::angle))
        placing.value = Limit{measured(result.model, placing).value_or(0)};
    other_side(placing);
    placing.id = "placing-" + next_number(result.model, "placing");
    return held_now(std::move(result), std::move(placing));
}

Tried edit_placing(const Model &before, const json::Value &args) {
    const auto &id = text(args, "placing");
    const auto was = find_placing(before, id);
    if (!was)
        return missing("placing", id);
    Applied result{before, {}};
    auto placing = *was;
    if (auto clash = without(result.model, args))
        return std::move(*clash);
    if (auto clash = value(result.model, placing, args))
        return std::move(*clash);
    const auto *ends = args.member("ends");
    const auto along = args.member("along") ? text_in(args, "along") : placing.along;
    const bool gone = std::ranges::any_of(placing.ends, [](const auto &spot) { return spot.end.state == "gone"; });
    if (ends) {
        if (auto clash = make(result.model, placing, *ends, args, along))
            return std::move(*clash);
    } else if (gone && args.member("along")) {
        return no("A part of this constraint is gone. Pick it again first.");
    } else if (args.member("along")) {
        as_it_stands(result.model, placing, along);
    } else if (auto wrong = wrong_number(placing.kind, placing.kind == Holds::lock ? 1 : placing.ends.size(), !placing.value)) {
        return std::move(*wrong);
    }
    if ((ends || args.member("along")) && !args.member("value") && placing.value && !placing.value->formula && placing.kind != Holds::spacing)
        placing.value = Limit{measured(result.model, placing).value_or(0)}; // where it stands
    if (args.member("value"))
        other_side(placing);
    if (args.member("off")) {
        placing.off = flag(args, "off");
        if (was->off && !placing.off && !gone)
            seat_all(result.model, placing); // the depth at which the parts are now
    }
    return held_now(std::move(result), std::move(placing));
}

std::vector<core::Command> placing_commands() {
    return {{"add_placing", &run<&add_placing>, &names_ends}, {"edit_placing", &run<&edit_placing>, &names_ends}, {"delete_placings", &run<&delete_placings>}};
}

} // namespace assembly
