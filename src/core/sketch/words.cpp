#include "core/sketch/words.h"

#include "core/sketch/corners.h"
#include "core/sketch/outlines.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iomanip>
#include <map>
#include <numbers>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace sketch {
namespace {

using Values = std::map<std::string, std::string, std::less<>>;

/** The first letter of a name as a capital. Names begin with a plain letter; another language writes its own templates. */
std::string capital(std::string text) {
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z')
        text[0] = static_cast<char>(text[0] - 'a' + 'A');
    return text;
}

/** A, B, ... Z, AA, AB, ... */
std::string letters(std::size_t index) {
    std::string out;
    for (auto left = index + 1; left > 0; left = (left - 1) / 26)
        out.insert(out.begin(), static_cast<char>('A' + (left - 1) % 26));
    return out;
}

bool is_round(const Entity &entity) { return entity.kind == Kind::circle || entity.kind == Kind::arc; }

/** The references in the order in which the sentence of a rule names them. */
std::vector<Ref> in_order(const Constraint &rule, const Sketch &sketch) {
    auto refs = rule.refs;
    const auto is_point = [&](const Ref &ref) { return shape_of(sketch, ref) == Shape::point; };
    if (rule.type == "midpoint" || rule.type == "on" || rule.type == "distance" || rule.type == "turning_diameter")
        std::stable_partition(refs.begin(), refs.end(), is_point);
    if (rule.type == "symmetric" && std::any_of(refs.begin(), refs.end(), [&](const Ref &ref) { return !is_point(ref); }))
        std::stable_partition(refs.begin(), refs.end(), [&](const Ref &ref) { return shape_of(sketch, ref) != Shape::line; });
    return refs;
}

/** What the templates of rules that count from a place end in: the origin, the plane's 0,0, or where the origin was (R-SKT-056 C6). */
std::string place_of(const Sketch &sketch, const std::array<double, 2> &base) {
    return base == origin_of(sketch) ? ".origin" : base == std::array{0.0, 0.0} ? ".plane" : ".before";
}

/** Which template says it. */
std::string template_of(const Constraint &rule, const Sketch &sketch, const std::vector<Ref> &refs) {
    if (rule.type == "coincident") {
        const bool ends = std::all_of(refs.begin(), refs.end(), [](const Ref &ref) { return ref.spot == Spot::start || ref.spot == Spot::end; });
        return ends ? "coincident.ends" : "coincident";
    }
    if (rule.type == "lock" && shape_of(sketch, refs[0]) == Shape::point)
        if (const auto place = place_of(sketch, {rule.locked[0], rule.locked[1]}); place != ".before")
            return "lock" + place;
    const bool one = refs.size() == 1;
    if (rule.type == "angle" && one)
        return "angle.one";
    if (rule.type == "angle" && shape_of(sketch, refs[0]) == Shape::point)
        return "angle.around";
    if (is_from_origin(sketch, rule))
        return rule.type + place_of(sketch, base_of(rule));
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

/** A group of corners that one row lists (R-SKT-034 C7). */
struct CornerRow {
    std::string letter, where, rule; ///< Its letter, where its corners are, and the ID of its dimension.
    Finish finish = Finish::round;
    std::size_t count = 0; ///< How many corners it has.
};

/**
 * The rules that make the groups of corners, by their IDs, each with the key of its group: the dimension, the equal rules, and
 * what joins the corners to their sides. The dimensions of the shape, measured to its corner points, are no part of them.
 */
std::map<std::string, std::string> corner_rules(const Sketch &sketch, std::map<std::string, CornerRow> &groups) {
    std::map<std::string, std::string> owner; // entity -> key
    for (std::size_t s = 0; s < sketch.corners.size(); ++s) {
        const auto &shape = sketch.corners[s];
        for (const auto &group : shape.groups) {
            if (group.finish == Finish::sharp)
                continue;
            const auto key = std::to_string(s) + "/" + group.letter;
            auto &row = groups[key];
            row = {.letter = group.letter, .where = where(sketch, shape, group.letter), .rule = group.rule, .finish = group.finish, .count = 0};
            for (const auto &corner : shape.corners)
                if (corner.group == group.letter) {
                    ++row.count;
                    for (const auto *id : {&corner.point, &corner.piece, &corner.help})
                        if (!id->empty())
                            owner[*id] = key;
                }
        }
    }
    std::map<std::string, std::string> out;
    for (const auto &rule : sketch.constraints) {
        static const std::set<std::string, std::less<>> folded{"equal", "radius", "tangent", "coincident", "on"};
        if (!rule.position.empty() || !folded.count(rule.type))
            continue;
        for (const auto &ref : rule.refs)
            if (const auto found = owner.find(ref.entity); found != owner.end()) {
                out[rule.id] = found->second;
                break;
            }
    }
    return out;
}

} // namespace

std::string degrees(double radians) {
    std::ostringstream text;
    text << std::setprecision(5) << std::round(std::abs(radians) * 18000 / std::numbers::pi) / 100 << "°";
    return text.str();
}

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
        {"overlaid", "{a} of {b}"},
        {"projected", "projected edge of {a}"},
        {"projected.many", "projected edge {n} of {a}"},
        {"projected.point", "projected point of {a}"},
        {"projected.point.many", "projected point {n} of {a}"},
        {"projected.hole", "{a} hole {n}"},
        {"projected.circle", "{a} circle {n}"},
        {"elsewhere", "another part"},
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
        {"corners.round", "Corners {letter} ({where}) equal · R = {size}"},
        {"corners.chamfer", "Corners {letter} ({where}) equal · chamfer = {size}"},
        {"corner.round", "Corner {letter} ({where}) · R = {size}"},
        {"corner.chamfer", "Corner {letter} ({where}) · chamfer = {size}"},
        {"symmetric", "{A} and {b} are symmetric about {c}"},
        {"midpoint", "{A} is at the middle of {b}"},
        {"concentric", "{A} and {b} have the same centre"},
        {"collinear", "{A} and {b} lie on one straight line"},
        {"on", "{A} is on {b}"},
        {"lock", "{A} is locked in place"},
        {"lock.origin", "{A} is locked to the origin"},
        {"lock.plane", "{A} is locked to the plane's 0,0"},

        {"length", "{A} is {size} long"},
        {"horizontal_distance", "{A} is {size} wide"},
        {"horizontal_distance.points", "{A} and {b} are {size} apart sideways"},
        {"horizontal_distance.origin", "{A} is {size} from the origin sideways"},
        {"horizontal_distance.plane", "{A} is {size} from the plane's 0,0 sideways"},
        {"horizontal_distance.before", "{A} is {size} from where the origin was sideways"},
        {"vertical_distance", "{A} is {size} high"},
        {"vertical_distance.origin", "{A} is {size} from the origin in height"},
        {"vertical_distance.plane", "{A} is {size} from the plane's 0,0 in height"},
        {"vertical_distance.before", "{A} is {size} from where the origin was in height"},
        {"vertical_distance.points", "{A} and {b} are {size} apart in height"},
        {"distance", "{A} and {b} are {size} apart"},
        {"distance.origin", "{A} is {size} from the origin"},
        {"distance.plane", "{A} is {size} from the plane's 0,0"},
        {"distance.before", "{A} is {size} from where the origin was"},
        {"radius", "{A} has a radius of {size}"},
        {"diameter", "{A} has a diameter of {size}"},
        {"angle", "{A} and {b} are at {size}"},
        {"angle.one", "{A} is at {size}"},
        {"angle.around", "{B} is at {size} around {a}"},
        {"arc_length", "{A} is {size} long along its curve"},
        {"overall_length", "{A} and {b} are {size} long over both"},
        {"major_diameter", "{A} is {size} long"},
        {"minor_diameter", "{A} is {size} wide"},
        {"turning_diameter", "The part has a diameter of {size} at {a}"},
        {"offset", "{B} is {size} beside {a}"},

        {"and", "{a} and {b}"},
        {"comma", "{a}, {b}"},
        {"more", "{a} and {n} more"},
        {"clash", "{A}, but {b}"},
        {"clash.unknown", "{A}, but the rest of the drawing can't follow"},
        {"is", "{A} is {size}"},
        {"plus", "{a} + {b}"},
        {"chain.halves", "the two halves are {a} = {size}"},
        {"chain.two", "the two parts are {a} = {size}"},
        {"chain.many", "the {n} parts are {a} = {size}"},
        {"half.left", "left half"},
        {"half.right", "right half"},
        {"half.lower", "lower half"},
        {"half.upper", "upper half"},
        {"part.left", "left part"},
        {"part.right", "right part"},
        {"part.lower", "lower part"},
        {"part.upper", "upper part"},
        {"part.middle", "middle part"},
        {"keep.size", "Keep {size} · removes: {b}"},
        {"keep.rule", "Keep the new rule · removes: {b}"},
        {"keep.old.size", "Keep {size}"},
        {"keep.old", "Keep the drawing as it is"},
        {"keep.reference", "Show ({size}), don't enforce it"},
        {"already", "{A} already, so this rule wasn't added"},
        {"rectangle", "Rectangle {n}"},
        {"shape", "Shape {n}"},
        {"text", "Text · {a}"},
        {"width", "width"},
        {"height", "height"},
        {"size.length", "length"},
        {"size.diameter", "diameter"},
        {"size.radius", "radius"},
        {"size.angle", "angle"},
        {"size.corner", "corner radius"},
        {"size.distance", "distance"},
        {"size.offset", "offset"},
        {"size.of", "{a} of {b}"},
        {"position", "position"},
        {"position.horizontal", "horizontal position"},
        {"position.vertical", "vertical position"},
        {"of_item", "{a} {b}"},
        {"free.one", "1 thing free: {a}"},
        {"free.many", "{n} things free: {a}"},
        {"defined", "Fully defined"},
        {"disagree", "Two rules disagree"},
        {"lock.position.origin", "{A} is locked to the origin"},
        {"lock.position.plane", "{A} is locked to the plane's 0,0"},
        {"lock.position.before", "{A} is locked to where the origin was"},
        {"lock.position.to", "{A} is locked to {b}"},
        {"in_place", "Already in place"},
        {"already.all", "Everything is held in place already"},
        {"gone", "The drawing has changed, so this can't be done any longer"},
        {"dimension.first", "Click a line, a circle, or two points"},
        {"dimension.second", "Click another point, a line or a circle to measure the distance to it"},
        {"dimension.origin", "Click a point, a line or a circle to measure the distance from the origin"},
        {"dimension.none", "These have no size that can be shown. Click a line, a circle, or two points"},
        {"dimension.there", "{A} already has a size, {size}. Click to change it"},
        {"dimension.there.two", "{A} and {b} already have a size, {size}. Click to change it"},
        {"dimension.given", "The other sizes give {size} already, so this one would only measure"},
        {"dimension.same", "These are in the same place, so there is no distance between them"},
        {"size.zero", "This size must be more than 0"},
        {"angle.range", "An angle here must be more than 0° and less than 360°"},
        {"unfit", "This rule doesn't fit what is selected"},
    };
    return words;
}

Names::Names(const Sketch &sketch, const Words &words) : words_(words) {
    find_rectangles(sketch);
    name_projected(sketch);
    name_overlaid(sketch);
    for (const auto &text : sketch.texts) // SCR-SKETCH-05.A1
        names_.try_emplace(text.line, fill(words_, "text", {{"a", text.words}}));
    std::map<Kind, int> numbers;
    for (const auto &entity : sketch.entities)
        if (entity.kind == Kind::spline) {
            auto &name = names_[entity.id];
            if (!entity.source && !entity.overlay)
                name = fill(words_, "spline", {{"n", std::to_string(++numbers[Kind::spline])}});
            for (std::size_t i = 0; i < entity.through.size(); ++i)
                if (splines_.emplace(entity.through[i], entity.id).second && !entity.overlay)
                    names_[entity.through[i]] = fill(words_, "spline.point", {{"n", std::to_string(i + 1)}, {"a", name}});
        }
    for (const auto &entity : sketch.entities)
        if (!names_.count(entity.id))
            names_[entity.id] = fill(words_, name_of(entity.kind), {{"n", std::to_string(++numbers[entity.kind])}});
}

void Names::name_projected(const Sketch &sketch) {
    const auto key_of = [](const Entity &entity) -> std::string {
        if (entity.kind == Kind::circle)
            return entity.source->hole ? "projected.hole" : "projected.circle";
        return entity.kind == Kind::point ? "projected.point" : "projected";
    };
    const auto part_of = [&](const Entity &entity) { return entity.source->part.empty() ? fill(words_, "elsewhere", {}) : entity.source->part; };
    std::map<std::pair<std::string, std::string>, int> all, numbers;
    for (const auto &entity : sketch.entities)
        if (entity.source)
            ++all[{key_of(entity), part_of(entity)}];
    for (const auto &entity : sketch.entities) {
        if (!entity.source)
            continue;
        const std::pair kind(key_of(entity), part_of(entity));
        const bool counted = entity.kind != Kind::circle && all[kind] > 1;
        names_[entity.id] = fill(words_, kind.first + (counted ? ".many" : ""), {{"a", kind.second}, {"n", std::to_string(++numbers[kind])}});
    }
}

void Names::name_overlaid(const Sketch &sketch) {
    std::map<std::pair<std::string, Kind>, int> numbers;
    for (const auto &entity : sketch.entities) {
        if (!entity.overlay)
            continue;
        const auto &id = entity.overlay->overlay;
        const auto shown = std::find_if(sketch.overlays.begin(), sketch.overlays.end(), [&](const Overlay &one) { return one.id == id; });
        const auto from = shown == sketch.overlays.end() || shown->name.empty() ? fill(words_, "elsewhere", {}) : shown->name;
        const auto name = fill(words_, name_of(entity.kind), {{"n", std::to_string(++numbers[{id, entity.kind}])}});
        names_[entity.id] = fill(words_, "overlaid", {{"a", name}, {"b", from}});
    }
}

void Names::find_rectangles(const Sketch &sketch) {
    const auto all = rectangles(sketch);
    for (std::size_t i = 0; i < all.size(); ++i) {
        const auto &outline = all[i].outline;
        for (std::size_t k = 0; k < outline.size(); ++k) {
            const auto *entity = outline[k].entity;
            std::string key;
            if (entity->kind == Kind::line) {
                key = std::string("edge.") + all[i].side_of(entity);
            } else {
                std::string a = all[i].side_of(outline[k - 1].entity), b = all[i].side_of(outline[(k + 1) % outline.size()].entity);
                if (b == "top" || b == "bottom")
                    std::swap(a, b);
                key = "corner." + a + "_" + b;
                corners_.insert(entity->id);
            }
            const auto name = fill(words_, key, {});
            names_[entity->id] = all.size() == 1 ? name : fill(words_, "of_rectangle", {{"a", name}, {"n", std::to_string(i + 1)}});
        }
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

namespace {

/** The sentence of the rules of one Lock position: they say together what they are for. */
std::string position_text(const std::string &position, const Sketch &sketch, const Names &names, const Words &words, Place place) {
    Values values{{"a", fill(words, "position", {})}};
    auto base = origin_of(sketch);
    for (const auto &rule : sketch.constraints)
        if (rule.position == position) {
            if (rule.type == "lock" || is_from_origin(sketch, rule))
                base = base_of(rule);
            for (const auto &ref : rule.refs)
                if (const auto *entity = sketch.find(ref.entity); entity && entity->reference)
                    values["b"] = names.of(ref.entity);
        }
    return fill(words, "lock.position" + (values.count("b") ? ".to" : place_of(sketch, base)), values, place);
}

} // namespace

std::string sentence(const Constraint &rule, const Sketch &sketch, const Names &names, const Length &length, const Words &words, Place place) {
    if (!rule.position.empty())
        return position_text(rule.position, sketch, names, words, place);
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

std::map<std::string, Label, std::less<>> labels(const Sketch &sketch, const Words &words) {
    const Names names(sketch, words);
    std::map<std::string, const char *, std::less<>> edges;
    for (const auto &one : rectangles(sketch)) {
        edges[one.top->id] = edges[one.bottom->id] = "width";
        edges[one.left->id] = edges[one.right->id] = "height";
    }
    const auto key_of = [&](const Constraint &rule) -> std::string {
        const auto edge = edges.find(rule.refs.front().entity);
        if (rule.type == "length")
            return edge == edges.end() ? "size.length" : edge->second;
        if (rule.type == "radius")
            return names.is_corner(rule.refs.front().entity) ? "size.corner" : "size.radius";
        if (rule.type == "turning_diameter")
            return "size.diameter";
        if (rule.type == "diameter" || rule.type == "angle" || rule.type == "offset")
            return "size." + rule.type;
        if (rule.type == "overall_length" || rule.type == "major_diameter" || rule.type == "arc_length")
            return "size.length";
        if (rule.type == "minor_diameter")
            return "width";
        if (rule.refs.size() == 1 && rule.refs.front().spot == Spot::whole && (rule.type == "horizontal_distance" || rule.type == "vertical_distance"))
            return rule.type == "horizontal_distance" ? "width" : "height";
        return "size.distance";
    };
    std::map<std::string, Label, std::less<>> out;
    std::map<std::string, int> times;
    for (const auto &rule : sketch.constraints)
        if (rule.value && !rule.refs.empty()) {
            const auto what = fill(words, key_of(rule), {});
            ++times[what];
            out[rule.id] = {what, what};
        }
    for (const auto &rule : sketch.constraints)
        if (const auto found = out.find(rule.id); found != out.end() && times[found->second.what] > 1)
            found->second.said = fill(words, "size.of", {{"a", found->second.what}, {"b", names.of(rule.refs.front())}});
    return out;
}

std::vector<Row> rows(const Sketch &sketch, const Names &names, const Length &length, const Words &words) {
    std::map<std::string, CornerRow> groups;
    const auto cornered = corner_rules(sketch, groups);
    const auto corner_of = [&](const Constraint &rule) {
        const auto found = cornered.find(rule.id);
        return found == cornered.end() ? std::string() : "corners:" + found->second;
    };
    Sets equal;
    const auto is_equal = [&](const Constraint &rule) { return rule.type == "equal" && rule.driving && rule.refs.size() == 2 && corner_of(rule).empty(); };
    for (const auto &rule : sketch.constraints)
        if (is_equal(rule))
            equal.join(rule.refs[0].entity, rule.refs[1].entity);
    std::map<std::string, std::size_t> sets; // the row of an equal set, or of the rules of one Lock position
    std::size_t letter = 0;
    std::vector<Row> out;
    out.reserve(sketch.constraints.size());
    for (const auto &rule : sketch.constraints) {
        const bool locks = !rule.position.empty();
        const auto corners = corner_of(rule);
        const auto set = locks ? rule.position : !corners.empty() ? corners : is_equal(rule) ? equal.root(rule.refs[0].entity) : std::string();
        const auto known = set.empty() ? sets.end() : sets.find(set);
        auto &row = known == sets.end() ? out.emplace_back() : out[known->second];
        if (known == sets.end() && !set.empty()) {
            if (!corners.empty())
                row.letter = groups[cornered.at(rule.id)].letter;
            else if (!locks)
                row.letter = letters(letter++);
            sets.emplace(set, out.size() - 1);
        }
        row.hidden = row.rules.empty() ? rule.hidden : row.hidden && rule.hidden;
        const bool sized = corners.empty() || groups[cornered.at(rule.id)].rule == rule.id; // a group's row has the size of its dimension
        if (!corners.empty() && sized)
            row.rules.insert(row.rules.begin(), rule.id); // first, so that the row is that dimension's
        else
            row.rules.push_back(rule.id);
        row.type = locks ? "lock" : !corners.empty() ? "corners" : rule.type;
        row.driving = corners.empty() ? rule.driving : row.driving;
        if (rule.value && !locks && sized) {
            const auto size = rule.type == "angle" ? degrees(*rule.value) : length(std::abs(*rule.value));
            const auto shown = rule.type == "diameter" || rule.type == "turning_diameter" ? "Ø" + size : rule.type == "radius" ? "R" + size : size;
            row.size = rule.driving ? shown : fill(words, "reference", {{"size", shown}});
        }
        std::size_t front = 0; // the arc of a group's dimension comes first, as its rule does
        for (const auto &ref : in_order(rule, sketch)) {
            const auto there = std::find(row.items.begin(), row.items.end(), ref);
            if (!corners.empty() && sized) {
                if (there != row.items.end())
                    row.items.erase(there);
                row.items.insert(row.items.begin() + std::ptrdiff_t(front++), ref);
            } else if (there == row.items.end()) {
                row.items.push_back(ref);
            }
            const auto spline = names.spline_of(ref.entity);
            const auto &group = spline.empty() ? ref.entity : spline;
            if (std::find(row.groups.begin(), row.groups.end(), group) == row.groups.end())
                row.groups.push_back(group);
        }
        if (set.empty() || locks)
            row.text = sentence(rule, sketch, names, length, words);
    }
    for (const auto &[set, index] : sets) {
        if (set.rfind("corners:", 0) == 0) {
            const auto &group = groups[set.substr(8)];
            const auto rule = std::find_if(sketch.constraints.begin(), sketch.constraints.end(), [&](const Constraint &one) { return one.id == group.rule; });
            const auto size = rule != sketch.constraints.end() && rule->value ? length(std::abs(*rule->value)) : std::string();
            const std::string key = std::string(group.count > 1 ? "corners." : "corner.") + (group.finish == Finish::chamfer ? "chamfer" : "round");
            out[index].text = fill(words, key, {{"letter", group.letter}, {"where", group.where}, {"size", size}});
        } else if (!out[index].letter.empty()) {
            out[index].text = equal_text(out[index].items, out[index].letter, sketch, names, words);
        }
    }
    return out;
}

} // namespace sketch
