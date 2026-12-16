#include "core/sketch/words.h"

#include "core/sketch/curves.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <numbers>
#include <optional>
#include <sstream>
#include <string_view>
#include <utility>

namespace sketch {
namespace {

using Values = std::map<std::string, std::string, std::less<>>;

/** The first letter of a name as a capital. Names begin with a plain letter; another language writes its own templates. */
std::string capital(std::string text) {
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z')
        text[0] = static_cast<char>(text[0] - 'a' + 'A');
    return text;
}

std::string key_of(const Ref &ref) { return ref.entity + "." + name_of(ref.spot); }

/** Sets that grow together. */
class Sets {
  public:
    std::string root(const std::string &one) {
        auto at = one;
        for (auto up = above_.find(at); up != above_.end(); up = above_.find(at))
            at = up->second;
        return at;
    }
    void join(const std::string &a, const std::string &b) {
        const auto from = root(a), to = root(b);
        if (from != to)
            above_[from] = to;
    }

  private:
    std::map<std::string, std::string> above_;
};

/** A, B, ... Z, AA, AB, ... */
std::string letters(std::size_t index) {
    std::string out;
    for (auto left = index + 1; left > 0; left = (left - 1) / 26)
        out.insert(out.begin(), static_cast<char>('A' + (left - 1) % 26));
    return out;
}

/** An end from which a walk around an outline goes on. */
struct Step {
    const Entity *entity;
    bool turned; ///< Walked from its end to its start.
};

/** Looks for four edges in a square arrangement, with or without arcs between them. */
class Outlines {
  public:
    explicit Outlines(const Sketch &sketch) {
        Sets places;
        for (const auto &rule : sketch.constraints)
            if (rule.type == "coincident" && rule.driving && rule.refs.size() == 2)
                places.join(key_of(rule.refs[0]), key_of(rule.refs[1]));
        for (const auto &entity : sketch.entities)
            if (entity.kind == Kind::line || entity.kind == Kind::arc)
                for (const bool at_end : {false, true}) {
                    auto &place = at_[{&entity, at_end}] = places.root(key_of({entity.id, at_end ? Spot::end : Spot::start}));
                    ends_[place].push_back({&entity, at_end});
                }
    }

    /** The outline of a rectangle that begins with a line; empty when there is none. */
    std::vector<Step> from(const Entity &line) {
        walk_ = {{&line, false}};
        return go_on(0, 1) ? walk_ : std::vector<Step>{};
    }

  private:
    static Vec way(const Step &step) {
        const auto &n = step.entity->numbers;
        const Vec along{n[2] - n[0], n[3] - n[1]};
        return unit(step.turned ? along * -1 : along);
    }

    /** Goes on from the last step; `sense` is the side on which the corners turn, 0 before the first one. */
    bool go_on(int sense, int lines) {
        const auto last = walk_.back();
        const auto place = at_.at({last.entity, !last.turned});
        if (lines == 4 && place == at_.at({walk_.front().entity, false}))
            return turns(walk_[last_line()], walk_.front()) == sense;
        for (const auto &next : ends_.at(place)) {
            if (next.entity == last.entity || next.entity->construction != walk_.front().entity->construction ||
                std::any_of(walk_.begin(), walk_.end(), [&](const Step &one) { return one.entity == next.entity; }))
                continue;
            const bool round = next.entity->kind == Kind::arc;
            if (round && last.entity->kind == Kind::arc)
                continue;
            walk_.push_back(next);
            if (round) {
                if (go_on(sense, lines))
                    return true;
            } else if (lines < 4) {
                const int turn = turns(walk_[last_line(1)], next);
                if (turn != 0 && (sense == 0 || turn == sense) && go_on(turn, lines + 1))
                    return true;
            }
            walk_.pop_back();
        }
        return false;
    }

    std::size_t last_line(std::size_t before = 0) const {
        auto i = walk_.size() - 1 - before;
        while (walk_[i].entity->kind == Kind::arc)
            --i;
        return i;
    }

    /** 1 or -1 for a corner that is about square, by its side; 0 for any other. */
    static int turns(const Step &a, const Step &b) {
        const double side = cross(way(a), way(b));
        return std::abs(side) < std::cos(15 * std::numbers::pi / 180) ? 0 : side > 0 ? 1 : -1;
    }

    std::map<std::pair<const Entity *, bool>, std::string> at_;
    std::map<std::string, std::vector<Step>> ends_;
    std::vector<Step> walk_;
};

Vec middle_of(const Entity &line) { return {(line.numbers[0] + line.numbers[2]) / 2, (line.numbers[1] + line.numbers[3]) / 2}; }

std::string degrees(double radians) {
    std::ostringstream text;
    text << std::setprecision(5) << std::round(std::abs(radians) * 18000 / std::numbers::pi) / 100 << "°";
    return text.str();
}

bool is_round(const Entity &entity) { return entity.kind == Kind::circle || entity.kind == Kind::arc; }

/** The references in the order in which the sentence of a rule names them. */
std::vector<Ref> in_order(const Constraint &rule, const Sketch &sketch) {
    auto refs = rule.refs;
    const auto is_point = [&](const Ref &ref) { return shape_of(sketch, ref) == Shape::point; };
    if (rule.type == "midpoint" || rule.type == "on" || rule.type == "distance")
        std::stable_partition(refs.begin(), refs.end(), is_point);
    if (rule.type == "symmetric" && std::any_of(refs.begin(), refs.end(), [&](const Ref &ref) { return !is_point(ref); }))
        std::stable_partition(refs.begin(), refs.end(), [&](const Ref &ref) { return shape_of(sketch, ref) != Shape::line; });
    return refs;
}

/** Which template says it. */
std::string template_of(const Constraint &rule, const Sketch &sketch, const std::vector<Ref> &refs) {
    if (rule.type == "coincident") {
        const bool ends = std::all_of(refs.begin(), refs.end(), [](const Ref &ref) { return ref.spot == Spot::start || ref.spot == Spot::end; });
        return ends ? "coincident.ends" : "coincident";
    }
    if (rule.type == "lock" && rule.locked == std::vector<double>{0, 0} && shape_of(sketch, refs[0]) == Shape::point)
        return "lock.origin";
    const bool one = refs.size() == 1;
    if (rule.type == "horizontal" || rule.type == "vertical" || rule.type == "horizontal_distance" || rule.type == "vertical_distance")
        return rule.type + (one ? "" : ".points");
    return rule.type;
}

/** The sentence of an equal set. */
std::string equal_text(const std::vector<Ref> &members, const std::string &letter, const Sketch &sketch, const Names &names, const Words &words, Place place = Place::alone) {
    if (std::all_of(members.begin(), members.end(), [&](const Ref &ref) { return names.is_corner(ref.entity); }))
        return fill(words, "equal.corners", {{"letter", letter}});
    Values values{{"a", names.of(members[0])}, {"b", names.of(members[1])}, {"letter", letter}, {"n", std::to_string(members.size())}};
    if (members.size() == 2)
        return fill(words, "equal", values, place);
    if (members.size() > 3)
        return fill(words, is_round(*sketch.find(members[0].entity)) ? "equal.many_round" : "equal.many_lines", values);
    values["c"] = names.of(members[2]);
    return fill(words, "equal.three", values);
}

} // namespace

std::string fill(const Words &words, std::string_view key, const Values &values, Place place) {
    const auto found = words.find(key);
    if (found == words.end())
        return std::string(key);
    std::string out;
    const std::string_view text = found->second;
    for (std::size_t i = 0; i < text.size();) {
        const auto close = text[i] == '{' ? text.find('}', i) : std::string_view::npos;
        if (close == std::string_view::npos) {
            out += text[i++];
            continue;
        }
        auto name = std::string(text.substr(i + 1, close - i - 1));
        const bool big = name.size() == 1 && name[0] >= 'A' && name[0] <= 'Z';
        if (big)
            name[0] = static_cast<char>(name[0] - 'A' + 'a');
        const auto value = values.find(name);
        if (value != values.end())
            out += big && place == Place::alone ? capital(value->second) : value->second;
        i = close + 1;
    }
    return out;
}

const Words &english() {
    static const Words words{
        {"edge.top", "top edge"},
        {"edge.bottom", "bottom edge"},
        {"edge.left", "left edge"},
        {"edge.right", "right edge"},
        {"corner.top_left", "top left corner"},
        {"corner.top_right", "top right corner"},
        {"corner.bottom_left", "bottom left corner"},
        {"corner.bottom_right", "bottom right corner"},
        {"of_rectangle", "{a} of Rectangle {n}"},
        {"point", "Point {n}"},
        {"line", "Line {n}"},
        {"circle", "Circle {n}"},
        {"arc", "Arc {n}"},
        {"ellipse", "Ellipse {n}"},
        {"spline", "Spline {n}"},
        {"spline.point", "point {n} of {a}"},
        {"start", "the start of {a}"},
        {"end", "the end of {a}"},
        {"center", "the centre of {a}"},
        {"reference", "({size})"},

        {"coincident", "{A} and {b} are in the same place"},
        {"coincident.ends", "{A} and {b} are joined"},
        {"horizontal", "{A} is horizontal"},
        {"horizontal.points", "{A} and {b} are level with each other"},
        {"vertical", "{A} is vertical"},
        {"vertical.points", "{A} and {b} are straight above each other"},
        {"parallel", "{A} and {b} are parallel"},
        {"perpendicular", "{A} and {b} are perpendicular"},
        {"tangent", "{A} and {b} are tangent"},
        {"equal", "{A} and {b} are equal"},
        {"equal.three", "{A}, {b} and {c} are equal"},
        {"equal.many_lines", "{n} lines marked {letter} are equal"},
        {"equal.many_round", "{n} circles and arcs marked {letter} are equal"},
        {"equal.corners", "Corners {letter} are equal"},
        {"symmetric", "{A} and {b} are symmetric about {c}"},
        {"midpoint", "{A} is at the middle of {b}"},
        {"concentric", "{A} and {b} have the same centre"},
        {"collinear", "{A} and {b} lie on one straight line"},
        {"on", "{A} is on {b}"},
        {"lock", "{A} is locked in place"},
        {"lock.origin", "{A} is locked to the origin"},

        {"length", "{A} is {size} long"},
        {"horizontal_distance", "{A} is {size} wide"},
        {"horizontal_distance.points", "{A} and {b} are {size} apart sideways"},
        {"vertical_distance", "{A} is {size} high"},
        {"vertical_distance.points", "{A} and {b} are {size} apart in height"},
        {"distance", "{A} and {b} are {size} apart"},
        {"radius", "{A} has a radius of {size}"},
        {"diameter", "{A} has a diameter of {size}"},
        {"angle", "{A} and {b} are at {size}"},
        {"overall_length", "{A} and {b} are {size} long over both"},
        {"major_diameter", "{A} is {size} long"},
        {"minor_diameter", "{A} is {size} wide"},
        {"offset", "{B} is {size} beside {a}"},

        {"and", "{a} and {b}"},
        {"comma", "{a}, {b}"},
        {"more", "{a} and {n} more"},
        {"clash", "{A}, but {b}"},
        {"clash.unknown", "{A}, but the rest of the drawing can't follow"},
        {"already", "{A} already, so this rule wasn't added"},
        {"already.all", "Everything is held in place already"},
        {"unfit", "This rule doesn't fit what is selected"},
    };
    return words;
}

Names::Names(const Sketch &sketch, const Words &words) : words_(words) {
    find_rectangles(sketch);
    std::map<Kind, int> numbers;
    for (const auto &entity : sketch.entities)
        if (entity.kind == Kind::spline) {
            const auto name = names_[entity.id] = fill(words_, "spline", {{"n", std::to_string(++numbers[Kind::spline])}});
            for (std::size_t i = 0; i < entity.through.size(); ++i)
                if (splines_.emplace(entity.through[i], entity.id).second)
                    names_[entity.through[i]] = fill(words_, "spline.point", {{"n", std::to_string(i + 1)}, {"a", name}});
        }
    for (const auto &entity : sketch.entities)
        if (!names_.count(entity.id))
            names_[entity.id] = fill(words_, name_of(entity.kind), {{"n", std::to_string(++numbers[entity.kind])}});
}

void Names::find_rectangles(const Sketch &sketch) {
    Outlines outlines(sketch);
    std::vector<std::vector<std::pair<std::string, std::string>>> all; // of each, the IDs with the keys of their names
    for (const auto &line : sketch.entities) {
        if (line.kind != Kind::line || names_.count(line.id))
            continue;
        const auto outline = outlines.from(line);
        if (outline.empty())
            continue;
        std::vector<const Entity *> edges;
        for (const auto &step : outline)
            if (step.entity->kind == Kind::line)
                edges.push_back(step.entity);
        if (std::any_of(edges.begin(), edges.end(), [&](const Entity *edge) { return names_.count(edge->id) > 0; }))
            continue;
        // The top is the edge whose middle is highest, of two at the same height the one that comes first.
        std::size_t top = 0;
        for (std::size_t i = 1; i < 4; ++i)
            if (middle_of(*edges[i]).y > middle_of(*edges[top]).y + 1e-6)
                top = i;
        const auto &one = edges[(top + 1) % 4], &other = edges[(top + 3) % 4];
        const bool left_first = middle_of(*one).x < middle_of(*other).x;
        const std::map<const Entity *, std::string> sides{{edges[top], "top"}, {edges[(top + 2) % 4], "bottom"}, {one, left_first ? "left" : "right"}, {other, left_first ? "right" : "left"}};
        auto &names = all.emplace_back();
        for (std::size_t i = 0; i < outline.size(); ++i) {
            const auto *entity = outline[i].entity;
            if (entity->kind == Kind::line) {
                names.emplace_back(entity->id, "edge." + sides.at(entity));
            } else {
                auto a = sides.at(outline[i - 1].entity), b = sides.at(outline[(i + 1) % outline.size()].entity);
                if (b == "top" || b == "bottom")
                    std::swap(a, b);
                names.emplace_back(entity->id, "corner." + a + "_" + b);
                corners_.insert(entity->id);
            }
            names_[entity->id]; // taken
        }
    }
    for (std::size_t i = 0; i < all.size(); ++i)
        for (const auto &[id, key] : all[i]) {
            const auto name = fill(words_, key, {});
            names_[id] = all.size() == 1 ? name : fill(words_, "of_rectangle", {{"a", name}, {"n", std::to_string(i + 1)}});
        }
}

std::string Names::of(const std::string &entity) const {
    const auto found = names_.find(entity);
    return found == names_.end() ? entity : found->second;
}

std::string Names::of(const Ref &ref) const {
    const auto name = of(ref.entity);
    return ref.spot == Spot::whole ? name : fill(words_, name_of(ref.spot), {{"a", name}});
}

std::string Names::spline_of(const std::string &point) const {
    const auto found = splines_.find(point);
    return found == splines_.end() ? std::string() : found->second;
}

std::string sentence(const Constraint &rule, const Sketch &sketch, const Names &names, const Length &length, const Words &words, Place place) {
    const auto refs = in_order(rule, sketch);
    if (refs.empty())
        return rule.type;
    if (rule.type == "equal" && refs.size() == 2 && !(names.is_corner(refs[0].entity) && names.is_corner(refs[1].entity)))
        return equal_text(refs, {}, sketch, names, words, place);
    const auto key = template_of(rule, sketch, refs);
    const bool joined = key == "coincident.ends"; // what is joined is named, and not its end
    Values values;
    for (std::size_t i = 0; i < refs.size() && i < 3; ++i)
        values[std::string(1, static_cast<char>('a' + i))] = joined ? names.of(refs[i].entity) : names.of(refs[i]);
    if (rule.value) {
        const auto size = rule.type == "angle" ? degrees(*rule.value) : length(std::abs(*rule.value));
        values["size"] = rule.driving ? size : fill(words, "reference", {{"size", size}});
    }
    return fill(words, key, values, place);
}

std::vector<Row> rows(const Sketch &sketch, const Names &names, const Length &length, const Words &words) {
    Sets equal;
    const auto is_equal = [](const Constraint &rule) { return rule.type == "equal" && rule.driving && rule.refs.size() == 2; };
    for (const auto &rule : sketch.constraints)
        if (is_equal(rule))
            equal.join(rule.refs[0].entity, rule.refs[1].entity);
    std::map<std::string, std::size_t> sets; // the row of an equal set
    std::vector<Row> out;
    out.reserve(sketch.constraints.size());
    for (const auto &rule : sketch.constraints) {
        const auto set = is_equal(rule) ? equal.root(rule.refs[0].entity) : std::string();
        const auto known = set.empty() ? sets.end() : sets.find(set);
        auto &row = known == sets.end() ? out.emplace_back() : out[known->second];
        if (known == sets.end() && !set.empty()) {
            row.letter = letters(sets.size());
            sets.emplace(set, out.size() - 1);
        }
        row.hidden = row.rules.empty() ? rule.hidden : row.hidden && rule.hidden;
        row.rules.push_back(rule.id);
        row.type = rule.type;
        row.driving = rule.driving;
        if (rule.value) {
            const auto size = rule.type == "angle" ? degrees(*rule.value) : length(std::abs(*rule.value));
            const auto shown = rule.type == "diameter" ? "Ø" + size : rule.type == "radius" ? "R" + size : size;
            row.size = rule.driving ? shown : fill(words, "reference", {{"size", shown}});
        }
        for (const auto &ref : in_order(rule, sketch)) {
            if (std::find(row.items.begin(), row.items.end(), ref) == row.items.end())
                row.items.push_back(ref);
            const auto spline = names.spline_of(ref.entity);
            const auto &group = spline.empty() ? ref.entity : spline;
            if (std::find(row.groups.begin(), row.groups.end(), group) == row.groups.end())
                row.groups.push_back(group);
        }
        if (set.empty())
            row.text = sentence(rule, sketch, names, length, words);
    }
    for (const auto &[set, index] : sets)
        out[index].text = equal_text(out[index].items, out[index].letter, sketch, names, words);
    return out;
}

} // namespace sketch
