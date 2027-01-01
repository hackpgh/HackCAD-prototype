/**
 * @file
 * Finds the parts, pads, holes and edges of a board again after its file was changed (R-ELEC-021 C3, C5): first by the identifier that
 * KiCad gives each, then, for what has none as in a STEP file, by its place, and then by its size.
 */
#include "core/artwork/outlines.h"
#include "core/electronics/linked.h"
#include "core/electronics/linked_change.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

using kernel::Point2;

/** Something without an identifier is the same when it is not further away than this, in mm (C3). */
constexpr double NEAR = 0.5;
/** Less is no change, in mm and degrees (C5). */
constexpr double MOVED = 0.01, TURNED = 0.1;
/** The most parts and holes that are remembered after they left the file. */
constexpr std::size_t MOST_GONE = 2000;
/** With more pieces than this, two outlines are only the same when their pieces come in the same order. */
constexpr std::size_t MANY_PIECES = 1000;

constexpr std::size_t NONE = std::size_t(-1);

double between(Point2 a, Point2 b) { return std::hypot(a.x - b.x, a.y - b.y); }

/** What two items are compared by. */
struct Mark {
    std::string_view key, name;
    std::string kind, size;
    Point2 at;
};

std::string rounded(double number) { return std::to_string(std::lround(number * 100)) + " "; }

/** For each item now the place of the one that it was before; NONE for a new one. */
std::vector<std::size_t> matched(const std::vector<Mark> &before, const std::vector<Mark> &now) {
    std::vector<std::size_t> found(now.size(), NONE);
    std::vector<bool> used(before.size());
    std::map<std::string_view, std::size_t> keys;
    for (std::size_t i = 0; i < before.size(); ++i)
        if (!before[i].key.empty())
            keys.emplace(before[i].key, i);
    for (std::size_t i = 0; i < now.size(); ++i)
        if (const auto at = keys.find(now[i].key); at != keys.end() && !used[at->second]) {
            found[i] = at->second;
            used[at->second] = true;
        }
    struct Pair {
        bool renamed;
        double away;
        std::size_t was, is;
    };
    const auto join = [&](auto fits) {
        std::vector<Pair> pairs;
        for (std::size_t i = 0; i < now.size(); ++i)
            for (std::size_t k = 0; found[i] == NONE && k < before.size(); ++k)
                if (!used[k] && (now[i].key.empty() || before[k].key.empty()) && now[i].kind == before[k].kind && fits(before[k], now[i]))
                    pairs.push_back({now[i].name != before[k].name, between(now[i].at, before[k].at), k, i});
        std::ranges::stable_sort(pairs, [](const Pair &a, const Pair &b) { return a.renamed != b.renamed ? b.renamed : a.away < b.away; });
        for (const auto &pair : pairs)
            if (found[pair.is] == NONE && !used[pair.was]) {
                found[pair.is] = pair.was;
                used[pair.was] = true;
            }
    };
    join([](const Mark &a, const Mark &b) { return between(a.at, b.at) <= NEAR; });
    join([](const Mark &a, const Mark &b) { return a.size == b.size; });
    return found;
}

Mark mark_of(const LinkedPart &part) {
    const auto box = part.library->electronic->outline;
    double low_x = 0, high_x = 0, low_y = 0, high_y = 0;
    for (const auto &point : box) {
        low_x = std::min(low_x, point.x);
        high_x = std::max(high_x, point.x);
        low_y = std::min(low_y, point.y);
        high_y = std::max(high_y, point.y);
    }
    return {part.key, part.name, part.connector ? "connector" : "part", rounded(high_x - low_x) + rounded(high_y - low_y) + rounded(part.height), part.at};
}

Mark mark_of(const LinkedHole &hole) { return {hole.key, hole.name, "hole", rounded(hole.diameter) + rounded(between(hole.at, hole.to)), hole.at}; }

template <typename Item> std::vector<Mark> marks_of(const std::vector<Item> &items) {
    std::vector<Mark> marks;
    for (const auto &one : items)
        marks.push_back(mark_of(one));
    return marks;
}

/** The names of the pads and holes of a part: the identifier, then the same number or place in the order of the file. */
void name_pads(const LinkedPart &before, LinkedPart &part) {
    std::vector<Mark> was, is;
    const auto pad_mark = [](const LinkedPad &pad) { return Mark{pad.key, pad.number, "pad", pad.number, pad.at}; };
    for (const auto &pad : before.pads)
        was.push_back(pad_mark(pad));
    for (const auto &pad : part.pads)
        is.push_back(pad_mark(pad));
    const auto pads = matched(was, is);
    for (std::size_t i = 0; i < pads.size(); ++i)
        if (pads[i] != NONE)
            part.pads[i].id = before.pads[pads[i]].id;
    const auto hole_mark = [](const LinkedBore &hole) { return Mark{hole.key, "", "hole", rounded(hole.bore.size), hole.bore.at}; };
    was.clear();
    is.clear();
    for (const auto &hole : before.holes)
        was.push_back(hole_mark(hole));
    for (const auto &hole : part.holes)
        is.push_back(hole_mark(hole));
    const auto holes = matched(was, is);
    for (std::size_t i = 0; i < holes.size(); ++i)
        if (holes[i] != NONE)
            part.holes[i].id = before.holes[holes[i]].id;
}

/** All pieces of the outline and the cut-outs, one after the other. */
struct Piece {
    std::string_view key;
    std::string *name;
    Point2 from, middle;
};

std::vector<Piece> pieces_of(Linked &link) {
    std::vector<Piece> all;
    const auto add = [&](LinkedRim &one) {
        for (std::size_t i = 0; i < one.rim.line.size(); ++i)
            all.push_back({one.keys[i], &one.rim.names[i], artwork::start_of(one.rim.line[i]), artwork::point_on(one.rim.line[i], 0.5)});
    };
    add(link.outer);
    std::ranges::for_each(link.cut_outs, add);
    return all;
}

void name_edges(Linked &before, Linked &now) {
    const auto marks = [](const std::vector<Piece> &pieces) {
        std::vector<Mark> all;
        for (std::size_t i = 0; i < pieces.size(); ++i) // no two are of equal size, so only the place counts
            all.push_back({pieces[i].key, "", "edge", "", pieces[i].middle});
        return all;
    };
    const auto was = pieces_of(before), is = pieces_of(now);
    if (was.size() > MANY_PIECES || is.size() > MANY_PIECES) {
        std::map<std::string_view, std::string> names;
        for (const auto &one : was)
            if (!one.key.empty())
                names.emplace(one.key, *one.name);
        for (const auto &one : is)
            if (const auto found = names.find(one.key); found != names.end()) {
                *one.name = found->second;
                names.erase(found);
            }
        return;
    }
    auto old = marks(was), fresh = marks(is);
    for (std::size_t i = 0; i < old.size(); ++i)
        old[i].size = "was " + std::to_string(i);
    const auto found = matched(old, fresh);
    for (std::size_t i = 0; i < found.size(); ++i)
        if (found[i] != NONE)
            *is[i].name = *was[found[i]].name;
}

/** Whether two boards have the same outline, `b` moved by `by`. */
bool same_outline(const Linked &a, const Linked &b, Point2 by) {
    auto left = a, right = b;
    const auto was = pieces_of(left), is = pieces_of(right);
    if (was.size() != is.size() || left.cut_outs.size() != right.cut_outs.size())
        return false;
    const auto equal = [&](const Piece &one, const Piece &other) {
        const Point2 from{other.from.x + by.x, other.from.y + by.y}, middle{other.middle.x + by.x, other.middle.y + by.y};
        return between(one.from, from) <= MOVED && between(one.middle, middle) <= MOVED;
    };
    for (std::size_t i = 0; i < was.size(); ++i)
        if (!equal(was[i], is[i]) && (was.size() > MANY_PIECES || std::ranges::none_of(is, [&](const Piece &other) { return equal(was[i], other); })))
            return false;
    return true;
}

/** Puts the board now into the frame of the one before: 0,0 stays where it was in the file, or on the outline when all was moved in the file. */
void into_frame(const Linked &before, Linked &now) {
    const auto box = artwork::box_of(before.outer.rim.line);
    const auto middle = box.middle();
    if (same_outline(before, now, middle)) {
        move_by(now, middle);
        now.origin = {now.origin.x - middle.x, now.origin.y - middle.y};
        return;
    }
    move_by(now, {now.origin.x - before.origin.x, now.origin.y - before.origin.y});
    now.origin = before.origin;
}

/** What left the file before and is back gets its ID again. */
template <typename Item> void come_back(std::vector<Gone> &gone, Item &item, std::string_view sort) {
    if (!item.id.empty())
        return;
    const auto found = std::ranges::find_if(gone, [&](const Gone &one) {
        if ((one.what == "hole") != (sort == "hole"))
            return false;
        return one.key.empty() || item.key.empty() ? (item.name.empty() || one.name == item.name) && between(one.at, item.at) <= NEAR : one.key == item.key;
    });
    if (found == gone.end())
        return;
    item.id = found->id;
    if (item.name.empty())
        item.name = found->name;
    gone.erase(found);
}

} // namespace

Linked reloaded(Model &model, const Linked &before, Linked now) {
    into_frame(before, now);
    now.last = before.last;
    now.gone = before.gone;
    now.changes.clear();
    now.unknown = before.unknown;
    auto old = before;

    const auto parts = matched(marks_of(before.parts), marks_of(now.parts));
    for (std::size_t i = 0; i < parts.size(); ++i)
        if (parts[i] != NONE) {
            now.parts[i].id = before.parts[parts[i]].id;
            name_pads(before.parts[parts[i]], now.parts[i]);
        } else {
            come_back(now.gone, now.parts[i], "part");
        }
    const auto holes = matched(marks_of(before.holes), marks_of(now.holes));
    for (std::size_t i = 0; i < holes.size(); ++i)
        if (holes[i] != NONE) {
            now.holes[i].id = before.holes[holes[i]].id;
            if (now.holes[i].name.empty())
                now.holes[i].name = before.holes[holes[i]].name;
        } else {
            come_back(now.gone, now.holes[i], "hole");
        }
    name_edges(old, now);
    number_new(model, now);

    const auto note = [&](const std::string &what, const char *how, const auto &item) { now.changes.push_back({what, how, item.id, item.name, item.at}); };
    const auto kind = [](const LinkedPart &part) { return std::string(part.connector ? "connector" : "part"); };
    std::vector<bool> kept(before.parts.size());
    for (std::size_t i = 0; i < parts.size(); ++i) {
        const auto &part = now.parts[i];
        if (parts[i] == NONE) {
            note(kind(part), "added", part);
            continue;
        }
        kept[parts[i]] = true;
        const auto &was = before.parts[parts[i]];
        if (between(was.at, part.at) > MOVED || std::abs(std::remainder(was.rotation - part.rotation, 360)) > TURNED || was.top != part.top)
            note(kind(part), "moved", part);
        if (std::abs(was.height - part.height) > MOVED)
            note(kind(part), "height", part);
    }
    const auto lose = [&](const std::string &what, const auto &item) {
        note(what, "removed", item);
        now.gone.push_back({what, item.id, item.key, item.name, item.at});
    };
    for (std::size_t i = 0; i < kept.size(); ++i)
        if (!kept[i])
            lose(kind(before.parts[i]), before.parts[i]);
    kept.assign(before.holes.size(), false);
    for (std::size_t i = 0; i < holes.size(); ++i) {
        const auto &hole = now.holes[i];
        if (holes[i] == NONE) {
            note("hole", "added", hole);
            continue;
        }
        kept[holes[i]] = true;
        const auto &was = before.holes[holes[i]];
        const Point2 reach{hole.to.x - hole.at.x, hole.to.y - hole.at.y}, was_reach{was.to.x - was.at.x, was.to.y - was.at.y};
        if (between(was.at, hole.at) > MOVED)
            note("hole", "moved", hole);
        if (std::abs(was.diameter - hole.diameter) > MOVED || between(reach, was_reach) > MOVED)
            note("hole", "changed", hole);
    }
    for (std::size_t i = 0; i < kept.size(); ++i)
        if (!kept[i])
            lose("hole", before.holes[i]);
    if (!same_outline(before, now, {}))
        now.changes.push_back({"outline", "changed", "", "", std::nullopt});
    if (std::abs(before.thickness - now.thickness) > MOVED)
        now.changes.push_back({"outline", "height", "", "", std::nullopt});
    if (now.gone.size() > MOST_GONE)
        now.gone.erase(now.gone.begin(), now.gone.end() - std::ptrdiff_t(MOST_GONE));
    return now;
}

} // namespace core::electronics
