// Sketches as JSON, and back.
#include "core/artwork/outlines.h"
#include "core/artwork/text.h"
#include "core/artwork/words.h"
#include "core/naming/stored.h"
#include "core/sketch/pattern.h"
#include "core/sketch/sketch.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace sketch {
namespace {

constexpr Kind kinds[] = {Kind::point, Kind::line, Kind::circle, Kind::arc, Kind::ellipse, Kind::spline};

json::Value number_list(std::initializer_list<double> numbers) {
    json::Array list;
    for (double v : numbers)
        list.push_back({v});
    return {list};
}

json::Value list_of(const std::vector<std::string> &texts) {
    json::Array list;
    for (const auto &text : texts)
        list.push_back({text});
    return {list};
}

json::Value place_json(const std::array<int, 2> &place) { return number_list({double(place[0]), double(place[1])}); }

json::Object to_json(const Entity &e) {
    const auto &n = e.numbers;
    json::Object o{{"id", {e.id}}, {"kind", {std::string(name_of(e.kind))}}};
    switch (e.kind) {
    case Kind::point:
        o["position"] = number_list({n[0], n[1]});
        break;
    case Kind::line:
        o["start"] = number_list({n[0], n[1]});
        o["end"] = number_list({n[2], n[3]});
        break;
    case Kind::circle:
    case Kind::arc:
        o["center"] = number_list({n[0], n[1]});
        o["radius"] = {n[2]};
        if (e.kind == Kind::arc) {
            o["startAngle"] = {n[3]};
            o["endAngle"] = {n[4]};
        }
        break;
    case Kind::ellipse:
        o["center"] = number_list({n[0], n[1]});
        o["focus"] = number_list({n[2], n[3]});
        o["minorRadius"] = {n[4]};
        break;
    case Kind::spline:
        o["points"] = list_of(e.through);
        break;
    }
    if (e.construction)
        o["construction"] = {true};
    if (e.reference)
        o["reference"] = {true};
    if (e.source) {
        json::Object source{{"feature", {e.source->feature}}, {"path", {e.source->path}}};
        if (e.source->hole)
            source["hole"] = {true};
        if (e.source->lost) {
            source["lost"] = {true};
            if (!e.source->part.empty())
                source["part"] = {e.source->part};
        }
        if (e.source->seen)
            source["seen"] = naming::to_json(*e.source->seen);
        if (!e.source->named.empty())
            source["named"] = {e.source->named};
        o["source"] = {std::move(source)};
    }
    if (e.overlay) {
        json::Object overlay{{"of", {e.overlay->overlay}}, {"entity", {e.overlay->entity}}};
        if (e.overlay->construction)
            overlay["construction"] = {true};
        if (e.overlay->lost)
            overlay["lost"] = {true};
        o["overlay"] = {std::move(overlay)};
    }
    if (e.copied)
        o["pattern"] = {json::Object{{"id", {e.copied->pattern}}, {"of", {e.copied->of}}, {"place", place_json(e.copied->place)}}};
    return o;
}

json::Object to_json(const Ref &r) {
    json::Object ref{{"entity", {r.entity}}};
    if (r.spot != Spot::whole)
        ref["at"] = {std::string(name_of(r.spot))};
    return ref;
}

json::Object to_json(const Constraint &c) {
    json::Array refs;
    for (const auto &r : c.refs)
        refs.push_back({to_json(r)});
    json::Object o{{"id", {c.id}}, {"type", {c.type}}, {"refs", {refs}}};
    if (c.value)
        o["value"] = {*c.value};
    if (!c.locked.empty()) {
        json::Array locked;
        for (double v : c.locked)
            locked.push_back({v});
        o["locked"] = {locked};
    }
    if (!c.driving)
        o["driving"] = {false};
    if (c.hidden)
        o["hidden"] = {true};
    if (!c.position.empty())
        o["position"] = {c.position};
    if (c.turned)
        o["turned"] = {double(c.turned)};
    if (c.label)
        o["label"] = number_list({(*c.label)[0], (*c.label)[1]});
    if (c.from)
        o["from"] = number_list({(*c.from)[0], (*c.from)[1]});
    return o;
}

/** Reads the members of one object, or says what is wrong. */
struct Reader {
    const json::Object &object;
    std::string where;
    std::string error;

    const json::Value *get(std::string_view name) {
        const auto found = object.find(name);
        return found == object.end() ? nullptr : &found->second;
    }
    bool fail(std::string_view name, std::string_view what) {
        if (error.empty())
            error = "`" + where + "." + std::string(name) + "` " + std::string(what);
        return false;
    }
    bool text(std::string_view name, std::string &out) {
        const auto *v = get(name);
        if (!v || !v->as<std::string>())
            return fail(name, "must be text");
        out = *v->as<std::string>();
        return true;
    }
    bool texts(std::string_view name, std::vector<std::string> &out) {
        const auto *v = get(name);
        const auto *list = v ? v->as<json::Array>() : nullptr;
        if (!list || !std::all_of(list->begin(), list->end(), [](const json::Value &one) { return one.as<std::string>() != nullptr; }))
            return fail(name, "must be a list of texts");
        for (const auto &one : *list)
            out.push_back(*one.as<std::string>());
        return true;
    }
    bool number(std::string_view name, std::vector<double> &out) {
        const auto *v = get(name);
        if (!v || !v->as<double>())
            return fail(name, "must be a number");
        out.push_back(*v->as<double>());
        return true;
    }
    bool pair(std::string_view name, std::vector<double> &out) {
        const auto *v = get(name);
        const auto *list = v ? v->as<json::Array>() : nullptr;
        if (!list || list->size() != 2 || !(*list)[0].as<double>() || !(*list)[1].as<double>())
            return fail(name, "must be two numbers");
        out.push_back(*(*list)[0].as<double>());
        out.push_back(*(*list)[1].as<double>());
        return true;
    }
    bool place(std::string_view name, std::array<int, 2> &out) {
        std::vector<double> at;
        if (!pair(name, at))
            return false;
        if (!std::all_of(at.begin(), at.end(), [](double one) { return one >= 0 && one < MOST_COPIES && one == std::floor(one); }))
            return fail(name, "must be two whole numbers from 0 to 999");
        out = {static_cast<int>(at[0]), static_cast<int>(at[1])};
        return true;
    }
    bool flag(std::string_view name, bool &out) {
        const auto *v = get(name);
        if (!v)
            return true;
        if (!v->as<bool>())
            return fail(name, "must be true or false");
        out = *v->as<bool>();
        return true;
    }
};

std::variant<Entity, std::string> entity_from(const json::Object &o, const std::string &where) {
    Reader r{o, where, {}};
    Entity e;
    std::string kind;
    if (!r.text("id", e.id) || !r.text("kind", kind))
        return r.error;
    const auto found = std::find_if(std::begin(kinds), std::end(kinds), [&](Kind k) { return kind == name_of(k); });
    if (found == std::end(kinds))
        return "`" + where + ".kind` is no kind of entity: " + kind;
    e.kind = *found;
    switch (e.kind) {
    case Kind::point:
        r.pair("position", e.numbers);
        break;
    case Kind::line:
        r.pair("start", e.numbers) && r.pair("end", e.numbers);
        break;
    case Kind::circle:
        r.pair("center", e.numbers) && r.number("radius", e.numbers);
        break;
    case Kind::arc:
        r.pair("center", e.numbers) && r.number("radius", e.numbers) && r.number("startAngle", e.numbers) &&
            r.number("endAngle", e.numbers);
        break;
    case Kind::ellipse:
        r.pair("center", e.numbers) && r.pair("focus", e.numbers) && r.number("minorRadius", e.numbers);
        break;
    case Kind::spline:
        r.texts("points", e.through);
        break;
    }
    if (r.flag("construction", e.construction) && r.flag("reference", e.reference) && r.get("source")) {
        const auto *from = r.get("source")->as<json::Object>();
        if (!from)
            return "`" + where + ".source` must be an object";
        Reader read{*from, where + ".source", {}};
        Source source;
        if (!read.text("feature", source.feature) || !read.text("path", source.path) || !read.flag("hole", source.hole) ||
            !read.flag("lost", source.lost) || (read.get("part") && !read.text("part", source.part)) ||
            (read.get("named") && !read.text("named", source.named)))
            return read.error;
        if (const auto *seen = read.get("seen")) {
            auto known = naming::fingerprint_from(*seen);
            if (!known)
                return "`" + where + ".source.seen` does not say what an edge looks like";
            source.seen = std::make_shared<const naming::Fingerprint>(std::move(*known));
        }
        e.source = std::move(source);
    }
    if (const auto *overlay = r.error.empty() ? r.get("overlay") : nullptr) {
        const auto *from = overlay->as<json::Object>();
        if (!from)
            return "`" + where + ".overlay` must be an object";
        Reader read{*from, where + ".overlay", {}};
        Overlaid shown;
        if (!read.text("of", shown.overlay) || !read.text("entity", shown.entity) || !read.flag("construction", shown.construction) ||
            !read.flag("lost", shown.lost))
            return read.error;
        e.overlay = std::move(shown);
    }
    if (const auto *copied = r.error.empty() ? r.get("pattern") : nullptr) {
        const auto *from = copied->as<json::Object>();
        if (!from)
            return "`" + where + ".pattern` must be an object";
        Reader read{*from, where + ".pattern", {}};
        Copied copy;
        if (!read.text("id", copy.pattern) || !read.text("of", copy.of) || !read.place("place", copy.place))
            return read.error;
        e.copied = std::move(copy);
    }
    if (!r.error.empty())
        return r.error;
    return e;
}

/** Reads a reference, or returns what is wrong. */
std::optional<std::string> read_ref(const json::Value &value, const std::string &at, Ref &out) {
    const auto *ref = value.as<json::Object>();
    if (!ref)
        return "`" + at + "` must be an object";
    Reader read{*ref, at, {}};
    std::string spot;
    if (!read.text("entity", out.entity) || (read.get("at") && !read.text("at", spot)))
        return read.error;
    for (const auto one : {Spot::start, Spot::end, Spot::center})
        if (spot == name_of(one))
            out.spot = one;
    if (read.get("at") && out.spot == Spot::whole)
        return "`" + at + ".at` must be start, end or center";
    return {};
}

std::variant<Constraint, std::string> constraint_from(const json::Object &o, const std::string &where) {
    Reader r{o, where, {}};
    Constraint c;
    if (!r.text("id", c.id) || !r.text("type", c.type) || !r.flag("driving", c.driving) || !r.flag("hidden", c.hidden) ||
        (r.get("position") && !r.text("position", c.position)))
        return r.error;
    const auto *refs = r.get("refs");
    if (!refs || !refs->as<json::Array>())
        return "`" + where + ".refs` must be a list";
    for (std::size_t i = 0; i < refs->as<json::Array>()->size(); ++i) {
        Ref out;
        if (auto wrong = read_ref((*refs->as<json::Array>())[i], where + ".refs[" + std::to_string(i) + "]", out))
            return *wrong;
        c.refs.push_back(out);
    }
    if (const auto *value = r.get("value")) {
        if (!value->as<double>())
            return "`" + where + ".value` must be a number";
        c.value = *value->as<double>();
    }
    if (r.get("turned")) {
        std::vector<double> lines;
        if (!r.number("turned", lines))
            return r.error;
        if (lines[0] != 1 && lines[0] != 2 && lines[0] != 3)
            return "`" + where + ".turned` must be 1, 2 or 3";
        c.turned = static_cast<int>(lines[0]);
    }
    if (r.get("label")) {
        std::vector<double> at;
        if (!r.pair("label", at))
            return r.error;
        c.label = {at[0], at[1]};
    }
    if (r.get("from")) {
        std::vector<double> at;
        if (!r.pair("from", at))
            return r.error;
        c.from = {at[0], at[1]};
    }
    if (const auto *locked = r.get("locked")) {
        if (!locked->as<json::Array>())
            return "`" + where + ".locked` must be a list of numbers";
        for (const auto &v : *locked->as<json::Array>()) {
            if (!v.as<double>())
                return "`" + where + ".locked` must be a list of numbers";
            c.locked.push_back(*v.as<double>());
        }
    }
    return c;
}

/** The highest number in the IDs of a list. */
template <typename List> long highest(const List &list) {
    long most = 0;
    for (const auto &one : list)
        if (const auto dash = one.id.rfind('-'); dash != std::string::npos)
            most = std::max(most, std::strtol(one.id.c_str() + dash + 1, nullptr, 10));
    return most;
}

constexpr std::pair<Finish, const char *> finishes[] = {{Finish::round, "round"}, {Finish::chamfer, "chamfer"}, {Finish::sharp, "sharp"}};

json::Value corners_json(const std::vector<Corners> &all) {
    json::Array shapes;
    for (const auto &shape : all) {
        json::Array corners, groups;
        for (const auto &c : shape.corners) {
            json::Object o{{"point", {c.point}}, {"in", {to_json(c.in)}}, {"out", {to_json(c.out)}}, {"group", {c.group}}};
            if (!c.piece.empty())
                o["piece"] = {c.piece};
            if (!c.help.empty())
                o["help"] = {c.help};
            corners.push_back({std::move(o)});
        }
        for (const auto &g : shape.groups) {
            const auto *finish = std::find_if(std::begin(finishes), std::end(finishes), [&](const auto &one) { return one.first == g.finish; });
            json::Object o{{"letter", {g.letter}}, {"finish", {std::string(finish->second)}}, {"size", {g.size}}};
            if (!g.rule.empty())
                o["rule"] = {g.rule};
            if (g.largest)
                o["largest"] = {*g.largest};
            groups.push_back({std::move(o)});
        }
        shapes.push_back({json::Object{{"corners", {std::move(corners)}}, {"groups", {std::move(groups)}}}});
    }
    return {std::move(shapes)};
}

json::Value polygons_json(const std::vector<Polygon> &all) {
    json::Array out;
    for (const auto &polygon : all) {
        json::Array sides;
        for (const auto &side : polygon.sides)
            sides.push_back({side});
        out.push_back({json::Object{{"circle", {polygon.circle}}, {"sides", {std::move(sides)}}}});
    }
    return {std::move(out)};
}

/** The polygons as the file has them; one that cannot be read is left out, and is found again from its shape (R-SKT-052 C9). */
std::vector<Polygon> polygons_from(const json::Value *value) {
    std::vector<Polygon> all;
    const auto *list = value ? value->as<json::Array>() : nullptr;
    for (const auto &one : list ? *list : json::Array{}) {
        const auto *circle = one.member("circle") ? one.member("circle")->as<std::string>() : nullptr;
        const auto *sides = one.member("sides") ? one.member("sides")->as<json::Array>() : nullptr;
        if (!circle || !sides || sides->size() < 3)
            continue;
        Polygon polygon{*circle, {}};
        for (const auto &side : *sides)
            if (const auto *id = side.as<std::string>())
                polygon.sides.push_back(*id);
        if (polygon.sides.size() == sides->size())
            all.push_back(std::move(polygon));
    }
    return all;
}

} // namespace

json::Value to_json(const OverlaidPart &part) {
    json::Object settings;
    for (const auto &[name, value] : part.settings)
        settings.emplace(name, json::Value{value});
    return {json::Object{{"part", {part.part}},
                         {"version", {part.version}},
                         {"size", {part.size}},
                         {"settings", {std::move(settings)}},
                         {"side", {part.side}},
                         {"inner", {part.inner}}}};
}

namespace {

/** The library part of an overlay; nothing with the error of `r` filled when it cannot be read. */
std::optional<OverlaidPart> overlaid_part_from(const json::Value &value, Reader &r) {
    const auto *o = value.as<json::Object>();
    if (!o) {
        r.error = "`" + r.where + ".part` must be an object";
        return std::nullopt;
    }
    Reader in{*o, r.where + ".part", {}};
    OverlaidPart part;
    if (!in.text("part", part.part) || !in.text("version", part.version) || !in.text("size", part.size) || !in.text("side", part.side) ||
        !in.flag("inner", part.inner)) {
        r.error = in.error;
        return std::nullopt;
    }
    const auto *settings = value.member("settings");
    if (const auto *all = settings ? settings->as<json::Object>() : nullptr)
        for (const auto &[name, text] : *all)
            if (const auto *formula = text.as<std::string>())
                part.settings.emplace(name, *formula);
    return part;
}

json::Value overlays_json(const std::vector<Overlay> &all) {
    json::Array out;
    for (const auto &overlay : all) {
        json::Object o{{"id", {overlay.id}}};
        if (overlay.part)
            o["part"] = to_json(*overlay.part);
        else
            o["sketch"] = {overlay.sketch};
        if (overlay.turns)
            o["rotation"] = {static_cast<double>(overlay.turns)};
        if (overlay.shift != std::array<double, 2>{0, 0})
            o["shift"] = number_list({overlay.shift[0], overlay.shift[1]});
        for (const auto &[name, is] : {std::pair{"mirrored", overlay.mirrored}, {"hidden", overlay.hidden}, {"lost", overlay.lost}, {"flipped", overlay.flipped}})
            if (is)
                o[name] = {true};
        if (!overlay.taken.empty())
            o["taken"] = list_of(overlay.taken);
        if ((overlay.lost || overlay.part) && !overlay.name.empty())
            o["name"] = {overlay.name};
        out.push_back({std::move(o)});
    }
    return {std::move(out)};
}

/** The overlays as the file has them; nothing with `error` filled when one cannot be read. */
std::vector<Overlay> overlays_from(const json::Value *value, std::string &error) {
    std::vector<Overlay> all;
    const auto *list = value ? value->as<json::Array>() : nullptr;
    for (std::size_t i = 0; list && i < list->size(); ++i) {
        const auto *o = (*list)[i].as<json::Object>();
        const auto where = "overlays[" + std::to_string(i) + "]";
        if (!o) {
            error = "`" + where + "` must be an object";
            return {};
        }
        Reader r{*o, where, {}};
        Overlay overlay;
        std::vector<double> turns{0}, shift{0, 0};
        if (r.get("rotation")) {
            turns.clear();
            r.number("rotation", turns);
        }
        if (r.get("shift")) {
            shift.clear();
            r.pair("shift", shift);
        }
        if (const auto *part = value->as<json::Array>()->at(i).member("part"))
            overlay.part = overlaid_part_from(*part, r);
        if (!r.error.empty() || !r.text("id", overlay.id) || (!overlay.part && !r.text("sketch", overlay.sketch)) || !r.flag("mirrored", overlay.mirrored) ||
            !r.flag("hidden", overlay.hidden) || !r.flag("lost", overlay.lost) || !r.flag("flipped", overlay.flipped) ||
            (r.get("taken") && !r.texts("taken", overlay.taken)) || (r.get("name") && !r.text("name", overlay.name))) {
            error = r.error;
            return {};
        }
        if (turns[0] != 0 && turns[0] != 1 && turns[0] != 2 && turns[0] != 3) {
            error = "`" + where + ".rotation` must be 0, 1, 2 or 3";
            return {};
        }
        overlay.turns = static_cast<int>(turns[0]);
        overlay.shift = {shift[0], shift[1]};
        all.push_back(std::move(overlay));
    }
    return all;
}

/** The corners as the file has them; what cannot be read is left out, and the panel finds that shape again. */
std::vector<Corners> corners_from(const json::Value *value) {
    std::vector<Corners> all;
    const auto *shapes = value ? value->as<json::Array>() : nullptr;
    const auto word = [](const json::Value &o, const char *name) {
        const auto *member = o.member(name);
        const auto *text = member ? member->as<std::string>() : nullptr;
        return text ? *text : std::string();
    };
    for (const auto &shape : shapes ? *shapes : json::Array{}) {
        Corners out;
        const auto *corners = shape.member("corners") ? shape.member("corners")->as<json::Array>() : nullptr;
        const auto *groups = shape.member("groups") ? shape.member("groups")->as<json::Array>() : nullptr;
        bool good = corners && groups;
        for (const auto &c : good ? *corners : json::Array{}) {
            Corner corner{word(c, "point"), {}, {}, word(c, "piece"), word(c, "help"), word(c, "group")};
            good = good && c.member("in") && c.member("out") && !read_ref(*c.member("in"), "in", corner.in) &&
                   !read_ref(*c.member("out"), "out", corner.out);
            out.corners.push_back(std::move(corner));
        }
        for (const auto &g : good ? *groups : json::Array{}) {
            CornerGroup group{word(g, "letter"), Finish::sharp, 0, word(g, "rule")};
            for (const auto &[finish, name] : finishes)
                if (word(g, "finish") == name)
                    group.finish = finish;
            const auto *size = g.member("size") ? g.member("size")->as<double>() : nullptr;
            group.size = size ? *size : 0;
            if (const auto *largest = g.member("largest") ? g.member("largest")->as<double>() : nullptr)
                group.largest = *largest;
            out.groups.push_back(std::move(group));
        }
        if (good)
            all.push_back(std::move(out));
    }
    return all;
}

/** The texts whose lines are there. */
json::Array texts_json(const Sketch &sketch) {
    json::Array out;
    for (const auto &text : sketch.texts) {
        const auto *line = sketch.find(text.line);
        if (!line || line->kind != Kind::line)
            continue;
        json::Object o{{"line", {text.line}}, {"words", {text.words}}, {"font", {text.font}}, {"align", {text.align}}, {"shapes", core::artwork::shapes_json(*text.shapes)}};
        if (!text.missing.empty())
            o["missing"] = list_of(text.missing);
        out.push_back({std::move(o)});
    }
    return out;
}

/** The texts as the file has them; one that cannot be read is left out, and leaves its line. */
std::vector<Text> texts_from(const json::Value *value) {
    std::vector<Text> all;
    const auto *list = value ? value->as<json::Array>() : nullptr;
    for (const auto &one : list ? *list : json::Array{}) {
        const auto *o = one.as<json::Object>();
        const auto *shapes = one.member("shapes");
        if (!o || !shapes)
            continue;
        Reader r{*o, "texts", {}};
        Text text;
        auto read = core::artwork::shapes_from(*shapes);
        if (!read || !r.text("line", text.line) || !r.text("words", text.words) || !r.text("font", text.font) || !r.text("align", text.align) ||
            !core::artwork::align_from(text.align) || (r.get("missing") && !r.texts("missing", text.missing)))
            continue;
        text.shapes = std::make_shared<const core::artwork::Shapes>(std::move(*read));
        all.push_back(std::move(text));
    }
    return all;
}

json::Object to_json(const Steps &steps) {
    json::Object o{{"angle", {steps.angle}}, {"count", {double(steps.count)}}, {"spacing", {steps.spacing}}};
    if (!steps.line.empty())
        o["line"] = {steps.line};
    return o;
}

json::Value patterns_json(const std::vector<Pattern> &all) {
    json::Array out;
    for (const auto &pattern : all) {
        json::Object o{{"id", {pattern.id}}, {"originals", list_of(pattern.originals)}, {"first", {to_json(pattern.first)}}, {"second", {to_json(pattern.second)}},
                       {"about", number_list({pattern.about[0], pattern.about[1]})}, {"total", {pattern.total}}};
        if (pattern.circular)
            o["circular"] = {true};
        if (pattern.clockwise)
            o["clockwise"] = {true};
        if (!pattern.centre.entity.empty())
            o["centre"] = {to_json(pattern.centre)};
        json::Array places;
        for (const auto &place : pattern.out)
            places.push_back(place_json(place));
        if (!places.empty())
            o["out"] = {std::move(places)};
        out.push_back({std::move(o)});
    }
    return {std::move(out)};
}

/** Reads the steps in one direction; false with the error of `r` filled when they are none. */
bool steps_from(Reader &r, const char *name, Steps &out) {
    const auto *o = r.get(name) ? r.get(name)->as<json::Object>() : nullptr;
    if (!o)
        return r.fail(name, "must be an object");
    Reader read{*o, r.where + "." + name, {}};
    std::vector<double> numbers;
    if (!read.number("angle", numbers) || !read.number("count", numbers) || !read.number("spacing", numbers) || (read.get("line") && !read.text("line", out.line))) {
        r.error = read.error;
        return false;
    }
    if (!(numbers[1] >= 1 && numbers[1] <= MOST_COPIES))
        return r.fail(name, "must have a count from 1 to 1000");
    out.angle = numbers[0];
    out.count = static_cast<int>(numbers[1]);
    out.spacing = numbers[2];
    return true;
}

std::variant<Pattern, std::string> pattern_from(const json::Object &o, const std::string &where) {
    Reader r{o, where, {}};
    Pattern pattern;
    std::vector<double> about, total;
    if (!r.text("id", pattern.id) || !r.texts("originals", pattern.originals) || !r.flag("circular", pattern.circular) || !r.flag("clockwise", pattern.clockwise) ||
        !steps_from(r, "first", pattern.first) || !steps_from(r, "second", pattern.second) || !r.pair("about", about) || !r.number("total", total))
        return r.error;
    pattern.about = {about[0], about[1]};
    pattern.total = total[0];
    if (static_cast<long>(pattern.first.count) * (pattern.circular ? 1 : pattern.second.count) > MOST_COPIES)
        return "`" + where + "` has more than 1000 places";
    if (const auto *centre = r.get("centre"))
        if (auto wrong = read_ref(*centre, where + ".centre", pattern.centre))
            return std::move(*wrong);
    const auto *out = r.get("out") ? r.get("out")->as<json::Array>() : nullptr;
    for (const auto &one : out ? *out : json::Array{}) {
        const json::Object place{{"out", one}};
        Reader read{place, where, {}};
        if (!read.place("out", pattern.out.emplace_back()))
            return read.error;
    }
    return pattern;
}

/** The patterns as the file has them; what is wrong when one cannot be read. A copy without its pattern or its original is an ordinary shape. */
std::optional<std::string> read_patterns(const json::Value *value, Sketch &sketch) {
    const auto *list = value ? value->as<json::Array>() : nullptr;
    for (std::size_t i = 0; list && i < list->size(); ++i) {
        const auto where = "patterns[" + std::to_string(i) + "]";
        const auto *o = (*list)[i].as<json::Object>();
        if (!o)
            return "`" + where + "` must be an object";
        auto read = pattern_from(*o, where);
        if (auto *error = std::get_if<std::string>(&read))
            return std::move(*error);
        sketch.patterns.push_back(std::move(std::get<Pattern>(read)));
    }
    std::unordered_map<std::string_view, const Entity *> originals;
    for (const auto &entity : sketch.entities)
        if (!entity.copied)
            originals.emplace(entity.id, &entity);
    for (auto &entity : sketch.entities) {
        if (!entity.copied)
            continue;
        const auto of = originals.find(entity.copied->of);
        if (!pattern_at(sketch, entity.copied->pattern) || of == originals.end() || of->second->kind != entity.kind)
            entity.copied.reset();
    }
    return {};
}

} // namespace

json::Object to_json(const Sketch &sketch) {
    json::Array entities, constraints;
    for (const auto &e : sketch.entities)
        entities.push_back({to_json(e)});
    for (const auto &c : sketch.constraints)
        constraints.push_back({to_json(c)});
    json::Object out{{"entities", {entities}}, {"constraints", {constraints}}};
    // Only a number that the IDs do not tell: one that was given to something that is gone.
    const auto keep = [&](const char *name, long last, const auto &list) {
        if (last > highest(list))
            out.emplace(name, json::Value{static_cast<double>(last)});
    };
    keep("lastEntity", sketch.last_entity, sketch.entities);
    keep("lastConstraint", sketch.last_rule, sketch.constraints);
    keep("lastOverlay", sketch.last_overlay, sketch.overlays);
    if (!sketch.overlays.empty())
        out.emplace("overlays", overlays_json(sketch.overlays));
    keep("lastPattern", sketch.last_pattern, sketch.patterns);
    if (!sketch.patterns.empty())
        out.emplace("patterns", patterns_json(sketch.patterns));
    if (!sketch.corners.empty())
        out.emplace("corners", corners_json(sketch.corners));
    if (!sketch.polygons.empty())
        out.emplace("polygons", polygons_json(sketch.polygons));
    if (auto texts = texts_json(sketch); !texts.empty())
        out.emplace("texts", json::Value{std::move(texts)});
    if (sketch.origin)
        out.emplace("origin", number_list({(*sketch.origin)[0], (*sketch.origin)[1]}));
    return out;
}

std::variant<Sketch, std::string> from_json(const json::Object &params) {
    Sketch sketch;
    const auto list = [&](const char *name) -> const json::Array * {
        const auto found = params.find(name);
        return found == params.end() ? nullptr : found->second.as<json::Array>();
    };
    const auto *entities = list("entities");
    const auto *constraints = list("constraints");
    if (!entities || !constraints)
        return std::string("a sketch has a list of `entities` and one of `constraints`");
    for (std::size_t i = 0; i < entities->size(); ++i) {
        const auto where = "entities[" + std::to_string(i) + "]";
        const auto *o = (*entities)[i].as<json::Object>();
        if (!o)
            return "`" + where + "` must be an object";
        auto e = entity_from(*o, where);
        if (auto *error = std::get_if<std::string>(&e))
            return *error;
        sketch.entities.push_back(std::move(std::get<Entity>(e)));
    }
    for (std::size_t i = 0; i < constraints->size(); ++i) {
        const auto where = "constraints[" + std::to_string(i) + "]";
        const auto *o = (*constraints)[i].as<json::Object>();
        if (!o)
            return "`" + where + "` must be an object";
        auto c = constraint_from(*o, where);
        if (auto *error = std::get_if<std::string>(&c))
            return *error;
        sketch.constraints.push_back(std::move(std::get<Constraint>(c)));
    }
    const auto last = [&](const char *name, const auto &of) {
        const auto found = params.find(name);
        const auto *number = found == params.end() ? nullptr : found->second.as<double>();
        return std::max(highest(of), number && *number > 0 && *number < 1e9 ? static_cast<long>(*number) : 0L);
    };
    sketch.last_entity = last("lastEntity", sketch.entities);
    sketch.last_rule = last("lastConstraint", sketch.constraints);
    const auto corners = params.find("corners");
    sketch.corners = corners_from(corners == params.end() ? nullptr : &corners->second);
    const auto polygons = params.find("polygons");
    sketch.polygons = polygons_from(polygons == params.end() ? nullptr : &polygons->second);
    const auto texts = params.find("texts");
    sketch.texts = texts_from(texts == params.end() ? nullptr : &texts->second);
    if (Reader r{params, "sketch", {}}; r.get("origin")) {
        std::vector<double> at;
        if (!r.pair("origin", at))
            return r.error;
        sketch.origin = {at[0], at[1]};
    }
    const auto overlays = params.find("overlays");
    std::string error;
    sketch.overlays = overlays_from(overlays == params.end() ? nullptr : &overlays->second, error);
    if (!error.empty())
        return error;
    sketch.last_overlay = last("lastOverlay", sketch.overlays);
    for (auto &entity : sketch.entities) { // one without its overlay is only fixed; one with it is so whatever the file says
        if (entity.overlay && std::none_of(sketch.overlays.begin(), sketch.overlays.end(), [&](const Overlay &one) { return one.id == entity.overlay->overlay; }))
            entity.overlay.reset();
        if (entity.overlay)
            entity.reference = entity.construction = true;
    }
    const auto patterns = params.find("patterns");
    if (auto wrong = read_patterns(patterns == params.end() ? nullptr : &patterns->second, sketch))
        return std::move(*wrong);
    sketch.last_pattern = last("lastPattern", sketch.patterns);
    return sketch;
}

} // namespace sketch
