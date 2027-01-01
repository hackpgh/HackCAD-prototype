#include "core/assembly/lift_check.h"

#include "core/assembly/instances.h"
#include "core/assembly/part_weight.h"
#include "core/json_fields.h"
#include "core/library/spring.h"
#include "core/library/view.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace assembly {
namespace {

using core::Model;

constexpr double ROUNDING = 1e-6; ///< A part of the weight: what the arithmetic may add to one at the end of a range.

std::string text_in(const json::Value &object, const char *name) {
    const auto *value = object.member(name);
    return value && value->as<std::string>() ? *value->as<std::string>() : std::string();
}

std::vector<Choice> choices_of(const json::Value *given) {
    std::vector<Choice> all;
    json::Array list;
    if (given)
        list = *given->as<json::Array>();
    else
        for (auto &one : mechanisms_in(library::builtin_library()))
            list.push_back({std::move(one)});
    for (const auto &one : list) {
        const double kg = text_in(one, "unit") == "kg" ? 1 : library::KG_PER_LB;
        const auto *example = one.member("example");
        all.push_back({.id = text_in(one, "id"),
                       .size = text_in(one, "size"),
                       .name = text_in(one, "name"),
                       .kind = text_in(one, "kind"),
                       .pattern = text_in(one, "pattern"),
                       .least = json_fields::number_of(one, "least", 0) * kg,
                       .most = json_fields::number_of(one, "most", 0) * kg,
                       .pieces = static_cast<int>(json_fields::number_of(one, "pieces", 1)),
                       .example = example && example->as<bool>() && *example->as<bool>()});
    }
    return all;
}

/** Works out one set of mechanisms. */
class Check {
  public:
    Check(const Model &model, const PlacedParts &placed, const Lifts &lifts, const Lifted &set, const std::vector<Leaf> &all) : model_(model), placed_(placed), all_(all) {
        const auto &first = lifts.lifters[set.lifters.front()];
        const auto &shelf = lifts.parts.find(first.source)->second;
        result.lifted = set;
        result.part = first.source;
        result.mechanism = shelf.part;
        std::set<std::string> others;
        for (const auto which : set.lifters) {
            const auto &one = lifts.lifters[which];
            auto instance = one.path.substr(one.path.rfind('/') + 1);
            if (std::ranges::find(result.instances, instance) == result.instances.end())
                result.instances.push_back(std::move(instance));
            others.insert(lifts.parts.find(one.source)->second.part.id);
            look_at_mechanism(one);
        }
        for (const auto &path : set.fully)
            weigh(path, false);
        for (const auto &path : set.partly)
            weigh(path, true);
        if (set.first.empty() || set.stuck)
            fault(set.problem);
        if (others.size() > 1)
            fault("Different mechanisms lift the same part, and no range is stated for them together. Use the same one on all sides.");
        const auto &spring = *shelf.part.spring;
        const auto number = static_cast<int>(set.lifters.size());
        if (number % spring.pieces != 0) {
            const auto stated = spring.pieces == 2 ? std::string("a pair") : std::to_string(spring.pieces) + " of them";
            fault("The range is stated for " + stated + ", but " + std::to_string(number) + (number == 1 ? " mechanism lifts " : " mechanisms lift ") +
                  (set.first.empty() ? "the part" : set.first) + ". Put in the one that is missing and join it, or take a mechanism whose range is stated for as many as you use.");
        }
        fault(set.problem);
        const double times = std::max(1, number / spring.pieces) * spring.kg();
        result.from = spring.least * times;
        result.to = spring.most * times;
        finish(number);
    }

    LiftCheck result;

  private:
    void fault(const std::string &reason) {
        if (result.problem.empty())
            result.problem = reason;
    }
    std::vector<const PlacedBody *> bodies_at(const std::string &path) const {
        std::vector<const PlacedBody *> bodies;
        for (const auto &body : placed_.bodies)
            if (body.path == path)
                bodies.push_back(&body);
        return bodies;
    }

    void look_at_mechanism(const Lifter &one) {
        const auto bodies = bodies_at(one.path);
        if (bodies.size() != 1)
            fault("The part " + one.name + " holds more than the mechanism. Make what else is in it a part of its own, so that it is clear what is lifted.");
        else if (!bodies.front()->trouble.empty())
            fault(one.name + " could not be worked out: " + bodies.front()->trouble);
    }

    /** Adds the weight of a part, or says why it has none. */
    void weigh(const std::string &path, bool partly) {
        const auto &leaf = *std::ranges::find(all_, path, &Leaf::path);
        const auto &name = leaf.instance->name;
        if (leaf.missing) {
            fault(name + " is no longer in the project, so its weight isn't known.");
            return;
        }
        const auto part = part_with(model_, leaf.instance->source);
        auto bodies = bodies_at(path);
        if (part->marker) {
            fault(name + " is rolled back in its history, so its weight isn't the final one. Roll it forward.");
            return;
        }
        if (bodies.empty()) {
            fault(name + " has no shape yet, so its weight isn't known.");
            return;
        }
        const auto references = std::erase_if(bodies, [](const auto *body) { return body->reference; });
        if (references > 0) {
            result.left_out.push_back(name);
            if (const auto shelf = shelf_part(model_, placed_.plan, part->id); shelf && shelf->part.bought)
                fault(name + " is a bought part that is only shown as a reference, so its weight is missing. Insert it as a part and type its weight, or take it off.");
        }
        if (bodies.empty())
            return;
        const auto weight = weight_of(model_, placed_.plan, *part, bodies);
        if (weight.unknown) {
            if (std::ranges::find(result.unknown, name) == result.unknown.end())
                result.unknown.push_back(name);
            if (std::ranges::find(result.unknown_sources, part->id) == result.unknown_sources.end())
                result.unknown_sources.push_back(part->id);
            return;
        }
        if (!weight.trouble.empty()) {
            fault(weight.trouble);
            return;
        }
        result.counted.push_back({.name = name, .source = part->id, .made_of = weight.made_of, .least = weight.least, .most = weight.most, .assumed = weight.assumed, .partly = partly});
        result.least += partly ? 0 : weight.least;
        result.most += weight.most;
    }

    void finish(int number) {
        if (!result.unknown.empty()) // what a member can mend at once comes first
            result.problem = "Weight unknown. Set a material for " + listed(result.unknown) + ".";
        if (!result.problem.empty())
            return;
        if (!(result.most > 0)) {
            fault("Nothing that is lifted here has a weight.");
            return;
        }
        result.known = true;
        const auto light = fit_of(result.least, result.from, result.to), heavy = fit_of(result.most, result.from, result.to);
        if (light == heavy) {
            result.fit = light;
        } else {
            std::vector<std::string> unsure;
            for (const auto &one : result.counted)
                if (one.partly || one.most > one.least * (1 + ROUNDING))
                    unsure.push_back(one.name);
            fault("The weight is somewhere between " + weight_text(result.least, model_.units) + " and " + weight_text(result.most, model_.units) +
                  ", and that is not exact enough to say whether it fits. Weigh " + listed(unsure) + " and type the weight" + (std::ranges::any_of(result.counted, &Counted::partly) ? ", or join the parts so that it is clear what is lifted." : "."));
        }
        if (const int sets = number / result.mechanism.spring->pieces; sets > 1)
            result.lifted.notes.push_back("The range is counted " + std::to_string(sets) + " times, because " + std::to_string(number) + " mechanisms lift together.");
    }

    const Model &model_;
    const PlacedParts &placed_;
    const std::vector<Leaf> &all_;
};

/** The one whose range has the weight in it, its middle nearest to the weight (C4). */
std::optional<Choice> better_for(const LiftCheck &check, const std::vector<Choice> &choices) {
    const auto &spring = *check.mechanism.spring;
    const double sets = std::max(1.0, static_cast<double>(check.lifted.lifters.size()) / spring.pieces);
    std::optional<Choice> best;
    double nearest = 0;
    for (const auto &one : choices) {
        const double least = one.least * sets, most = one.most * sets;
        if (one.kind != spring.kind || one.pieces != spring.pieces || fit_of(check.least, least, most) != Fit::good || fit_of(check.most, least, most) != Fit::good)
            continue;
        const double off = std::abs((least + most) / 2 - (check.least + check.most) / 2);
        if (!best || off < nearest) {
            best = one;
            nearest = off;
        }
    }
    return best;
}

/** Whether the project uses a library part that may be a mechanism; what its file says for sure is read later. */
bool may_have_mechanism(const Model &model) {
    return std::ranges::any_of(model.library, [](const auto &kept) { return kept.second && kept.second->find("\"spring\"") != std::string::npos; });
}

} // namespace

Fit fit_of(double weight, double least, double most) {
    const double room = ROUNDING * weight;
    if (weight > most + room)
        return Fit::falls;
    if (weight >= least - room)
        return Fit::good;
    return weight >= least / 2 - room ? Fit::rises : Fit::springs;
}

std::vector<json::Object> mechanisms_in(const library::Library &library) {
    std::vector<json::Object> all;
    for (const auto &part : library.parts)
        if (part.spring)
            all.push_back(library::choice_of(part, *part.spring));
    return all;
}

std::string weight_text(double kg, core::Units units) {
    const bool metric = units == core::Units::mm;
    const double value = metric ? kg : kg / library::KG_PER_LB;
    const double step = value < 1 ? 100 : 10;
    return stock::decimals(std::round(value * step) / step) + (metric ? " kg" : " lb");
}

std::optional<std::vector<LiftCheck>> lift_checks(const Model &model, const json::Value *choices, const std::function<bool()> &stop) {
    if (!may_have_mechanism(model))
        return std::vector<LiftCheck>(); // most projects: nothing is worked out for them
    const auto placed = placed_parts(model, stop);
    if (!placed)
        return std::nullopt;
    std::vector<LiftCheck> all;
    const auto lifts = lifts_of(model, *placed);
    if (lifts.sets.empty())
        return all;
    const auto every = leaves(model);
    const auto offered = choices_of(choices);
    for (const auto &set : lifts.sets) {
        if (stop())
            return std::nullopt;
        auto one = Check(model, *placed, lifts, set, every).result;
        if (one.fit != Fit::none && one.fit != Fit::good)
            one.better = better_for(one, offered);
        all.push_back(std::move(one));
    }
    return all;
}

} // namespace assembly
