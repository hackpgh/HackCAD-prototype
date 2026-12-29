#include "core/sketch/pattern.h"

#include "core/sketch/edit.h"
#include "core/sketch/overlay.h"
#include "core/sketch/solver.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <map>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

namespace sketch {
namespace {

using Slot = std::array<int, 2>;

constexpr double DEGREE = std::numbers::pi / 180;
constexpr double SAME = 1e-9;       // mm: what has moved less than this has not moved
constexpr double SHORTEST = 0.001;  // mm, as for every size
constexpr double LONGEST = 1e6;     // mm
constexpr double FULL_TURN = 360;   // degrees

constexpr std::pair<Asked::Field, const char *> fields[] = {{Asked::Field::count, ".count"},
                                                            {Asked::Field::spacing, ".spacing"},
                                                            {Asked::Field::count2, ".count2"},
                                                            {Asked::Field::spacing2, ".spacing2"},
                                                            {Asked::Field::total, ".total"}};

template <typename List> auto by_id(List &list, std::string_view id) {
    return std::find_if(list.begin(), list.end(), [&](const auto &one) { return one.id == id; });
}

bool is_out(const Pattern &pattern, const Slot &place) { return std::find(pattern.out.begin(), pattern.out.end(), place) != pattern.out.end(); }

/** Sines and cosines of quarter turns without their last wrong digit, so that a pattern along an axis stays on it. */
std::array<double, 2> way_of(double degrees) {
    const double quarters = degrees / 90;
    if (quarters == std::round(quarters)) {
        const int turn = ((static_cast<int>(std::fmod(quarters, 4)) % 4) + 4) % 4;
        return {turn == 0 ? 1.0 : turn == 2 ? -1.0 : 0.0, turn == 1 ? 1.0 : turn == 3 ? -1.0 : 0.0};
    }
    return {std::cos(degrees * DEGREE), std::sin(degrees * DEGREE)};
}

/** What puts the originals in a place. */
Affine map_to(const Pattern &pattern, const Slot &place) {
    if (pattern.circular) {
        const int count = pattern.first.count;
        const double step = pattern.total == FULL_TURN ? pattern.total / count : count > 1 ? pattern.total / (count - 1) : 0;
        const auto way = way_of((pattern.clockwise ? -step : step) * place[0]);
        const auto &at = pattern.about;
        return {way[0], -way[1], way[1], way[0], {at[0] - way[0] * at[0] + way[1] * at[1], at[1] - way[1] * at[0] - way[0] * at[1]}};
    }
    const auto first = way_of(pattern.first.angle), second = way_of(pattern.second.angle);
    const double along = pattern.first.spacing * place[0], across = pattern.second.spacing * place[1];
    return {1, 0, 0, 1, {first[0] * along + second[0] * across, first[1] * along + second[1] * across}};
}

using Index = std::unordered_map<std::string_view, const Entity *>;

Index index_of(const Sketch &sketch) {
    Index all;
    for (const auto &entity : sketch.entities)
        all.emplace(entity.id, &entity);
    return all;
}

/** Reads where the directions and the centre are now. What is gone leaves them where they were. */
void aim(Pattern &pattern, const Sketch &sketch) {
    for (auto *way : {&pattern.first, &pattern.second}) {
        if (way->line.empty())
            continue;
        const auto *line = sketch.find(way->line);
        if (!line || line->kind != Kind::line || line->copied) {
            way->line.clear();
            continue;
        }
        const double x = line->numbers[2] - line->numbers[0], y = line->numbers[3] - line->numbers[1];
        if (std::hypot(x, y) > SAME)
            way->angle = std::atan2(y, x) / DEGREE;
    }
    if (pattern.centre.entity.empty())
        return;
    const auto *entity = sketch.find(pattern.centre.entity);
    if (const auto at = entity && !entity->copied ? position(sketch, pattern.centre) : std::nullopt)
        pattern.about = *at;
    else
        pattern.centre = {};
}

/** Adds to the originals what belongs to them, and takes out what is gone. */
void complete(Pattern &pattern, const Sketch &sketch, const Index &entities) {
    auto &all = pattern.originals;
    std::set<std::string> known(all.begin(), all.end());
    const auto add = [&](const std::string &id) {
        if (!id.empty() && known.insert(id).second)
            all.push_back(id);
    };
    for (std::size_t i = 0; i < all.size(); ++i)
        if (const auto found = entities.find(all[i]); found != entities.end())
            for (const auto &point : found->second->through)
                add(point);
    for (const auto &shape : sketch.corners)
        for (const auto &corner : shape.corners)
            if (known.contains(corner.in.entity) && known.contains(corner.out.entity))
                for (const auto *id : {&corner.piece, &corner.help, &corner.point})
                    add(*id);
    std::erase_if(all, [&](const std::string &id) {
        const auto found = entities.find(id);
        return found == entities.end() || found->second->copied;
    });
}

/** The most that a number of one shape differs from that of another of its kind. */
double apart(const Entity &a, const Entity &b) {
    double most = 0;
    for (std::size_t i = 0; i < std::min(a.numbers.size(), b.numbers.size()); ++i)
        most = std::max(most, std::abs(a.numbers[i] - b.numbers[i]));
    return most;
}

/** Whether a shape helps to draw only: an original that is projected makes an ordinary copy, as a mirror image of it is. */
bool helps(const Entity &original) { return original.construction && !original.reference; }

} // namespace

const Pattern *pattern_at(const Sketch &sketch, std::string_view id) {
    const auto found = by_id(sketch.patterns, id);
    return found == sketch.patterns.end() ? nullptr : &*found;
}

const Pattern *pattern_of(const Sketch &sketch, const std::string &entity) {
    const auto *is = sketch.find(entity);
    if (is && is->copied)
        return pattern_at(sketch, is->copied->pattern);
    for (const auto &pattern : sketch.patterns)
        if (std::find(pattern.originals.begin(), pattern.originals.end(), entity) != pattern.originals.end())
            return &pattern;
    return nullptr;
}

std::vector<Slot> places_of(const Pattern &pattern) {
    std::vector<Slot> all;
    const int across = pattern.circular ? 1 : pattern.second.count;
    for (int j = 0; j < across; ++j)
        for (int i = 0; i < pattern.first.count; ++i)
            if (i || j)
                all.push_back({i, j});
    return all;
}

std::optional<std::string> problem(const Sketch &sketch, const Pattern &pattern) {
    if (pattern.originals.empty())
        return "Select what to repeat first";
    for (const auto &id : pattern.originals) {
        const auto *entity = sketch.find(id);
        if (!entity)
            return "There is no " + id + " in this sketch";
        if (entity->copied)
            return "This is a copy in a pattern already. Repeat its original instead";
        if (text_at(sketch, id))
            return "A text can't be repeated yet. Repeat the shapes without it";
    }
    if (pattern.first.count < 1 || pattern.second.count < 1 || pattern.first.count > MOST_COPIES || pattern.second.count > MOST_COPIES)
        return "The count must be a whole number from 1 to 1000";
    const bool grid = !pattern.circular && pattern.second.count > 1;
    const long places = static_cast<long>(pattern.first.count) * (grid ? pattern.second.count : 1);
    if (places > MOST_COPIES)
        return "A pattern can have at most 1000 places, and this asks for " + std::to_string(places);
    if (const auto shapes = static_cast<std::size_t>(places - 1) * pattern.originals.size(); shapes > MOST_COPIED)
        return "The copies of a pattern can be at most " + std::to_string(MOST_COPIED) + " lines and curves together, and this asks for " + std::to_string(shapes);
    if (pattern.circular) {
        if (!(pattern.total > 0) || pattern.total > FULL_TURN)
            return "The angle must be more than 0\xC2\xB0 and at most 360\xC2\xB0";
        if (pattern.centre.entity.empty())
            return {};
        const auto *centre = sketch.find(pattern.centre.entity);
        if (!centre || !position(sketch, pattern.centre))
            return "The centre must be a point, the end of a line or arc, or the centre of a circle or arc";
        if (centre->copied)
            return "The centre can't be on a copy in a pattern";
        return {};
    }
    for (const auto *way : {&pattern.first, &pattern.second}) {
        if (way == &pattern.second && !grid)
            continue;
        const double size = std::abs(way->spacing);
        if (!(size >= SHORTEST) || size > LONGEST)
            return "The spacing must be more than 0.001 mm and at most 1 km, either way";
        if (!std::isfinite(way->angle))
            return "The direction must be an angle";
        if (way->line.empty())
            continue;
        const auto *line = sketch.find(way->line);
        if (!line || line->kind != Kind::line)
            return "The direction must be a line of this sketch";
        if (line->copied)
            return "The direction can't be a copy in a pattern";
        if (std::hypot(line->numbers[2] - line->numbers[0], line->numbers[3] - line->numbers[1]) <= SHORTEST)
            return "This line has no direction";
    }
    return {};
}

double lay(Sketch &sketch) {
    if (sketch.patterns.empty())
        return 0;
    for (auto &pattern : sketch.patterns)
        aim(pattern, sketch);
    const auto entities = index_of(sketch);
    std::unordered_set<std::string_view> ruled;
    for (const auto &rule : sketch.constraints)
        if (rule.driving)
            for (const auto &ref : rule.refs)
                ruled.insert(ref.entity);
    std::map<std::pair<std::string_view, Slot>, Affine> maps;
    double moved = 0;
    for (auto &entity : sketch.entities) {
        if (!entity.copied)
            continue;
        const auto of = entities.find(entity.copied->of);
        const auto *pattern = pattern_at(sketch, entity.copied->pattern);
        if (of == entities.end() || !pattern)
            continue;
        const auto [map, is_new] = maps.try_emplace({pattern->id, entity.copied->place});
        if (is_new)
            map->second = map_to(*pattern, entity.copied->place);
        auto now = moved_shape(*of->second, map->second);
        if (now.kind == Kind::arc && now.numbers[3] >= std::numbers::pi) { // as the solver writes them
            now.numbers[3] -= 2 * std::numbers::pi;
            now.numbers[4] -= 2 * std::numbers::pi;
        }
        if (ruled.contains(entity.id))
            moved = std::max(moved, apart(now, entity));
        entity.numbers = std::move(now.numbers);
        entity.construction = helps(*of->second);
    }
    return moved <= SAME ? 0 : moved;
}

void arrange(Sketch &sketch) {
    if (sketch.patterns.empty())
        return;
    using Key = std::tuple<std::string, std::string, Slot>; // the pattern, the original and the place
    std::map<Key, std::string> wanted;
    std::vector<std::string> gone;
    {
        const auto entities = index_of(sketch);
        for (auto &pattern : sketch.patterns)
            complete(pattern, sketch, entities);
        std::erase_if(sketch.patterns, [](const Pattern &pattern) { return pattern.originals.empty(); });
        for (const auto &pattern : sketch.patterns)
            for (const auto &place : places_of(pattern))
                if (!is_out(pattern, place))
                    for (const auto &id : pattern.originals)
                        wanted.emplace(Key{pattern.id, id, place}, std::string());
        for (const auto &entity : sketch.entities) {
            if (!entity.copied)
                continue;
            const auto found = wanted.find({entity.copied->pattern, entity.copied->of, entity.copied->place});
            if (found == wanted.end() || !found->second.empty() || entities.at(entity.copied->of)->kind != entity.kind)
                gone.push_back(entity.id);
            else
                found->second = entity.id;
        }
    }
    if (!gone.empty()) {
        Edited edited{std::move(sketch)};
        drop(edited, gone);
        sketch = std::move(edited.sketch);
    }
    std::vector<Entity> made; // kept apart, so that the index holds while they are made
    const auto there = index_of(sketch);
    for (const auto &pattern : sketch.patterns)
        for (const auto &place : places_of(pattern))
            if (!is_out(pattern, place))
                for (const auto &id : pattern.originals) {
                    auto &copy = wanted.at({pattern.id, id, place});
                    if (!copy.empty())
                        continue;
                    const auto &original = *there.at(id);
                    // The first one looks through every ID; after that the number goes on.
                    copy = made.empty() ? new_entity(sketch, original.kind) : name_of(original.kind) + ("-" + std::to_string(++sketch.last_entity));
                    Entity entity{copy, original.kind, original.numbers, helps(original)};
                    entity.copied = Copied{pattern.id, id, place};
                    made.push_back(std::move(entity));
                }
    std::move(made.begin(), made.end(), std::back_inserter(sketch.entities));
    const auto entities = index_of(sketch);
    for (auto &entity : sketch.entities) {
        if (!entity.copied || entity.kind != Kind::spline)
            continue;
        entity.through.clear();
        for (const auto &point : entities.at(entity.copied->of)->through)
            entity.through.push_back(wanted.at({entity.copied->pattern, point, entity.copied->place}));
    }
    lay(sketch);
}

std::optional<std::string> settle_patterns(Sketch &sketch) {
    if (sketch.patterns.empty())
        return {};
    arrange(sketch);
    const bool ruled = std::any_of(sketch.constraints.begin(), sketch.constraints.end(), [&](const Constraint &rule) {
        return rule.driving && std::any_of(rule.refs.begin(), rule.refs.end(), [&](const Ref &ref) {
            const auto *entity = sketch.find(ref.entity);
            return entity && entity->copied;
        });
    });
    if (!ruled)
        return {};
    auto solved = solve(sketch);
    if (solved.status != Status::solved)
        return solved.reason;
    sketch = std::move(solved.sketch);
    return {};
}

void adopt(const Sketch &was, Sketch &now) {
    if (now.patterns.empty())
        return;
    const auto before = index_of(was), after = index_of(now);
    std::vector<std::string> made;
    for (const auto &entity : now.entities)
        if (!before.contains(entity.id) && !entity.copied)
            made.push_back(entity.id);
    for (auto &pattern : now.patterns)
        if (std::any_of(pattern.originals.begin(), pattern.originals.end(), [&](const std::string &id) {
                const auto found = after.find(id), old = before.find(id);
                return old != before.end() && (found == after.end() || apart(*found->second, *old->second) > SAME);
            }))
            pattern.originals.insert(pattern.originals.end(), made.begin(), made.end());
}

std::variant<Sketch, std::string> add_pattern(const Sketch &sketch, Pattern pattern) {
    if (auto wrong = problem(sketch, pattern))
        return std::move(*wrong);
    auto made = sketch;
    pattern.id = "pattern-" + std::to_string(++made.last_pattern);
    pattern.out.clear();
    made.patterns.push_back(std::move(pattern));
    const auto entities = index_of(made);
    complete(made.patterns.back(), made, entities);
    if (auto wrong = problem(made, made.patterns.back())) // the points of a spline count too
        return std::move(*wrong);
    arrange(made);
    return made;
}

std::variant<Sketch, std::string> change_pattern(const Sketch &sketch, const Pattern &pattern) {
    auto made = sketch;
    const auto found = by_id(made.patterns, pattern.id);
    if (found == made.patterns.end())
        return "There is no " + pattern.id + " in this sketch";
    if (auto wrong = problem(sketch, pattern))
        return std::move(*wrong);
    const auto was = *found;
    *found = pattern;
    found->originals = was.originals;
    found->clockwise = was.clockwise;
    found->out = was.circular == pattern.circular ? was.out : std::vector<Slot>{};
    arrange(made);
    return made;
}

namespace {

/** Lets the copies in some places go, and gives them the rules that hold their originals together. */
void set_free(Sketch &sketch, const std::string &pattern, const std::set<Slot> &places) {
    std::map<Slot, std::map<std::string, std::string>> copies; // by the original
    for (auto &entity : sketch.entities)
        if (entity.copied && entity.copied->pattern == pattern && places.contains(entity.copied->place)) {
            copies[entity.copied->place].emplace(entity.copied->of, entity.id);
            entity.copied.reset();
        }
    const auto rules = sketch.constraints;
    for (const auto &[place, ids] : copies)
        for (const auto &rule : rules) {
            if (!rule.driving || rule.value || rule.type == "lock" || !rule.position.empty() ||
                !std::all_of(rule.refs.begin(), rule.refs.end(), [&](const Ref &ref) { return ids.contains(ref.entity); }))
                continue;
            Constraint copy{{}, rule.type, rule.refs, {}, {}, true};
            for (auto &ref : copy.refs)
                ref.entity = ids.at(ref.entity);
            if (!holds(sketch, copy))
                continue;
            copy.id = new_rule(sketch);
            sketch.constraints.push_back(std::move(copy));
        }
}

} // namespace

std::variant<Sketch, std::string> break_copy(const Sketch &sketch, const std::string &copy) {
    const auto *entity = sketch.find(copy);
    if (!entity || !entity->copied)
        return std::string("Only a copy in a pattern has a link to break");
    const auto of = *entity->copied;
    auto made = sketch;
    set_free(made, of.pattern, {of.place});
    by_id(made.patterns, of.pattern)->out.push_back(of.place);
    return made;
}

std::variant<Sketch, std::string> break_pattern(const Sketch &sketch, const std::string &pattern) {
    const auto *of = pattern_at(sketch, pattern);
    if (!of)
        return "There is no " + pattern + " in this sketch";
    const auto places = places_of(*of);
    auto made = sketch;
    set_free(made, pattern, {places.begin(), places.end()});
    made.patterns.erase(by_id(made.patterns, pattern));
    return made;
}

std::variant<Sketch, std::string> remove_pattern(const Sketch &sketch, const std::string &pattern) {
    Edited edited{sketch};
    const auto found = by_id(edited.sketch.patterns, pattern);
    if (found == edited.sketch.patterns.end())
        return "There is no " + pattern + " in this sketch";
    edited.sketch.patterns.erase(found);
    std::vector<std::string> gone;
    for (const auto &entity : sketch.entities)
        if (entity.copied && entity.copied->pattern == pattern)
            gone.push_back(entity.id);
    drop(edited, gone);
    return std::move(edited.sketch);
}

void take_out(Sketch &sketch, const Copied &copy) {
    if (const auto pattern = by_id(sketch.patterns, copy.pattern); pattern != sketch.patterns.end() && !is_out(*pattern, copy.place))
        pattern->out.push_back(copy.place);
}

std::string name_of(const Pattern &pattern) { return "Pattern " + pattern.id.substr(pattern.id.rfind('-') + 1); }

std::optional<Asked> asked(std::string_view key) {
    if (!key.starts_with("pattern-"))
        return {};
    for (const auto &[field, name] : fields)
        if (key.ends_with(name))
            return Asked{std::string(key.substr(0, key.size() - std::string_view(name).size())), field};
    return {};
}

std::string key_of(const std::string &pattern, Asked::Field field) {
    return pattern + std::find_if(std::begin(fields), std::end(fields), [&](const auto &one) { return one.first == field; })->second;
}

double value_of(const Pattern &pattern, Asked::Field field) {
    switch (field) {
    case Asked::Field::count: return pattern.first.count;
    case Asked::Field::spacing: return pattern.first.spacing;
    case Asked::Field::count2: return pattern.second.count;
    case Asked::Field::spacing2: return pattern.second.spacing;
    case Asked::Field::total: return pattern.total;
    }
    return 0;
}

std::optional<std::string> put(Pattern &pattern, Asked::Field field, double value) {
    auto &way = field == Asked::Field::count || field == Asked::Field::spacing ? pattern.first : pattern.second;
    if (field == Asked::Field::total) {
        if (!(value > 0) || value > FULL_TURN)
            return "must be more than 0\xC2\xB0 and at most 360\xC2\xB0";
        pattern.total = value;
    } else if (field == Asked::Field::count || field == Asked::Field::count2) {
        const double whole = std::round(value);
        if (std::abs(value - whole) > SAME || !(whole >= 1) || whole > MOST_COPIES)
            return "must be a whole number from 1 to 1000";
        way.count = static_cast<int>(whole);
    } else {
        if (!(std::abs(value) >= SHORTEST) || std::abs(value) > LONGEST)
            return "must be more than 0.001 mm and at most 1 km, either way";
        way.spacing = value;
    }
    return {};
}

} // namespace sketch
