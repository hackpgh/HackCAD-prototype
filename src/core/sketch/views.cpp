#include "core/sketch/views.h"

#include "core/params/expression.h"
#include "core/params/views.h"
#include "core/sketch/args.h"
#include "core/sketch/commands.h"
#include "core/sketch/corner_commands.h"
#include "core/sketch/dimension_commands.h"
#include "core/sketch/dimensions.h"
#include "core/sketch/polygons.h"
#include "core/sketch/regions.h"
#include "core/sketch/solver.h"
#include "core/sketch/spline.h"
#include "core/sketch/standing.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <numbers>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::sketch_views {
namespace {

using sketch_args::pair;
using sketch_args::problem;

json::Value line(const std::vector<sketch::Vec> &corners) {
    json::Array out;
    for (const auto corner : corners)
        out.push_back(pair(corner));
    return {std::move(out)};
}

json::Value ids(const std::vector<std::string> &list) {
    json::Array out;
    for (const auto &id : list)
        out.push_back({id});
    return {std::move(out)};
}

const char *name_of(sketch::State state) {
    switch (state) {
    case sketch::State::free:
        return "free";
    case sketch::State::defined:
        return "defined";
    case sketch::State::conflict:
        break;
    }
    return "conflict";
}

/** What a sketch is to a member: also in conflict when the rules could not follow an edge that they are tied to. */
sketch::Report seen(const sketch::Sketch &sketch, const std::vector<sketch::Figure> &figures) {
    auto report = sketch::analyse(sketch, figures);
    if (report.analysis.conflicting.empty())
        report.analysis.conflicting = sketch::unmet(sketch);
    if (!report.analysis.conflicting.empty())
        report.analysis.state = sketch::State::conflict;
    return report;
}

/** How something can move: along a way, about a point, or by its size. */
json::Value directions(const std::vector<sketch::Freedom> &all) {
    json::Array out;
    for (const auto &one : all) {
        const char *kind = one.kind == sketch::Freedom::Kind::move ? "move" : one.kind == sketch::Freedom::Kind::rotate ? "turn" : "size";
        json::Object way{{"kind", {std::string(kind)}}};
        if (one.kind != sketch::Freedom::Kind::resize)
            way.emplace("at", pair({one.x, one.y}));
        out.push_back({std::move(way)});
    }
    return {std::move(out)};
}

/** The shapes with what is free of each. */
json::Value shapes(const sketch::Report &report, const std::vector<sketch::Figure> &figures) {
    json::Array out;
    for (std::size_t i = 0; i < figures.size(); ++i) {
        std::vector<std::string> missing;
        for (const auto &one : report.missing)
            if (one.figure == i)
                if (auto word = sketch::word_of(one.what); std::find(missing.begin(), missing.end(), word) == missing.end())
                    missing.push_back(std::move(word));
        const auto &ways = report.figures[i].directions;
        out.push_back({json::Object{{"name", {figures[i].name}},
                                    {"entities", ids(figures[i].entities)},
                                    {"edges", ids(figures[i].edges)},
                                    {"directions", directions(ways)},
                                    {"missing", ids(missing)},
                                    {"placed", {ways.empty() && report.analysis.state != sketch::State::conflict}}}});
    }
    return {std::move(out)};
}

/** The entities that are in another place afterwards, where they are then. */
json::Value moved(const sketch::Sketch &was, const sketch::Sketch &is) {
    std::vector<std::string> names;
    for (std::size_t i = 0; i < was.entities.size(); ++i) {
        const auto &a = was.entities[i], &b = is.entities[i];
        const bool stays = std::equal(a.numbers.begin(), a.numbers.end(), b.numbers.begin(), [](double x, double y) { return std::abs(x - y) < 1e-9; });
        const bool carried = std::any_of(b.through.begin(), b.through.end(), [&](const std::string &id) { return std::find(names.begin(), names.end(), id) != names.end(); });
        if (!stays || carried)
            names.push_back(b.id);
    }
    return sketch_views::drawn(is, &names);
}

/** A line of the list, without the IDs of its rules. */
json::Object written(const sketch::Row &row) {
    json::Array items;
    for (const auto &item : row.items) {
        json::Object one{{"entity", {item.entity}}};
        if (item.spot != sketch::Spot::whole)
            one.emplace("at", std::string(sketch::name_of(item.spot)));
        items.push_back({std::move(one)});
    }
    json::Object out{{"type", {row.type}}, {"text", {row.text}}, {"items", {std::move(items)}}, {"groups", ids(row.groups)}};
    if (!row.letter.empty())
        out.emplace("letter", row.letter);
    if (!row.size.empty())
        out.emplace("size", row.size);
    return out;
}

/** The feature with an ID, which there is, and its part. */
std::pair<std::shared_ptr<const Part>, std::shared_ptr<const Feature>> place_of(const Model &model, std::string_view id) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->id == id)
                return {part, feature};
    return {};
}

} // namespace

json::Value read_shape(const Session &session, const json::Value &given) {
    return sketch_commands::with_sketch_view(session, given, [](const Model &model, const json::Value &args, sketch::Sketch &was) -> json::Value {
        const auto request = sketch_commands::request_of(model, args);
        if (const auto *refused = std::get_if<Refusal>(&request))
            return problem(refused->reason);
        const auto result = sketch::draw(was, std::get<sketch::Request>(request));
        if (const auto *why = std::get_if<std::string>(&result))
            return problem(*why);
        const auto &drawn = std::get<sketch::Drawn>(result);
        json::Array rules, sizes;
        for (const auto &added : drawn.rules)
            rules.push_back({json::Object{{"type", {added.rule.type}}, {"at", pair(added.at)}}});
        for (const double size : drawn.sizes)
            sizes.push_back({size});
        json::Object out{{"entities", sketch_views::drawn(drawn.sketch, &drawn.entities)}, {"rules", {std::move(rules)}}, {"sizes", {std::move(sizes)}}};
        if (drawn.end)
            out.emplace("end", json::Object{{"entity", {drawn.end->entity}},
                                            {"at", {std::string(drawn.end->spot == sketch::Spot::start ? "start" : "end")}}});
        return {std::move(out)};
    });
}

json::Value drawn(const sketch::Sketch &sketch, const std::vector<std::string> *names) {
    json::Array all;
    const json::Value written = sketch::to_json(sketch)["entities"];
    const auto &entities = *written.as<json::Array>();
    for (std::size_t i = 0; i < entities.size(); ++i) {
        const auto &entity = sketch.entities[i];
        if (names && std::find(names->begin(), names->end(), entity.id) == names->end())
            continue;
        if (entity.kind != sketch::Kind::spline) {
            all.push_back(entities[i]);
            continue;
        }
        std::vector<sketch::Vec> outline;
        for (const auto &curve : sketch::curves_of(sketch, entity))
            for (const auto corner : curve.corners(curve.from, curve.to))
                outline.push_back(corner);
        auto out = *entities[i].as<json::Object>();
        out.emplace("outline", line(outline));
        all.push_back({std::move(out)});
    }
    return {std::move(all)};
}

json::Value read_edit(const Session &session, const json::Value &given) {
    return sketch_commands::with_sketch_view(session, given, [](const Model &, const json::Value &args, sketch::Sketch &was) -> json::Value {
        const auto ask = sketch_commands::ask_of(args);
        if (const auto *refused = std::get_if<Refusal>(&ask))
            return problem(refused->reason);
        const auto result = sketch::edit(was, std::get<sketch::Ask>(ask));
        if (const auto *refused = std::get_if<sketch::Refused>(&result)) {
            json::Object out{{"problem", {refused->why}}};
            if (refused->largest)
                out.emplace("largest", *refused->largest);
            return {std::move(out)};
        }
        const auto &edited = std::get<sketch::Edited>(result);
        json::Array cut;
        for (const auto &piece : edited.cut)
            cut.push_back(line(piece));
        json::Object out{{"entities", drawn(edited.sketch, &edited.entities)}, {"cut", {std::move(cut)}}, {"removed", {double(edited.removed)}}};
        if (edited.size)
            out.emplace("size", *edited.size);
        return {std::move(out)};
    });
}

json::Value read_state(const Session &session, const json::Value &args) {
    const auto sketch = sketch_commands::read(*session.document().snapshot(), *args.member("sketch")->as<std::string>());
    if (const auto *refused = std::get_if<Refusal>(&sketch))
        return problem(refused->reason);
    return {json::Object{{"state", {std::string(name_of(seen(std::get<sketch::Sketch>(sketch), {}).analysis.state))}}}};
}

json::Value read_rules(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto read = sketch_commands::read(*model, *args.member("sketch")->as<std::string>());
    if (const auto *refused = std::get_if<Refusal>(&read))
        return problem(refused->reason);
    const auto &sketch = std::get<sketch::Sketch>(read);
    const auto figures = sketch::figures(sketch);
    const auto report = seen(sketch, figures);
    const auto &state = report.analysis;
    const sketch::Names names(sketch);
    const std::set<std::string> against(state.conflicting.begin(), state.conflicting.end());
    std::set<std::string> torn; // the entities that those rules tie
    const auto [owner, feature] = place_of(*model, *args.member("sketch")->as<std::string>());
    const auto &formulas = feature->formulas;
    const auto labels = sketch::labels(sketch);
    json::Array rows, entities;
    for (const auto &row : sketch::rows(sketch, names, sketch_commands::length_of(*model))) {
        const bool conflict = std::any_of(row.rules.begin(), row.rules.end(), [&](const std::string &id) { return against.count(id) > 0; });
        if (conflict)
            for (const auto &item : row.items)
                torn.insert(item.entity);
        auto out = written(row);
        out.emplace("rules", ids(row.rules));
        if (row.hidden)
            out.emplace("hidden", true);
        if (conflict)
            out.emplace("conflict", true);
        if (!row.driving)
            out.emplace("driving", false);
        if (const auto label = labels.find(row.rules.front()); label != labels.end()) {
            out.emplace("label", label->second.what);
            const auto rule = std::find_if(sketch.constraints.begin(), sketch.constraints.end(), [&](const auto &one) { return one.id == label->first; });
            if (rule != sketch.constraints.end() && rule->value) {
                const bool angle = rule->type == "angle";
                const double value = std::abs(angle ? *rule->value * 180 / std::numbers::pi : *rule->value);
                out.emplace("value", value);
                const params::Quantity quantity{angle ? params::Kind::angle : params::Kind::length, value};
                out.emplace("written", params::written_size(*model, quantity));
                if (const auto formula = formulas.find(rule->id); formula != formulas.end()) {
                    const auto shown = params::shown_formula(*model, formula->second, owner->id, quantity);
                    out.emplace("formula", shown);
                    const auto said = shown.rfind('=', 0) == 0 ? shown.substr(1) : shown;
                    if (row.type == "corners" && !params::names_in(said).empty()) // "Corners A (top) equal · R = r_corner" (R-SKT-034 C7)
                        if (const auto at = row.text.rfind(" = "); at != std::string::npos)
                            out["text"] = json::Value{row.text.substr(0, at + 3) + said};
                }
                if (angle && !sketch::other_angles(sketch, *rule).empty())
                    out.emplace("flips", flips_of(sketch, *rule));
            }
        }
        rows.push_back({std::move(out)});
    }
    std::set<std::string> lost;
    for (const auto &entity : sketch.entities)
        if ((entity.source && entity.source->lost) || (entity.overlay && entity.overlay->lost)) {
            lost.insert(entity.id);
            lost.insert(entity.through.begin(), entity.through.end());
        }
    for (std::size_t i = 0; i < sketch.entities.size(); ++i) {
        const auto &entity = sketch.entities[i];
        const bool free = i < state.entities.size() && state.entities[i].free;
        const char *is = lost.count(entity.id) ? "source lost" : entity.overlay ? "reference" : entity.reference ? "projected" : torn.count(entity.id) ? "conflict" : free ? "free" : "defined";
        json::Object one{{"id", {entity.id}}, {"name", {names.of(entity.id)}}, {"state", {std::string(is)}}};
        if (i < state.entities.size() && !state.entities[i].directions.empty())
            one.emplace("directions", directions(state.entities[i].directions));
        entities.push_back({std::move(one)});
    }
    return {json::Object{{"state", {std::string(name_of(state.state))}},
                         {"sentence", {sketch::standing(report, figures, names)}},
                         {"shapes", shapes(report, figures)},
                         {"entities", {std::move(entities)}}, {"rows", {std::move(rows)}}}};
}

json::Value read_fits(const Session &session, const json::Value &args) {
    const auto sketch = sketch_commands::read(*session.document().snapshot(), *args.member("feature")->as<std::string>());
    if (const auto *refused = std::get_if<Refusal>(&sketch))
        return problem(refused->reason);
    const auto found = sketch::fits(std::get<sketch::Sketch>(sketch), sketch_commands::items_of(args));
    return {json::Object{{"fitting", ids(found.fitting)}, {"already", ids(found.already)}}};
}

json::Value read_rule(const Session &session, const json::Value &given) {
    return sketch_commands::with_sketch_view(session, given, [](const Model &model, const json::Value &args, sketch::Sketch &was) -> json::Value {
        auto wish = sketch_commands::wish_of(args, was);
        wish.ways = false; // only why
        const auto made = sketch::add_rule(was, wish, sketch_commands::length_of(model));
        if (const auto *clash = std::get_if<sketch::Clash>(&made)) {
            json::Object out{{"problem", {clash->why}}};
            if (!clash->rules.empty())
                out.emplace("rules", ids(clash->rules));
            return {std::move(out)};
        }
        const auto &sketch = std::get<sketch::Ruled>(made).sketch;
        return {json::Object{{"entities", moved(was, sketch)}}};
    });
}

namespace {

/** The view `sketch_clash` of a model, with the ways that `looking` lets it find. */
json::Value clash_of(const Model &model, const json::Value &given, const sketch::Looking &looking) {
    const auto ready = sketch_commands::worked(model, given);
    if (const auto *refused = std::get_if<Refusal>(&ready))
        return problem(refused->reason);
    const auto &worked = std::get<sketch_commands::Worked>(ready);
    auto read = sketch_commands::read(worked.model, *worked.args.member("feature")->as<std::string>());
    if (const auto *refused = std::get_if<Refusal>(&read))
        return problem(refused->reason);
    auto &was = std::get<sketch::Sketch>(read);
    auto wish = sketch_commands::wish_of(worked.args, was);
    wish.looking = looking;
    const auto made = sketch::add_rule(was, wish, sketch_commands::length_of(worked.model));
    const auto *clash = std::get_if<sketch::Clash>(&made);
    if (!clash)
        return {json::Object{}};
    if (clash->ways.empty())
        return problem(clash->why);
    json::Array said, ways;
    for (const auto &piece : clash->said) {
        json::Object one{{"text", {piece.text}}};
        if (!piece.rules.empty())
            one.emplace("rules", ids(piece.rules));
        said.push_back({std::move(one)});
    }
    const auto &words = sketch::english();
    const bool is_size = !clash->keep_new.empty();
    for (const auto &way : clash->ways)
        ways.push_back({json::Object{{"rules", ids(way.rules)},
                                     {"removes", {way.text}},
                                     {"text", {sketch::fill(words, is_size ? "keep.size" : "keep.rule", {{"size", clash->keep_new}, {"b", way.text}})}},
                                     {"entities", moved(was, way.sketch)}}});
    json::Object out{{"said", {std::move(said)}},
                     {"rules", ids(clash->rules)},
                     {"added", {written(clash->added)}},
                     {"ways", {std::move(ways)}},
                     {"old", {sketch::fill(words, is_size ? "keep.old.size" : "keep.old", {{"size", clash->keep_old}})}}};
    if (is_size)
        out.emplace("measure", sketch::fill(words, "keep.reference", {{"size", clash->keep_old}}));
    if (clash->more)
        out.emplace("more", json::Value{true});
    return {std::move(out)};
}

json::Value first_way(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    return clash_of(model, args, {.most = 1, .stop = stop});
}

json::Value all_ways(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    return clash_of(model, args, {.most = 0, .stop = stop});
}

} // namespace

json::Value read_clash(const Session &session, const json::Value &args) { return first_way(*session.document().snapshot(), args, {}); }

json::Value read_clash_ways(const Session &session, const json::Value &args) { return all_ways(*session.document().snapshot(), args, {}); }

std::vector<ApartView> apart_views() { return {{"sketch_clash", &first_way}, {"sketch_clash_ways", &all_ways}}; }

json::Object facts_of(const Model &model, const Feature &feature, const sketch::Sketch &sketch) {
    const auto found = sketch::regions(sketch);
    json::Array regions, crossings;
    for (const auto &region : found.list) {
        json::Array outlines;
        for (const auto &corners : region.outlines) {
            outlines.push_back(line(corners));
        }
        regions.push_back({json::Object{{"name", {region.name}},
                                        {"area", {region.area}},
                                        {"entities", ids(region.entities)},
                                        {"outlines", {std::move(outlines)}}}});
    }
    for (const auto &crossing : found.crossings)
        crossings.push_back({json::Object{{"at", pair(crossing.at)},
                                          {"entities", ids({crossing.entities.first, crossing.entities.second})}}});
    return {{"regions", {std::move(regions)}},
            {"crossings", {std::move(crossings)}},
            {"dimensions", dimensions_of(model, feature, sketch)}};
}

// trace: R-SKT-042.C4, C10
json::Array texts_of(const Model &model, const Feature &feature, const std::string &part, const sketch::Sketch &sketch) {
    json::Array all;
    for (const auto &text : sketch.texts) {
        const auto *line = sketch.find(text.line);
        if (!line)
            continue;
        const auto rule = std::find_if(sketch.constraints.begin(), sketch.constraints.end(), [&](const sketch::Constraint &one) {
            return one.type == "length" && one.driving && one.refs.size() == 1 && one.refs.front().entity == text.line;
        });
        const auto &at = line->numbers;
        const params::Quantity height{params::Kind::length, std::hypot(at[2] - at[0], at[3] - at[1])};
        const auto formula = rule == sketch.constraints.end() ? feature.formulas.end() : feature.formulas.find(rule->id);
        json::Object one{{"line", {text.line}},
                         {"words", {text.words}},
                         {"font", {text.font}},
                         {"align", {text.align}},
                         {"height", {formula == feature.formulas.end() ? params::written_size(model, height)
                                                                       : params::shown_formula(model, formula->second, part, height)}}};
        if (!text.missing.empty())
            one.emplace("missing", ids(text.missing));
        all.push_back({std::move(one)});
    }
    return all;
}

std::vector<NamedView> views() {
    return {{"sketch_shape", &read_shape}, {"sketch_edit", &read_edit},   {"sketch_state", &read_state},
            {"sketch_rules", &read_rules}, {"sketch_fits", &read_fits},   {"sketch_rule", &read_rule},
            {"sketch_clash", &read_clash}, {"sketch_clash_ways", &read_clash_ways}, {"sketch_dimension", &read_dimension},
            {"sketch_corners", &read_corners}, {"sketch_polygon", &read_polygon}};
}

} // namespace core::sketch_views
