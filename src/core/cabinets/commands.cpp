/**
 * @file
 * The commands of cabinets, drawers and their panels.
 */
#include "core/cabinets/cabinets.h"

#include "core/bodies.h"
#include "core/command_support.h"
#include "core/eval/model_cabinets.h"
#include "core/eval/model_steps.h"
#include "core/eval/model_stock.h"
#include "core/features/shape_commands.h"
#include "core/joints/joints.h"
#include "core/library/build.h"
#include "core/params/commands.h"
#include "core/params/parameters.h"
#include "core/stock/cut.h"
#include "core/stock/library.h"
#include "core/stock/project.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace cabinets {
namespace {

using namespace core::command_support;
using core::Applied;
using core::Feature;
using core::Model;
using core::Part;
using core::Refusal;
using core::project_commands::PartNames;
using features::cabinet::drawer_role;
using features::joint::Kind;
using Stock = std::shared_ptr<const core::Source>;

std::optional<Refusal> any(const Model & /*model*/, const std::string & /*type*/, const json::Object & /*params*/) { return std::nullopt; }

/** The arguments without some of them. */
json::Value without(const json::Value &args, std::initializer_list<const char *> names) {
    auto all = *args.as<json::Object>();
    for (const char *name : names)
        all.erase(name);
    return {std::move(all)};
}

/** The sheet that new parts are made from: the one chosen for them, else that of the project. */
Stock sheet_of(const Model &model) {
    for (const auto &one : {model.next_stock, model.stock})
        if (one && stock::entry_of(*one).form == "sheet")
            return one;
    return nullptr;
}

/** A thinner sheet: the copy that the project has, else the one that came with the command, else the built-in one. */
Stock thin_sheet(const Model &model, const json::Value *given, const char *id) {
    auto sent = given ? core::read_source(*given) : nullptr;
    if (auto own = stock::own_copy(model, sent ? sent->id : id))
        return own;
    return sent ? sent : core::read_source(stock::source_json(*stock::find(stock::builtin_library(), id)));
}

/** Adds a part without a step; gives its ID. */
std::string begin_part(Model &model, PartNames &names, const std::string &called, Stock stock) {
    Part part{"part-" + next_number(model, "part"), names.take(called), {}};
    part.stock = std::move(stock);
    auto id = part.id;
    model.parts.push_back(std::make_shared<const Part>(std::move(part)));
    return id;
}

/** Adds a part with its first step; gives the ID of the step. */
std::string add_part(Applied &result, PartNames &names, const std::string &called, Feature feature, Stock stock) {
    begin_part(result.model, names, called, std::move(stock));
    auto id = feature.id;
    append(result, result.model.parts.size() - 1, std::move(feature));
    return id;
}

/** A feature of a type without settings, with the next number. */
Feature numbered(Model &model, const std::string &type, const std::string &called) {
    const auto number = next_number(model, type);
    return {type + "-" + number, type, called + " " + number, {}};
}

/** Adds a part that belongs to a cabinet or to drawers. */
void add_member(Applied &result, PartNames &names, const std::string &of, const std::string &role, Stock stock) {
    const auto called = features::cabinet::called(role);
    auto feature = numbered(result.model, PANEL, called);
    feature.params = {{"of", json::Value{of}}, {"role", json::Value{role}}};
    add_part(result, names, called, std::move(feature), std::move(stock));
}

const Part *part_with(const Model &model, std::string_view feature) { return feature.empty() ? nullptr : core::attach::part_of(model, feature); }

std::variant<Draft, Refusal> placed_cabinet(const Model &before, const json::Value &args) {
    const auto sheet = sheet_of(before);
    if (!sheet)
        return Refusal{eval::model_stock::NO_SHEET};
    Draft draft{{before, {}}, {}};
    auto &model = draft.applied.model;
    PartNames names(before);
    auto feature = numbered(model, CABINET, "Cabinet");
    take_params(feature.params, args, "create");
    feature.params.erase("back");
    if (!feature.params.contains("at"))
        feature.params.emplace("at", stock::free_place(before));
    draft.applied.name = feature.name;
    draft.id = feature.id;
    // Its formulas belong to the part, which has to be there first.
    const auto part = begin_part(model, names, features::cabinet::called("left"), sheet);
    const auto &how = step_type(CABINET);
    if (auto refusal = core::params::take_formulas(model, part, feature, args, how.sizes, how.either_way))
        return *refusal;
    append(draft.applied, model.parts.size() - 1, std::move(feature));
    for (const char *role : {"right", "bottom", "top"})
        add_member(draft.applied, names, draft.id, role, sheet);
    add_member(draft.applied, names, draft.id, "back", thin_sheet(before, args.member("back"), THIN_SHEET));
    return draft;
}

/** Drawers count from 1: takes away the parts of those after `count`, with their joints, and adds those that are missing (R-WOOD-009 C3). */
void set_count(Draft &draft, int count, const Stock &front, const Stock &box, const Stock &bottom) {
    auto &model = draft.applied.model;
    PartNames names(model);
    const auto beyond = [&](const std::shared_ptr<const Part> &part) {
        const auto *first = part->features.empty() ? nullptr : part->features.front().get();
        const auto *of = first ? eval::model_steps::text_of(first->params, "of") : nullptr;
        if (!of || *of != draft.id)
            return false;
        const auto *role = eval::model_steps::text_of(first->params, "role");
        const auto *number = first->params.contains("drawer") ? first->params.at("drawer").as<double>() : nullptr;
        return (number && *number > count) || (role && std::atoi(role->c_str()) > count);
    };
    std::erase_if(model.parts, beyond);
    for (int drawer = 1; drawer <= count; ++drawer) {
        if (drawer > 1) {
            if (!member(model, draft.id, drawer_role(drawer, "front")).empty() || !member(model, draft.id, drawer_role(drawer, "bottom")).empty())
                continue; // there already; a part that somebody deleted stays away
            add_member(draft.applied, names, draft.id, drawer_role(drawer, "front"), front);
        } else if (!member(model, draft.id, "1.bottom").empty() || !member(model, draft.id, "1.left").empty()) {
            continue;
        }
        draft.added.push_back(drawer);
        for (const char *part : {"left", "right", "boxfront", "boxback"})
            add_member(draft.applied, names, draft.id, drawer_role(drawer, part), box);
        add_member(draft.applied, names, draft.id, drawer_role(drawer, "bottom"), bottom);
        auto slides = numbered(model, SLIDES, "Slides");
        slides.params = {{"of", json::Value{draft.id}}, {"drawer", json::Value{static_cast<double>(drawer)}}};
        add_part(draft.applied, names, features::cabinet::called(drawer_role(drawer, "slides")), std::move(slides), nullptr);
    }
}

double number_in(const json::Object &object, const char *name) {
    const auto found = object.find(name);
    const auto *number = found == object.end() ? nullptr : found->second.as<double>();
    return number ? *number : 0;
}

/** The longest of some slides that the drawers of a plan have room for; empty when none fits (C7). */
json::Object longest(const eval::Plan &plan, const std::string &id, const std::vector<json::Object> &choices) {
    auto all = eval::model_cabinets::drawers_in(plan, id);
    json::Object best;
    for (const auto &one : choices) {
        if (!all)
            break;
        all->slide.length = number_in(one, "length");
        if (all->slide.length > number_in(best, "length") && features::cabinet::needed_depth(*all) <= all->in.depth + 0.001)
            best = one;
    }
    return best;
}

/** The slides that a command may choose from: those it brought from the library of the member, else the built-in ones. */
std::vector<json::Object> choices_of(const json::Value &args) {
    std::vector<json::Object> all;
    if (const auto *given = args.member("choices"); given && given->as<json::Array>())
        for (const auto &one : *given->as<json::Array>())
            all.push_back(*one.as<json::Object>());
    return all.empty() ? slides_in(library::builtin_library()) : all;
}

/** Offers a shorter slide when the chosen one is too long. */
void look_for_shorter(Draft &draft, const json::Value &args) {
    const auto plan = eval::plan_of(draft.applied.model);
    const auto *wrong = trouble(plan, draft.id);
    if (wrong && eval::model_steps::reference(*wrong, "field") == "slides")
        draft.shorter = longest(plan, draft.id, choices_of(args));
}

/** Puts a setting into the feature of a draft. */
void set_param(Model &model, const std::string &id, const char *name, json::Value value) {
    for (auto &part : model.parts)
        for (std::size_t i = 0; i < part->features.size(); ++i)
            if (part->features[i]->id == id) {
                core::project_commands::replace(part, [&](Part &one) {
                    core::project_commands::replace(one.features[i], [&](Feature &feature) { feature.params.insert_or_assign(name, std::move(value)); });
                });
                return;
            }
}

std::variant<Draft, Refusal> placed_drawers(const Model &before, const json::Value &args) {
    const auto cabinet = text(args, "cabinet");
    const auto main = core::attach::feature_of(before, cabinet);
    if (!main || main->type != CABINET)
        return Refusal{"`args.cabinet` is not a cabinet."};
    for (const auto &part : before.parts)
        for (const auto &feature : part->features)
            if (const auto *its = feature->type == DRAWERS ? eval::model_steps::text_of(feature->params, "cabinet") : nullptr; its && *its == cabinet)
                return Refusal{main->name + " has drawers already. Edit " + feature->name + " instead."};
    const auto front = part_with(before, cabinet)->stock;
    Draft draft{{before, {}}, {}};
    PartNames names(before);
    auto feature = numbered(draft.applied.model, DRAWERS, "Drawers");
    take_params(feature.params, args, "create");
    for (const char *name : {"box", "bottom", "choices"})
        feature.params.erase(name);
    draft.applied.name = feature.name;
    draft.id = add_part(draft.applied, names, features::cabinet::called("1.front"), std::move(feature), front);
    set_count(draft, static_cast<int>(number_in(*args.as<json::Object>(), "count")), front, thin_sheet(before, args.member("box"), BOX_SHEET),
              thin_sheet(before, args.member("bottom"), THIN_SHEET));
    if (!args.member("slides"))
        set_param(draft.applied.model, draft.id, "slides", json::Value{longest(eval::plan_of(draft.applied.model), draft.id, choices_of(args))});
    look_for_shorter(draft, args);
    return draft;
}

std::variant<Draft, Refusal> edited_drawers(const Model &before, const json::Value &args) {
    const auto id = text(args, "feature");
    const auto taken = without(args, {"choices"});
    auto outcome = core::shape_commands::edit_step(before, taken, DRAWERS, &any);
    if (const auto *refusal = std::get_if<Refusal>(&outcome))
        return *refusal;
    Draft draft{std::move(std::get<Applied>(outcome)), id};
    const auto now = core::attach::feature_of(draft.applied.model, id);
    const auto stock_of = [&](const char *role, const char *otherwise) {
        const auto *part = part_with(before, member(before, id, role));
        return part && part->stock ? part->stock : thin_sheet(before, nullptr, otherwise);
    };
    set_count(draft, static_cast<int>(number_in(now->params, "count")), part_with(before, id)->stock, stock_of("1.left", BOX_SHEET),
              stock_of("1.bottom", THIN_SHEET));
    look_for_shorter(draft, args);
    return draft;
}

std::variant<Draft, Refusal> edited_cabinet(const Model &before, const json::Value &args) {
    auto outcome = core::shape_commands::edit_step(before, args, CABINET, &any);
    if (const auto *refusal = std::get_if<Refusal>(&outcome))
        return *refusal;
    return Draft{std::move(std::get<Applied>(outcome)), text(args, "feature")};
}

/** The stock and the offset of one part, whatever the others have (R-WOOD-008 C5). */
std::variant<Draft, Refusal> edited_panel(const Model &before, const json::Value &args) {
    const auto id = text(args, "feature");
    const auto feature = core::attach::feature_of(before, id);
    if (!feature || (feature->type != PANEL && feature->type != CABINET && feature->type != DRAWERS))
        return Refusal{"`args.feature` is not a panel of a cabinet."};
    const auto *of = eval::model_steps::text_of(feature->params, "of");
    const auto main = of ? core::attach::feature_of(before, *of) : feature;
    if (args.member("offset") && (!main || main->type == DRAWERS))
        return Refusal{"The parts of a drawer have no offset: they follow the cabinet and the slides."};
    auto outcome = core::shape_commands::edit_step(before, without(args, {"stock"}), feature->type, &any);
    if (const auto *refusal = std::get_if<Refusal>(&outcome))
        return *refusal;
    Draft draft{std::move(std::get<Applied>(outcome)), main ? main->id : id};
    auto &model = draft.applied.model;
    const auto part_id = part_id_of(before, id);
    draft.applied.name = part_with(before, id)->name;
    if (const auto *given = args.member("stock")) {
        auto chosen = core::read_source(*given);
        if (auto own = stock::own_copy(before, chosen->id)) // a stock has one size in a project
            chosen = std::move(own);
        for (auto &part : model.parts)
            if (part->id == part_id)
                core::project_commands::replace(part, [&](Part &one) { one.stock = chosen; });
        core::params::settle(model, {part_id + ".stock"});
    }
    return draft;
}

/** The joints of one sort of a set: which parts take the others in. */
struct Sort {
    Kind kind;
    std::vector<std::pair<const char *, const char *>> pairs;
};

/** Of the cabinet (R-WOOD-008 C2). The back gets longer before it gets wider, so that it ends as a whole rectangle. */
const std::vector<Sort> &cabinet_joints() {
    static const std::vector<Sort> all{{Kind::dado, {{"left", "bottom"}, {"right", "bottom"}}},
                                       {Kind::rabbet, {{"left", "top"}, {"right", "top"}}},
                                       {Kind::dado, {{"left", "back"}, {"right", "back"}, {"top", "back"}, {"bottom", "back"}}}};
    return all;
}

/** Of one drawer (R-WOOD-009 C5). */
const std::vector<Sort> &drawer_joints() {
    static const std::vector<Sort> all{{Kind::rabbet, {{"left", "boxfront"}, {"right", "boxfront"}, {"left", "boxback"}, {"right", "boxback"}}},
                                       {Kind::dado, {{"left", "bottom"}, {"right", "bottom"}, {"boxfront", "bottom"}, {"boxback", "bottom"}}}};
    return all;
}

json::Object at_depth() { return {{"depth", json::Value{features::cabinet::GROOVE}}}; }

/** Adds joints of one kind to a draft; the reason when it cannot. */
std::optional<Refusal> join(Draft &draft, Kind kind, const std::vector<joints::Pair> &pairs, json::Object settings, std::vector<std::string> &made) {
    if (pairs.empty())
        return std::nullopt;
    auto joined = joints::of_kind(draft.applied.model, kind, pairs, std::move(settings));
    if (const auto *refusal = std::get_if<Refusal>(&joined))
        return *refusal;
    auto &all = std::get<joints::Draft>(joined);
    draft.applied.model = std::move(all.applied.model);
    made.insert(made.end(), all.joints.begin(), all.joints.end());
    return std::nullopt;
}

std::shared_ptr<const Feature> joint_between(const Model &model, const std::string &first, const std::string &second) {
    for (const auto &part : model.parts)
        for (const auto &one : part->features)
            if (one->type == joints::TYPE && *eval::model_steps::text_of(one->params, "first") == first &&
                *eval::model_steps::text_of(one->params, "second") == second)
                return one;
    return nullptr;
}

/** The joints of new drawers: as they start, or, for drawers beside others, as those of the first one are now. */
std::optional<Refusal> join_drawers(Draft &draft, std::vector<std::string> &made) {
    const bool first = !draft.added.empty() && draft.added.front() == 1;
    const auto pair_in = [&](int drawer, const std::pair<const char *, const char *> &roles) {
        return joints::Pair{member(draft.applied.model, draft.id, drawer_role(drawer, roles.first)),
                            member(draft.applied.model, draft.id, drawer_role(drawer, roles.second))};
    };
    for (const auto &[kind, roles] : drawer_joints()) {
        if (first) {
            std::vector<joints::Pair> all;
            for (const int drawer : draft.added)
                for (const auto &one : roles)
                    all.push_back(pair_in(drawer, one));
            if (auto refusal = join(draft, kind, all, at_depth(), made))
                return refusal;
            continue;
        }
        for (const auto &one : roles) {
            const auto pattern = pair_in(1, one);
            const auto like = joint_between(draft.applied.model, pattern.first, pattern.second);
            if (!like)
                continue; // taken away there, so it is not wanted here
            auto settings = like->params;
            for (const auto &[name, kept] : like->formulas)
                if (const auto *formula = kept.member("formula"))
                    settings.insert_or_assign(name, *formula);
            std::vector<joints::Pair> all;
            for (const int drawer : draft.added)
                all.push_back(pair_in(drawer, one));
            const auto *word = eval::model_steps::text_of(like->params, "kind");
            if (auto refusal = join(draft, features::joint::kind_named(word ? *word : "").value_or(kind), all, std::move(settings), made))
                return refusal;
        }
    }
    return std::nullopt;
}

/** The joints of the parts of a cabinet or of drawers that are there. */
std::vector<std::string> joints_of(const Model &model, std::string_view id) {
    std::set<std::string, std::less<>> parts{std::string(id)};
    std::vector<std::string> all;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features) {
            if (const auto *of = eval::model_steps::text_of(feature->params, "of"); of && *of == id)
                parts.insert(feature->id);
            const auto *second = feature->type == joints::TYPE ? eval::model_steps::text_of(feature->params, "second") : nullptr;
            if (second && parts.contains(*second))
                all.push_back(feature->id);
        }
    return all;
}

/** The command by its type: the parts, then their joints; refused when one of them cannot be made. */
Outcome done(const Model &before, const std::string &type, const json::Value &args) {
    auto drafting = drafted(before, type, args);
    if (const auto *refusal = std::get_if<Refusal>(&drafting))
        return *refusal;
    auto &draft = std::get<Draft>(drafting);
    const auto plan = eval::plan_of(draft.applied.model);
    if (const auto *wrong = trouble(plan, draft.id)) {
        const auto name = draft.shorter.find("name");
        return Refusal{wrong->problem->reason + (name == draft.shorter.end() ? "" : ". The longest that fits is " + *name->second.as<std::string>())};
    }
    std::vector<std::string> made;
    if (type == "add_cabinet") {
        for (const auto &[kind, roles] : cabinet_joints()) {
            std::vector<joints::Pair> pairs;
            for (const auto &[first, second] : roles)
                pairs.push_back({member(draft.applied.model, draft.id, first), member(draft.applied.model, draft.id, second)});
            if (auto refusal = join(draft, kind, pairs, at_depth(), made))
                return *refusal;
        }
    } else if (!draft.added.empty()) {
        if (auto refusal = join_drawers(draft, made))
            return *refusal;
    }
    if (auto refusal = joints::unbuilt(draft.applied.model, joints_of(draft.applied.model, draft.id)))
        return *refusal;
    return std::move(draft.applied);
}

Outcome add_cabinet(const Model &before, const json::Value &args) { return done(before, "add_cabinet", args); }
Outcome edit_cabinet(const Model &before, const json::Value &args) { return done(before, "edit_cabinet", args); }
Outcome add_drawers(const Model &before, const json::Value &args) { return done(before, "add_drawers", args); }
Outcome edit_drawers(const Model &before, const json::Value &args) { return done(before, "edit_drawers", args); }
Outcome edit_panel(const Model &before, const json::Value &args) { return done(before, "edit_panel", args); }

} // namespace

std::variant<Draft, Refusal> drafted(const Model &before, const std::string &type, const json::Value &args) {
    return type == "add_cabinet"    ? placed_cabinet(before, args)
           : type == "edit_cabinet" ? edited_cabinet(before, args)
           : type == "add_drawers"  ? placed_drawers(before, args)
           : type == "edit_drawers" ? edited_drawers(before, args)
                                    : edited_panel(before, args);
}

const eval::Step *trouble(const eval::Plan &plan, std::string_view id) {
    for (const auto &body : plan.bodies)
        if (!body.steps.empty())
            if (const auto &step = body.steps.front(); step.problem && (step.id == id || eval::model_steps::reference(step, "of") == id))
                return &step;
    return nullptr;
}

std::string member(const Model &model, std::string_view id, std::string_view role) {
    if (role == "left" || role == "1.front")
        if (const auto main = core::attach::feature_of(model, id); main && main->type == (role == "left" ? CABINET : DRAWERS))
            return main->id;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features) {
            const auto *of = feature->type == PANEL ? eval::model_steps::text_of(feature->params, "of") : nullptr;
            if (of && *of == id && *eval::model_steps::text_of(feature->params, "role") == role)
                return feature->id;
        }
    return {};
}

std::vector<json::Object> slides_in(const library::Library &library) {
    std::vector<json::Object> all;
    for (const auto &part : library.parts) {
        if (std::ranges::find(part.tags, SLIDE_TAG) == part.tags.end())
            continue;
        for (const auto &size : part.sizes) {
            const auto values = library::values_of(part, size.name);
            const auto *known = std::get_if<std::map<std::string, double, std::less<>>>(&values);
            if (!known || !known->contains("length") || !known->contains("gap"))
                continue;
            json::Object one{{"id", json::Value{part.id}}, {"size", json::Value{size.name}}, {"name", json::Value{size.name}}};
            for (const char *name : {"length", "gap", "travel", "height"})
                if (const auto found = known->find(name); found != known->end())
                    one.emplace(name, json::Value{found->second});
            all.push_back(std::move(one));
        }
    }
    std::ranges::stable_sort(all, {}, [](const json::Object &one) { return number_in(one, "length"); });
    return all;
}

std::vector<core::Command> commands() {
    return {{"add_cabinet", &add_cabinet, &core::always_needs_bodies},
            {"edit_cabinet", &edit_cabinet, &core::always_needs_bodies},
            {"add_drawers", &add_drawers, &core::always_needs_bodies},
            {"edit_drawers", &edit_drawers, &core::always_needs_bodies},
            {"edit_panel", &edit_panel, &core::always_needs_bodies}};
}

} // namespace cabinets
