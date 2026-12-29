#include "core/sketch/edit.h"

#include "core/sketch/pattern.h"
#include "core/sketch/solver.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iomanip>
#include <map>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

namespace sketch {

Edit edit(const Sketch &sketch, const Ask &ask) {
    static const std::map<std::string, Edit (*)(const Sketch &, const Ask &)> tools{
        {"fillet", &fillet}, {"add_point", &add_point}, {"remove_point", &remove_point},
        {"offset", &offset}, {"trim", &trim}, {"extend", &extend}, {"mirror", &mirror}};
    const auto tool = tools.find(ask.tool);
    if (tool == tools.end())
        return Refused{"There is no tool " + ask.tool};
    if (auto wrong = problem(sketch))
        return Refused{*wrong};
    for (const auto &id : ask.entities)
        if (!sketch.find(id))
            return Refused{"There is no " + id + " in this sketch"};
    auto made = tool->second(sketch, ask);
    if (auto *edited = std::get_if<Edited>(&made)) {
        adopt(sketch, edited->sketch);
        if (auto why = settle_patterns(edited->sketch))
            return Refused{std::move(*why)};
        for (const auto &entity : sketch.entities) { // the lines of a reference are used, and never changed
            const auto *is = entity.overlay ? edited->sketch.find(entity.id) : &entity;
            if (!is || is->numbers != entity.numbers || is->through != entity.through)
                return Refused{REFERENCE_STAYS};
        }
    }
    return made;
}

namespace {

/**
 * Leaves in an `offset` rule the pairs that `keep` says, and of them the ends only with their curve; false when no curve is
 * left in it.
 */
bool thin(Constraint &rule, const std::function<bool(const Constraint &)> &keep) {
    std::vector<Ref> refs;
    bool any = false;
    for (std::size_t i = 0; i + 1 < rule.refs.size(); i += 2) {
        if (rule.refs[i].spot == Spot::start || rule.refs[i].spot == Spot::end)
            continue;
        auto one = rule;
        one.refs = {rule.refs[i], rule.refs[i + 1]};
        if (!keep(one))
            continue;
        any = true;
        refs.insert(refs.end(), one.refs.begin(), one.refs.end());
        for (std::size_t k = 0; k + 1 < rule.refs.size(); k += 2)
            if (k != i && rule.refs[k].entity == one.refs[0].entity && rule.refs[k + 1].entity == one.refs[1].entity) {
                auto with = one;
                with.refs.insert(with.refs.end(), {rule.refs[k], rule.refs[k + 1]});
                if (keep(with))
                    refs.insert(refs.end(), {rule.refs[k], rule.refs[k + 1]});
            }
    }
    rule.refs = std::move(refs);
    return any;
}

} // namespace

void drop(Edited &from, const std::vector<std::string> &ids) {
    const std::unordered_set<std::string_view> all(ids.begin(), ids.end());
    const auto gone = [&](const std::string &id) { return all.contains(id); };
    const auto names = [&](const Constraint &rule) {
        return std::any_of(rule.refs.begin(), rule.refs.end(), [&](const Ref &ref) { return gone(ref.entity); });
    };
    std::erase_if(from.sketch.entities, [&](const Entity &entity) { return gone(entity.id); });
    from.removed += std::erase_if(from.sketch.constraints, [&](Constraint &rule) {
        return names(rule) && (rule.type != "offset" || !thin(rule, [&](const Constraint &pair) { return !names(pair); }));
    });
}

bool holds(const Sketch &sketch, const Constraint &rule) {
    if (problem(sketch, rule))
        return false;
    if (!rule.driving)
        return true;
    Sketch alone;
    for (const auto &ref : rule.refs) {
        auto entity = *sketch.find(ref.entity);
        if (entity.kind == Kind::spline)
            return true; // its direction at the end follows the rule
        entity.reference = true;
        if (!alone.find(entity.id))
            alone.entities.push_back(std::move(entity));
    }
    alone.constraints = {rule};
    return solve(alone).status == Status::solved;
}

bool settle(Edited &edited, const std::vector<std::string> &touched) {
    auto &sketch = edited.sketch;
    const auto is_touched = [&](const Ref &ref) { return std::find(touched.begin(), touched.end(), ref.entity) != touched.end(); };
    const auto all = sketch; // a rule may stand on others, such as the joint of a spline and a line
    edited.removed += std::erase_if(sketch.constraints, [&](Constraint &rule) {
        const bool out = problem(all, rule) || (std::any_of(rule.refs.begin(), rule.refs.end(), is_touched) && !holds(all, rule));
        return out && (rule.type != "offset" || !thin(rule, [&](const Constraint &pair) { return holds(all, pair); }));
    });
    auto solved = solve(sketch);
    if (solved.status != Status::solved)
        return false;
    edited.sketch = std::move(solved.sketch);
    return true;
}

double largest(double works, double fails, const std::function<bool(double)> &fits) {
    for (int i = 0; i < 60; ++i) {
        const double middle = (works + fails) / 2;
        (fits(middle) ? works : fails) = middle;
    }
    for (const double part : {1.0, 10.0, 100.0, 1000.0})
        for (const double nearby : {std::round(works * part) / part, std::floor(works * part) / part})
            if (nearby > 0 && std::abs(nearby - works) <= (part < 1000 ? 1e-6 : 1e-3) && fits(nearby))
                return nearby;
    return works;
}

std::string largest_text(double size) {
    std::ostringstream text;
    text << std::setprecision(7) << "Largest that fits: " << size;
    return text.str();
}

} // namespace sketch
