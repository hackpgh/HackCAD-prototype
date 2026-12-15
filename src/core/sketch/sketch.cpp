#include "core/sketch/sketch.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <iterator>
#include <numbers>
#include <set>

namespace sketch {

std::size_t size_of(Kind kind) {
    switch (kind) {
    case Kind::point:
        return 2;
    case Kind::line:
        return 4;
    case Kind::circle:
        return 3;
    case Kind::arc:
    case Kind::ellipse:
        return 5;
    }
    return 0;
}

const char *name_of(Kind kind) {
    switch (kind) {
    case Kind::point:
        return "point";
    case Kind::line:
        return "line";
    case Kind::circle:
        return "circle";
    case Kind::arc:
        return "arc";
    case Kind::ellipse:
        return "ellipse";
    }
    return "";
}

const Entity *Sketch::find(std::string_view id) const {
    const auto found = std::find_if(entities.begin(), entities.end(), [&](const Entity &e) { return e.id == id; });
    return found == entities.end() ? nullptr : &*found;
}

namespace {

constexpr Kind kinds[] = {Kind::point, Kind::line, Kind::circle, Kind::arc, Kind::ellipse};

const char *name_of(Spot spot) {
    switch (spot) {
    case Spot::start:
        return "start";
    case Spot::end:
        return "end";
    case Spot::center:
        return "center";
    case Spot::whole:
        break;
    }
    return "";
}

/** The letter of a shape in a signature: A arc, C circle, E ellipse, L line, P point. */
char letter_of(Shape shape) {
    switch (shape) {
    case Shape::point:
        return 'P';
    case Shape::line:
        return 'L';
    case Shape::circle:
        return 'C';
    case Shape::arc:
        return 'A';
    case Shape::ellipse:
        return 'E';
    }
    return '?';
}

enum class Value { none, any, positive, non_negative };

/** A constraint type: what it needs, and the letters of the shapes it takes, sorted. */
struct Type {
    std::string_view name;
    std::string_view needs;
    std::vector<std::string_view> takes;
    Value value = Value::none;
};

const std::vector<Type> &types() {
    static const std::vector<Type> all{
        {"coincident", "two points", {"PP"}},
        {"horizontal", "a line or two points", {"L", "PP"}},
        {"vertical", "a line or two points", {"L", "PP"}},
        {"parallel", "two lines", {"LL"}},
        {"perpendicular", "two lines", {"LL"}},
        {"tangent", "a line and a circle, arc or ellipse, or two circles or arcs", {"CL", "AL", "EL", "CC", "AC", "AA"}},
        {"equal", "two lines, or two circles or arcs", {"LL", "CC", "AC", "AA"}},
        {"symmetric", "two points and a line or a third point", {"LPP", "PPP"}},
        {"midpoint", "a point and a line", {"LP"}},
        {"concentric", "arcs or circles", {"CC", "AC", "AA"}},
        {"collinear", "two lines", {"LL"}},
        {"on", "a point and a line, circle, arc or ellipse", {"LP", "CP", "AP", "EP"}},
        {"lock", "one entity or point", {}},
        {"length", "a line", {"L"}, Value::positive},
        {"horizontal_distance", "two points or a line", {"PP", "L"}, Value::any},
        {"vertical_distance", "two points or a line", {"PP", "L"}, Value::any},
        {"distance", "two points, or a point and a line, circle or arc", {"PP", "LP", "CP", "AP"}, Value::non_negative},
        {"radius", "a circle or arc", {"C", "A"}, Value::positive},
        {"diameter", "a circle or arc", {"C", "A"}, Value::positive},
        {"angle", "two lines", {"LL"}, Value::any},
        {"overall_length", "two arcs", {"AA"}, Value::positive},
        {"major_diameter", "an ellipse", {"E"}, Value::positive},
        {"minor_diameter", "an ellipse", {"E"}, Value::positive},
    };
    return all;
}

std::optional<std::string> problem_of(const Entity &e) {
    if (e.numbers.size() != size_of(e.kind))
        return e.id + ": a " + name_of(e.kind) + " has " + std::to_string(size_of(e.kind)) + " numbers, not " +
               std::to_string(e.numbers.size());
    if (!std::all_of(e.numbers.begin(), e.numbers.end(), [](double v) { return std::isfinite(v); }))
        return e.id + ": a number is not finite";
    if ((e.kind == Kind::circle || e.kind == Kind::arc) && !(e.numbers[2] > 0))
        return e.id + ": the radius must be above 0";
    if (e.kind == Kind::arc && !(e.numbers[4] > e.numbers[3] && e.numbers[4] - e.numbers[3] < 2 * std::numbers::pi))
        return e.id + ": an arc goes counter-clockwise to an end angle above its start angle, less than a turn on";
    if (e.kind == Kind::ellipse && !(e.numbers[4] > 0))
        return e.id + ": the minor radius must be above 0";
    if (e.kind == Kind::ellipse && e.numbers[0] == e.numbers[2] && e.numbers[1] == e.numbers[3])
        return e.id + ": the focus must not be the centre";
    return {};
}

} // namespace

std::optional<Shape> shape_of(const Sketch &sketch, const Ref &ref) {
    const auto *e = sketch.find(ref.entity);
    if (!e)
        return {};
    switch (ref.spot) {
    case Spot::whole:
        return static_cast<Shape>(e->kind);
    case Spot::start:
    case Spot::end:
        if (e->kind == Kind::line || e->kind == Kind::arc)
            return Shape::point;
        return {};
    case Spot::center:
        if (e->kind == Kind::circle || e->kind == Kind::arc || e->kind == Kind::ellipse)
            return Shape::point;
        return {};
    }
    return {};
}

std::optional<std::array<double, 2>> position(const Sketch &sketch, const Ref &ref) {
    if (shape_of(sketch, ref) != Shape::point)
        return {};
    const auto &n = sketch.find(ref.entity)->numbers;
    if (n.size() < 2)
        return {};
    const auto kind = sketch.find(ref.entity)->kind;
    if (kind == Kind::line && ref.spot == Spot::end)
        return std::array{n[2], n[3]};
    if (kind == Kind::arc && ref.spot != Spot::center) {
        const double a = ref.spot == Spot::start ? n[3] : n[4];
        return std::array{n[0] + n[2] * std::cos(a), n[1] + n[2] * std::sin(a)};
    }
    return std::array{n[0], n[1]};
}

std::optional<std::vector<double>> lockable(const Sketch &sketch, const Ref &ref) {
    if (!shape_of(sketch, ref))
        return {};
    if (ref.spot == Spot::whole)
        return sketch.find(ref.entity)->numbers;
    const auto at = position(sketch, ref);
    if (!at)
        return {};
    return std::vector<double>{(*at)[0], (*at)[1]};
}

std::optional<std::pair<Spot, Spot>> joint(const Sketch &sketch, const std::string &first, const std::string &second) {
    const auto ends = [&](const std::string &id) {
        std::vector<Ref> list;
        for (const auto spot : {Spot::start, Spot::end})
            if (const Ref ref{id, spot}; shape_of(sketch, ref))
                list.push_back(ref);
        return list;
    };
    for (const auto &from : ends(first)) {
        std::vector<Ref> same{from}; // every point that rules hold in this place
        for (std::size_t i = 0; i < same.size(); ++i)
            for (const auto &c : sketch.constraints)
                if (c.type == "coincident" && c.driving && c.refs.size() == 2)
                    for (const std::size_t k : {0U, 1U})
                        if (c.refs[k] == same[i] && std::find(same.begin(), same.end(), c.refs[1 - k]) == same.end())
                            same.push_back(c.refs[1 - k]);
        for (const auto &to : ends(second))
            if (std::find(same.begin(), same.end(), to) != same.end())
                return std::pair{from.spot, to.spot};
    }
    return {};
}

Constraint lock(const Sketch &sketch, std::string id, const Ref &ref) {
    return {std::move(id), "lock", {ref}, {}, lockable(sketch, ref).value_or(std::vector<double>{})};
}

std::optional<std::string> problem(const Sketch &sketch, const Constraint &c) {
    const auto type = std::find_if(types().begin(), types().end(), [&](const Type &t) { return t.name == c.type; });
    if (type == types().end())
        return "unknown constraint type: " + c.type;
    std::string letters, got;
    for (const auto &ref : c.refs) {
        const auto *e = sketch.find(ref.entity);
        if (!e)
            return c.type + ": no entity " + ref.entity;
        const auto shape = shape_of(sketch, ref);
        if (!shape)
            return c.type + ": a " + name_of(e->kind) + " has no " + name_of(ref.spot);
        letters += letter_of(*shape);
        got += std::string(got.empty() ? "" : ", ") + name_of(e->kind) +
               (ref.spot == Spot::whole ? "" : std::string(" ") + name_of(ref.spot));
    }
    std::sort(letters.begin(), letters.end());
    const bool fits = type->name == "lock" ? c.refs.size() == 1
                                           : std::find(type->takes.begin(), type->takes.end(), letters) != type->takes.end();
    if (!fits)
        return c.type + ": needs " + std::string(type->needs) + ", got " + (got.empty() ? "nothing" : got);
    for (std::size_t i = 0; i < c.refs.size(); ++i)
        for (std::size_t j = i + 1; j < c.refs.size(); ++j)
            if (c.refs[i] == c.refs[j])
                return c.type + ": names " + c.refs[i].entity + " twice";
    if (type->value == Value::none) {
        if (c.value)
            return c.type + ": takes no value";
    } else if (!c.value)
        return c.type + ": needs a value";
    else if (!std::isfinite(*c.value))
        return c.type + ": the value is not a number";
    else if (type->value == Value::positive && !(*c.value > 0))
        return c.type + ": needs a value above 0";
    else if (type->value == Value::non_negative && !(*c.value >= 0))
        return c.type + ": needs a value of 0 or more";
    if (type->name == "lock") {
        const auto held = lockable(sketch, c.refs[0]);
        if (c.locked.size() != held->size() ||
            !std::all_of(c.locked.begin(), c.locked.end(), [](double v) { return std::isfinite(v); }))
            return "lock: needs the " + std::to_string(held->size()) + " numbers of what it holds";
    } else if (!c.locked.empty())
        return c.type + ": holds no numbers";
    return {};
}

std::optional<std::string> problem(const Sketch &sketch) {
    std::set<std::string_view> ids;
    for (const auto &e : sketch.entities) {
        if (e.id.empty())
            return std::string("an entity has no ID");
        if (!ids.insert(e.id).second)
            return "two entities are called " + e.id;
        if (auto found = problem_of(e))
            return found;
    }
    std::set<std::string_view> rules;
    for (const auto &c : sketch.constraints) {
        if (c.id.empty())
            return "a " + c.type + " constraint has no ID";
        if (!rules.insert(c.id).second)
            return "two constraints are called " + c.id;
        if (auto found = problem(sketch, c))
            return found;
    }
    return {};
}

// --- JSON

namespace {

json::Value number_list(std::initializer_list<double> numbers) {
    json::Array list;
    for (double v : numbers)
        list.push_back({v});
    return {list};
}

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
    }
    if (e.construction)
        o["construction"] = {true};
    if (e.reference)
        o["reference"] = {true};
    return o;
}

json::Object to_json(const Constraint &c) {
    json::Array refs;
    for (const auto &r : c.refs) {
        json::Object ref{{"entity", {r.entity}}};
        if (r.spot != Spot::whole)
            ref["at"] = {std::string(name_of(r.spot))};
        refs.push_back({ref});
    }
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
    }
    r.flag("construction", e.construction) && r.flag("reference", e.reference);
    if (!r.error.empty())
        return r.error;
    return e;
}

std::variant<Constraint, std::string> constraint_from(const json::Object &o, const std::string &where) {
    Reader r{o, where, {}};
    Constraint c;
    if (!r.text("id", c.id) || !r.text("type", c.type) || !r.flag("driving", c.driving))
        return r.error;
    const auto *refs = r.get("refs");
    if (!refs || !refs->as<json::Array>())
        return "`" + where + ".refs` must be a list";
    for (std::size_t i = 0; i < refs->as<json::Array>()->size(); ++i) {
        const auto *ref = (*refs->as<json::Array>())[i].as<json::Object>();
        const auto at = where + ".refs[" + std::to_string(i) + "]";
        if (!ref)
            return "`" + at + "` must be an object";
        Reader read{*ref, at, {}};
        Ref out;
        std::string spot = "whole";
        if (!read.text("entity", out.entity) || (read.get("at") && !read.text("at", spot)))
            return read.error;
        if (spot == "start")
            out.spot = Spot::start;
        else if (spot == "end")
            out.spot = Spot::end;
        else if (spot == "center")
            out.spot = Spot::center;
        else if (read.get("at"))
            return "`" + at + ".at` must be start, end or center";
        c.refs.push_back(out);
    }
    if (const auto *value = r.get("value")) {
        if (!value->as<double>())
            return "`" + where + ".value` must be a number";
        c.value = *value->as<double>();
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

} // namespace

json::Object to_json(const Sketch &sketch) {
    json::Array entities, constraints;
    for (const auto &e : sketch.entities)
        entities.push_back({to_json(e)});
    for (const auto &c : sketch.constraints)
        constraints.push_back({to_json(c)});
    return {{"entities", {entities}}, {"constraints", {constraints}}};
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
    return sketch;
}

} // namespace sketch
