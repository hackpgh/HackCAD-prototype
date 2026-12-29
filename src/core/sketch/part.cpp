#include "core/sketch/part.h"

#include "core/sketch/pattern.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace sketch {

std::vector<Ref> points_of(const Entity &entity) {
    switch (entity.kind) {
    case Kind::point:
        return {{entity.id, Spot::whole}};
    case Kind::line:
        return {{entity.id, Spot::start}, {entity.id, Spot::end}};
    case Kind::arc:
        return {{entity.id, Spot::start}, {entity.id, Spot::end}, {entity.id, Spot::center}};
    case Kind::circle:
    case Kind::ellipse:
        break;
    case Kind::spline:
        return {};
    }
    return {{entity.id, Spot::center}};
}

namespace {

/** What the place of a copy comes from: its original, and what its pattern runs along or around. */
std::vector<std::string_view> followed(const Sketch &sketch, const Copied &copy) {
    std::vector<std::string_view> all{copy.of};
    if (const auto *pattern = pattern_at(sketch, copy.pattern))
        for (const auto *id : {&pattern->first.line, &pattern->second.line, &pattern->centre.entity})
            if (!id->empty())
                all.push_back(*id);
    return all;
}

} // namespace

Sketch hanging_on(const Sketch &sketch, const std::vector<std::string> &some) {
    std::map<std::string_view, std::vector<const Constraint *>> rules; // that name an entity
    for (const auto &rule : sketch.constraints)
        for (const auto &ref : rule.refs)
            rules[ref.entity].push_back(&rule);
    std::map<std::string_view, const Entity *> entities;
    for (const auto &entity : sketch.entities)
        entities[entity.id] = &entity;
    std::map<std::string_view, std::vector<std::string_view>> copies; // that a rule names, by what they follow
    for (const auto &entity : sketch.entities)
        if (entity.copied && rules.count(entity.id))
            for (const auto id : followed(sketch, *entity.copied))
                copies[id].push_back(entity.id);
    std::set<std::string_view> in;
    std::vector<std::string_view> next;
    const auto take = [&](std::string_view id) {
        if (in.insert(id).second)
            next.push_back(id);
    };
    for (const auto &id : some)
        take(id);
    for (std::size_t i = 0; i < next.size(); ++i) {
        const auto id = next[i]; // `next` grows below
        if (const auto entity = entities.find(id); entity != entities.end()) {
            for (const auto &point : entity->second->through)
                take(point);
            if (entity->second->copied)
                for (const auto of : followed(sketch, *entity->second->copied))
                    take(of);
        }
        if (const auto mine = copies.find(id); mine != copies.end())
            for (const auto copy : mine->second)
                take(copy);
        if (const auto mine = rules.find(id); mine != rules.end())
            for (const auto *rule : mine->second)
                for (const auto &ref : rule->refs)
                    take(ref.entity);
    }
    Sketch part;
    std::copy_if(sketch.entities.begin(), sketch.entities.end(), std::back_inserter(part.entities),
                 [&](const Entity &entity) { return in.count(entity.id); });
    std::copy_if(sketch.constraints.begin(), sketch.constraints.end(), std::back_inserter(part.constraints),
                 [&](const Constraint &rule) { return !rule.refs.empty() && in.count(rule.refs[0].entity); });
    std::copy_if(sketch.patterns.begin(), sketch.patterns.end(), std::back_inserter(part.patterns), [&](const Pattern &pattern) {
        return std::any_of(part.entities.begin(), part.entities.end(), [&](const Entity &entity) { return entity.copied && entity.copied->pattern == pattern.id; });
    });
    return part;
}

void put_back(Sketch &sketch, const Sketch &part) {
    std::map<std::string_view, const Entity *> moved;
    for (const auto &entity : part.entities)
        moved[entity.id] = &entity;
    for (auto &entity : sketch.entities)
        if (const auto to = moved.find(entity.id); to != moved.end())
            entity.numbers = to->second->numbers;
    lay(sketch); // a part has only the copies that a rule names
}

} // namespace sketch
