/**
 * @file
 * Reading the tutorials and finding how far a project is with one (tutorials.h).
 */
#include "core/tutorials.h"

#include "core/json_fields.h"
#include "core/naming/names.h"
#include "core/session.h"
#include "core/sketch/outlines.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core {
namespace {

using json_fields::number_of;
using json_fields::text_of;

constexpr unsigned char BYTES[] = {
#include "tutorials.inc" // made by CMake: the files of data/tutorials, each with a zero at the end
};

constexpr double SAME = 0.01; ///< Two sizes in mm that a member would call equal; 1/64 in is 0.4 mm.

constexpr std::array CONDITIONS{"feature", "rectangle", "sheet", "made"};
constexpr std::array<std::string_view, 5> DETAILS{"as", "of", "with", "in", "fix"}; ///< What a condition may say besides.

/** The features that conditions found, by the names that a tutorial gave them with `as`. */
using Found = std::map<std::string, std::string, std::less<>>;

const Feature *feature_in(const Model &model, std::string_view id) {
    for (const auto &part : model.parts)
        for (const auto &one : part->features)
            if (one->id == id)
                return one.get();
    return nullptr;
}

std::optional<sketch::Sketch> sketch_in(const Model &model, const std::string &id) {
    const auto *found = feature_in(model, id);
    if (!found || found->type != "sketch")
        return std::nullopt;
    auto read = sketch::from_json(found->params);
    auto *drawn = std::get_if<sketch::Sketch>(&read);
    return drawn ? std::optional(std::move(*drawn)) : std::nullopt;
}

/** What `@base.bottom` says: an edge of the first rectangle of a sketch, `face`, the name of a face with its outline, or `region`, its largest closed region. */
std::string piece_of(const Model &model, const std::string &id, std::string_view piece) {
    const auto drawn = sketch_in(model, id);
    if (!drawn)
        return {};
    if (piece == "region") {
        const auto all = sketch::regions(*drawn).list;
        const auto largest = std::ranges::max_element(all, {}, &sketch::Region::area);
        return largest == all.end() ? std::string() : largest->name;
    }
    for (const auto &one : sketch::rectangles(*drawn)) {
        if (piece == "face")
            return naming::region({one.top->id, one.bottom->id, one.left->id, one.right->id});
        for (const auto *edge : {one.top, one.bottom, one.left, one.right})
            if (piece == one.side_of(edge))
                return edge->id;
    }
    return {};
}

/**
 * What `{"across":0.5,"of":"@base"}` says: how far to the right half of the first rectangle of a sketch is, and `up` the same upwards. In
 * a sketch on the face with that outline, places are counted `from_middle`, as the middle of the face is its origin.
 */
std::optional<double> place_in(const Model &model, const std::string &id, bool across, double part, bool from_middle) {
    const auto drawn = sketch_in(model, id);
    if (!drawn)
        return std::nullopt;
    const auto all = sketch::rectangles(*drawn);
    if (all.empty())
        return std::nullopt;
    const std::size_t axis = across ? 0 : 1;
    const auto middle = [&](const sketch::Entity &line) { return (line.numbers[axis] + line.numbers[axis + 2]) / 2; };
    const double from = middle(across ? *all.front().left : *all.front().bottom), to = middle(across ? *all.front().right : *all.front().top);
    return from_middle ? (part - 0.5) * (to - from) : from + part * (to - from);
}

/** A text with `@base` and `@base.bottom` replaced by what the conditions found; what is not found yet stays as it is. */
std::string filled(const std::string &text, const Model &model, const Found &found) {
    const auto in_name = [](char c) { return c >= 'a' && c <= 'z'; };
    std::string result;
    for (std::size_t at = 0; at < text.size();) {
        if (text[at] != '@') {
            result += text[at++];
            continue;
        }
        const auto word = [&](std::size_t from) {
            auto end = from;
            while (end < text.size() && in_name(text[end]))
                ++end;
            return text.substr(from, end - from);
        };
        const auto name = word(at + 1);
        auto end = at + 1 + name.size();
        const auto piece = end < text.size() && text[end] == '.' ? word(end + 1) : std::string();
        end += piece.empty() ? 0 : piece.size() + 1;
        const auto known = found.find(name);
        const auto by = known == found.end() ? std::string() : piece.empty() ? known->second : piece_of(model, known->second, piece);
        result += by.empty() ? text.substr(at, end - at) : by;
        at = end;
    }
    return result;
}

json::Value filled(const json::Value &value, const Model &model, const Found &found) {
    if (const auto *text = value.as<std::string>())
        return {filled(*text, model, found)};
    if (const auto *list = value.as<json::Array>()) {
        json::Array all;
        for (const auto &one : *list)
            all.push_back(filled(one, model, found));
        return {std::move(all)};
    }
    if (const auto *object = value.as<json::Object>()) {
        for (const char *way : {"across", "up"})
            if (const auto *part = value.member(way); part && part->as<double>())
                if (const auto place = place_in(model, filled(text_of(value, "of"), model, found), way == std::string_view("across"), *part->as<double>(), value.member("from_middle") != nullptr))
                    return {*place};
        json::Object all;
        for (const auto &[name, one] : *object)
            all.emplace(name, filled(one, model, found));
        return {std::move(all)};
    }
    return value;
}

/** Whether a setting is what a condition wants: equal, null for one that is not there, one of a list of values, an object that has what the condition names of it, or a list with it. */
bool fits(const json::Value *has, const json::Value &wanted) {
    if (const auto *one_of = wanted.as<json::Array>())
        return std::ranges::any_of(*one_of, [&](const json::Value &one) { return fits(has, one); });
    if (!has)
        return std::holds_alternative<std::monostate>(wanted.content);
    if (const auto *list = has->as<json::Array>())
        return std::ranges::any_of(*list, [&](const json::Value &one) { return fits(&one, wanted); });
    if (const auto *number = wanted.as<double>())
        return has->as<double>() && std::abs(*has->as<double>() - *number) <= SAME;
    if (const auto *fields = wanted.as<json::Object>())
        return std::ranges::all_of(*fields, [&](const auto &field) { return fits(has->member(field.first), field.second); });
    return json::write(*has) == json::write(wanted);
}

/** Whether a feature is of the type of a condition and has its settings, or with `nearly` those that say which one is meant. */
bool fits(const Feature &feature, const json::Value &condition, const Model &model, const Found &found, bool nearly) {
    if (feature.type != text_of(condition, "feature") || feature.suppressed)
        return false;
    for (const char *group : {"of", "with"}) {
        const auto *wanted = condition.member(group);
        if (!wanted || (nearly && std::string_view(group) == "with"))
            continue;
        for (const auto &[name, value] : *wanted->as<json::Object>()) {
            const auto has = feature.params.find(name);
            if (!fits(has == feature.params.end() ? nullptr : &has->second, filled(value, model, found)))
                return false;
        }
    }
    return true;
}

bool has_rectangle(const Model &model, const std::string &id, const json::Array &sizes) {
    const auto drawn = sketch_in(model, id);
    if (!drawn)
        return false;
    const double a = *sizes[0].as<double>(), b = *sizes[1].as<double>();
    const auto same = [](double x, double y) { return std::abs(x - y) <= SAME; };
    return std::ranges::any_of(sketch::rectangles(*drawn), [&](const sketch::Rectangle &one) {
        const auto length = [](const sketch::Entity &line) { return std::hypot(line.numbers[2] - line.numbers[0], line.numbers[3] - line.numbers[1]); };
        const double wide = length(*one.top), high = length(*one.left);
        return !one.is_rounded() && ((same(wide, a) && same(high, b)) || (same(wide, b) && same(high, a)));
    });
}

/** How many of the conditions of a step hold, and what they found. */
struct Met {
    std::size_t count = 0;
    Found found;
};

/** Looks at the conditions from `at` on. A feature that lets all of them hold is taken before others; otherwise the last one that lets most hold. */
Met met(const json::Array &conditions, std::size_t at, const Model &model, const TutorialMarks &marks, const Found &found) {
    if (at == conditions.size())
        return {.count = 0, .found = found};
    const auto &one = conditions[at];
    const auto on = [&](const Found &with) {
        auto rest = met(conditions, at + 1, model, marks, with);
        ++rest.count;
        return rest;
    };
    if (one.member("feature")) {
        Met best{.count = 0, .found = found};
        for (const auto &part : model.parts)
            for (const auto &feature : part->features) {
                if (!fits(*feature, one, model, found, false))
                    continue;
                auto with = found;
                if (const auto name = text_of(one, "as"); !name.empty())
                    with[name] = feature->id;
                auto here = on(with);
                if (at + here.count == conditions.size())
                    return here;
                if (here.count >= best.count)
                    best = std::move(here);
            }
        return best;
    }
    bool holds = false;
    if (const auto *sizes = one.member("rectangle"))
        holds = has_rectangle(model, filled(text_of(one, "in"), model, found), *sizes->as<json::Array>());
    else if (one.member("sheet"))
        holds = !model.sheets.empty();
    else if (const auto *kinds = one.member("made"))
        holds = std::ranges::any_of(*kinds->as<json::Array>(), [&](const json::Value &kind) { return marks.made.contains(*kind.as<std::string>()); });
    return holds ? on(found) : Met{.count = 0, .found = found};
}

/** The commands that do a step: those of the step, or the one that corrects the feature that is there with another size. */
json::Value commands_of(const json::Value &step, const Model &model, const Found &found) {
    for (const auto &one : *step.member("until")->as<json::Array>()) {
        const auto *fix = one.member("fix");
        if (!fix)
            continue;
        for (const auto &part : model.parts)
            for (const auto &feature : part->features)
                if (fits(*feature, one, model, found, true)) {
                    auto with = found;
                    with["near"] = feature->id;
                    return {json::Array{filled(*fix, model, with)}};
                }
    }
    const auto *own = step.member("commands");
    return own ? filled(*own, model, found) : json::Value{json::Array{}};
}

/** Why a step cannot be used; nothing when it can. */
std::optional<std::string> wrong_in(const json::Value &step) {
    const auto &known = tutorial_controls();
    for (const char *text : {"text", "why"})
        if (text_of(step, text).empty())
            return std::string("has no `") + text + "`";
    const auto *actions = step.member("do") ? step.member("do")->as<json::Array>() : nullptr;
    if (!actions || actions->empty())
        return "has nothing to do";
    for (const auto &action : *actions) {
        if (text_of(action, "text").empty())
            return "has an action without a text";
        for (const char *name : {"control", "using"}) {
            const auto control = text_of(action, name);
            if (control.empty() ? std::string_view(name) == "control" : std::ranges::find(known, control) == known.end())
                return "points at `" + control + "`, which is not known";
        }
    }
    const auto *until = step.member("until") ? step.member("until")->as<json::Array>() : nullptr;
    if (!until || until->empty())
        return "has no condition";
    for (const auto &condition : *until) {
        const auto *fields = condition.as<json::Object>();
        if (!fields || fields->empty())
            return "has an empty condition";
        const auto kind = std::ranges::find_if(CONDITIONS, [&](const char *one) { return fields->contains(one); });
        for (const auto &[field, value] : *fields)
            if (std::ranges::find(DETAILS, field) == DETAILS.end() && (kind == CONDITIONS.end() || field != *kind))
                return "has the condition `" + field + "`, which is not known";
        if (kind == CONDITIONS.end())
            return "has a condition that says nothing";
        const auto &value = fields->at(*kind);
        const std::string_view name = *kind;
        const auto *list = value.as<json::Array>();
        const bool good = name == "feature"     ? value.as<std::string>() != nullptr
                          : name == "rectangle" ? list && list->size() == 2 && list->front().as<double>() && list->back().as<double>()
                          : name == "made"      ? list && std::ranges::all_of(*list, [](const auto &one) { return one.template as<std::string>(); })
                                                : true;
        const auto is_object = [&](const char *group) { return !condition.member(group) || condition.member(group)->as<json::Object>(); };
        if (!good || !is_object("of") || !is_object("with") || !is_object("fix"))
            return std::string("has a condition `") + *kind + "` that cannot be read";
    }
    return std::nullopt;
}

/** `view:tutorials` in the schema. */
json::Value read_tutorials(const Session & /*session*/, const json::Value & /*args*/) {
    json::Array all;
    for (const auto &one : tutorials()) {
        json::Object row{{"steps", {static_cast<double>(one.steps().size())}}};
        for (const char *field : {"id", "type", "name", "make", "finished", "picture", "minutes"})
            row.emplace(field, one.source.at(field));
        const auto sets = one.source.find("toolSets");
        row.emplace("toolSets", sets == one.source.end() ? json::Value{json::Array{}} : sets->second);
        all.push_back({std::move(row)});
    }
    json::Array controls;
    for (const auto name : tutorial_controls())
        controls.push_back({std::string(name)});
    return {json::Object{{"tutorials", {std::move(all)}}, {"controls", {std::move(controls)}}}};
}

/** `view:tutorial` in the schema. */
json::Value read_progress(const Session &session, const json::Value &args) {
    const auto id = text_of(args, "tutorial");
    const auto one = std::ranges::find(tutorials(), id, &Tutorial::id);
    if (one == tutorials().end())
        return {json::Object{}};
    TutorialMarks marks;
    if (const auto *made = args.member("made"))
        for (const auto &kind : *made->as<json::Array>())
            marks.made.insert(*kind.as<std::string>());
    if (const auto *skipped = args.member("skipped"))
        for (const auto &number : *skipped->as<json::Array>())
            marks.skipped.insert(static_cast<std::size_t>(*number.as<double>()));
    auto progress = progress_of(*one, *session.document().snapshot(), marks);
    progress.emplace("tutorial", json::Value{id});
    progress.emplace("undo", json::Value{static_cast<double>(session.document().undo_depth())});
    return {std::move(progress)};
}

} // namespace

const std::vector<std::string_view> &tutorial_controls() {
    static const std::vector<std::string_view> all{
        "view", "sketch", "plane-top", "rectangle", "sketch-value", "finish-sketch", "extrude", "extrude-distance", "extrude-operation", "extrude-ok",
        "edges", "edges-size", "edges-ok", "shell", "shell-wall", "shell-ok", "hole", "hole-ok", "step",
        "model-tab", "drawing-tab", "new-sheet", "create-sheet", "drawing-export", "export-pdf", "plan-set", "plan-export", "export", "export-files",
    };
    return all;
}

std::variant<Tutorial, Refusal> read_tutorial(std::string_view text) {
    auto source = json::parse(text);
    const auto *fields = source ? source->as<json::Object>() : nullptr;
    if (!fields)
        return Refusal{"The tutorial is not JSON."};
    const auto id = text_of(*source, "id");
    const auto refuse = [&](const std::string &why) { return Refusal{"The tutorial `" + id + "` can't be used: " + why + "."}; };
    for (const char *name : {"id", "type", "name", "make", "finished", "picture"})
        if (text_of(*source, name).empty())
            return refuse(std::string("it has no `") + name + "`");
    if (number_of(*source, "minutes", 0) <= 0)
        return refuse("it does not say how many `minutes` it takes");
    const auto *steps = source->member("steps") ? source->member("steps")->as<json::Array>() : nullptr;
    if (!steps || steps->empty())
        return refuse("it has no steps");
    for (std::size_t i = 0; i < steps->size(); ++i)
        if (const auto wrong = wrong_in((*steps)[i]))
            return refuse("step " + std::to_string(i + 1) + " " + *wrong);
    return Tutorial{.id = id, .name = text_of(*source, "name"), .type = text_of(*source, "type"), .source = *fields};
}

const std::vector<Tutorial> &tutorials() {
    static const std::vector<Tutorial> all = [] {
        std::vector<Tutorial> read;
        for (std::size_t at = 0; at < sizeof BYTES;) {
            const std::string text(reinterpret_cast<const char *>(BYTES) + at); // each file ends with a zero
            at += text.size() + 1;
            auto one = read_tutorial(text);
            if (auto *good = std::get_if<Tutorial>(&one)) // the test of the tutorials finds one that is not
                read.push_back(std::move(*good));
        }
        std::ranges::sort(read, {}, &Tutorial::id);
        return read;
    }();
    return all;
}

json::Object progress_of(const Tutorial &tutorial, const Model &model, const TutorialMarks &marks) {
    Found found;
    json::Array steps;
    std::size_t current = 0, holds = 0;
    for (std::size_t i = 0; i < tutorial.steps().size(); ++i) {
        const auto &step = tutorial.steps()[i];
        const auto &until = *step.member("until")->as<json::Array>();
        bool done = false;
        if (current == 0) {
            auto here = met(until, 0, model, marks, found);
            found = std::move(here.found);
            done = here.count == until.size() || marks.skipped.contains(i + 1);
            if (!done) {
                current = i + 1;
                holds = here.count;
            }
        }
        const auto *made = until.front().member("made");
        json::Object one{{"text", *step.member("text")},
                         {"why", *step.member("why")},
                         {"done", {done}},
                         {"do", filled(*step.member("do"), model, found)},
                         {"commands", commands_of(step, model, found)}};
        if (made)
            one.emplace("made", *made);
        steps.push_back({std::move(one)});
    }
    return {{"steps", {std::move(steps)}}, {"current", {static_cast<double>(current)}}, {"holds", {static_cast<double>(holds)}}};
}

std::vector<NamedView> tutorial_views() { return {{"tutorials", &read_tutorials}, {"tutorial", &read_progress}}; }

} // namespace core
