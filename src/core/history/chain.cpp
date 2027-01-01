#include "core/history/chain.h"

#include "core/assembly/mate.h"
#include "core/history/history.h"
#include "core/json.h"
#include "core/naming/names.h"

#include <algorithm>
#include <cstddef>
#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace core::history {
namespace {

/** Calls `name` for each text in a value that stands for a step or a body, `made` for the steps in the path of a face or an edge. */
template <typename Name, typename Made> void visit(const json::Value &value, const Name &name, const Made &made) {
    if (const auto *text = value.as<std::string>()) {
        name(*text);
    } else if (const auto *list = value.as<json::Array>()) {
        for (const auto &one : *list)
            visit(one, name, made);
    } else if (const auto *object = value.as<json::Object>()) {
        for (const auto &[key, one] : *object)
            if (const auto *path = key == "path" ? one.as<std::string>() : nullptr)
                made(*path);
            else if (key != "seen")
                visit(one, name, made);
    }
}

/** The settings of a sketch that name steps; the IDs of its shapes, patterns and references are its own. */
json::Array named_by(const Feature &sketch) {
    json::Array all;
    for (const char *name : {"attachment", "onto"})
        if (const auto found = sketch.params.find(name); found != sketch.params.end())
            all.push_back(found->second);
    if (const auto link = sketch.params.find("linkedTo"); link != sketch.params.end() && link->second.member("sketch"))
        all.push_back(*link->second.member("sketch"));
    for (const auto &[list, field] : {std::pair{"overlays", "sketch"}, std::pair{"entities", "source"}})
        if (const auto found = sketch.params.find(list); found != sketch.params.end() && found->second.as<json::Array>())
            for (const auto &one : *found->second.as<json::Array>())
                if (const auto *named = one.member(field))
                    all.push_back(*named);
    return all;
}

/** The joint that a sketch or a step belongs to as the interface of its parts; empty for none. */
std::string joint_of(const Feature &feature) {
    const auto found = feature.params.find(feature.type == "sketch" ? "attachment" : "joint");
    if (found == feature.params.end() || (feature.type != "sketch" && feature.type != "interface"))
        return {};
    const auto *id = feature.type == "sketch" ? found->second.member("joint") : &found->second;
    return id && id->as<std::string>() ? *id->as<std::string>() : std::string();
}

bool can_loop(const Feature &feature) { return feature.params.contains("linkedTo") || !joint_of(feature).empty(); }

bool can_loop(const Model &model) {
    return std::ranges::any_of(model.parts, [](const auto &part) { return std::ranges::any_of(part->features, [](const auto &one) { return can_loop(*one); }); });
}

} // namespace

Chain::Chain(const Model &model) {
    for (const auto &part : model.parts) {
        parts_.emplace(part->id, part.get());
        for (std::size_t i = 0; i < part->features.size(); ++i)
            steps_.emplace(part->features[i]->id, Step{part->features[i], part.get(), i});
    }
    const auto plan = whole_plan(model);
    for (const auto &body : plan.bodies)
        for (const auto &one : body.steps) {
            bodies_[body.id].push_back(one.id);
            on_[one.id].push_back(body.id);
            auto &taken = taken_[one.id];
            taken.insert(taken.end(), one.uses.begin(), one.uses.end());
        }
    for (const auto &mate : model.mates)
        for (const auto *end : {&mate->still, &mate->moving})
            if (end->on != "part")
                for (auto &id : naming::ids_in(end->name.path))
                    faces_[mate->id].push_back(std::move(id));
}

Chain::Step Chain::step(std::string_view id) const {
    const auto found = steps_.find(id);
    return found == steps_.end() ? Step{} : found->second;
}

const Part *Chain::part(std::string_view id) const {
    const auto found = parts_.find(id);
    return found == parts_.end() ? nullptr : found->second;
}

std::vector<Chain::Link> Chain::of(const std::string &id) const {
    std::set<Link> all;
    const auto self = step(id);
    if (!self.feature)
        return {};
    const auto add = [&](const std::string &one) {
        if (one != id && steps_.contains(one))
            all.insert({one, false});
    };
    const auto body = [&](const std::string &one) {
        const auto steps = bodies_.find(one);
        if (steps == bodies_.end())
            return;
        const auto first = step(one);
        if (first.part && first.part != self.part) {
            all.insert({one, true});
            return;
        }
        for (const auto &before : steps->second)
            if (step(before).at < self.at)
                add(before);
    };
    const auto name = [&](const std::string &one) {
        add(one);
        body(one);
    };
    const auto made = [&](const std::string &path) {
        for (const auto &one : naming::ids_in(path))
            add(one);
    };
    if (self.feature->type == "sketch")
        visit(json::Value{named_by(*self.feature)}, name, made);
    else
        visit(json::Value{self.feature->params}, name, made);
    for (const auto *bodies : {&on_, &taken_})
        if (const auto found = bodies->find(id); found != bodies->end())
            std::ranges::for_each(found->second, body);
    if (const auto faces = faces_.find(joint_of(*self.feature)); faces != faces_.end())
        std::ranges::for_each(faces->second, add);
    return {all.begin(), all.end()};
}

std::vector<Chain::Link> Chain::way(const std::string &from, const std::function<bool(const Link &)> &reached) const {
    std::map<Link, Link> came; // each found one with the one it was found from
    const Link start{from, false};
    std::deque<Link> open{start};
    while (!open.empty()) {
        const auto at = open.front();
        open.pop_front();
        std::vector<Link> next;
        if (at.whole) {
            if (const auto steps = bodies_.find(at.id); steps != bodies_.end())
                for (const auto &one : steps->second)
                    next.push_back({one, false});
        } else {
            next = of(at.id);
        }
        for (const auto &one : next) {
            if (!came.emplace(one, at).second)
                continue;
            if (reached(one)) {
                std::vector<Link> way{one};
                for (auto back = at; back != start; back = came.at(back))
                    way.push_back(back);
                way.push_back(start);
                std::ranges::reverse(way);
                return way;
            }
            open.push_back(one);
        }
    }
    return {};
}

std::vector<Chain::Link> Chain::all(const std::string &from) const {
    std::vector<Link> found;
    way(from, [&](const Link &one) {
        found.push_back(one);
        return false;
    });
    return found;
}

std::string Chain::words(const std::vector<Link> &way) const {
    const auto called = [&](const Link &one, const Part *beside) {
        const auto there = step(one.id);
        if (one.whole)
            return there.part->name;
        return there.feature->name + (there.part != beside ? " in " + there.part->name : "");
    };
    std::string text;
    const Part *beside = nullptr;
    for (std::size_t i = 0; i < way.size(); ++i) {
        const auto there = step(way[i].id);
        if (i == 0) {
            text = there.feature->name;
            beside = there.part;
            continue;
        }
        if (way[i - 1].whole)
            continue; // a step of a part that was named
        text += (i == 1 ? " is built from " : ", and that from ") + called(way[i], i + 1 == way.size() ? nullptr : beside);
        if (way[i].whole && there.part == step(way.front().id).part)
            break; // the loop is closed: what comes after is inside that part
        beside = there.part;
    }
    return text;
}

std::optional<std::string> link_loop(const Chain &chain, const std::string &source, const std::string &part) {
    const auto *into = chain.part(part);
    if (!into)
        return std::nullopt;
    const auto at = built_count(*into);
    const auto way = chain.way(source, [&](const Chain::Link &one) {
        const auto there = chain.step(one.id);
        return there.part == into && (one.whole || there.at >= at);
    });
    if (!way.empty())
        return "This would make a loop: " + chain.words(way);
    if (const auto own = chain.step(source); own.part == into && own.at >= at)
        return own.feature->name + " comes later in " + own.part->name + " than the place you are at";
    return std::nullopt;
}

std::optional<Refusal> refuse_loop(const Model &before, const Model &after) {
    if ((before.parts == after.parts && before.mates == after.mates) || !can_loop(after))
        return std::nullopt;
    const Chain now(after);
    std::optional<Chain> then;
    for (const auto &part : after.parts)
        for (const auto &feature : part->features) {
            if (!can_loop(*feature))
                continue;
            const auto itself = [&](const Chain::Link &one) { return one.id == feature->id && !one.whole; };
            const auto way = now.way(feature->id, itself);
            if (way.empty())
                continue;
            if (!then)
                then.emplace(before);
            if (then->way(feature->id, itself).empty())
                return Refusal{"This would make a loop: " + now.words(way)};
        }
    return std::nullopt;
}

} // namespace core::history
