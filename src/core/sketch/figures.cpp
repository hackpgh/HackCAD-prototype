#include "core/sketch/figures.h"

#include "core/sketch/outlines.h"
#include "core/sketch/part.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace sketch {
namespace {

/** Finds which entities belong together. */
class Groups {
  public:
    explicit Groups(const Sketch &sketch) {
        for (const auto &entity : sketch.entities) {
            entities_.emplace(entity.id, &entity);
            for (const auto &point : entity.through)
                curved_.insert(point);
        }
        join_rectangles(sketch);
        for (const auto &entity : sketch.entities)
            for (const auto &point : entity.through)
                sets_.join(point, entity.id);
        for (const auto &rule : sketch.constraints)
            if (rule.type == "coincident" && rule.driving && is_end(rule.refs[0]) && is_end(rule.refs[1]))
                sets_.join(rule.refs[0].entity, rule.refs[1].entity);
        attach_helpers(sketch);
        attach_lines(sketch);
    }

    std::string root(const std::string &id) const { return sets_.root(id); }
    /** The number of the rectangle that an entity is an edge or corner of; nothing for any other. */
    std::optional<std::size_t> rectangle(const std::string &id) const {
        const auto found = in_rectangle_.find(id);
        return found == in_rectangle_.end() ? std::nullopt : std::optional(found->second);
    }
    const std::vector<std::vector<std::string>> &sides() const { return sides_; }
    /** The point in the middle of a shape, by its root. */
    const Ref *centre(const std::string &root) const {
        const auto found = centres_.find(root);
        return found == centres_.end() ? nullptr : &found->second;
    }

  private:
    const Entity &of(const Ref &ref) const { return *entities_.at(ref.entity); }
    bool is_fixed(const Ref &ref) const { return of(ref).reference; }
    /** A point that is an entity of its own, and not one of a spline. */
    bool is_lone(const Ref &ref) const { return of(ref).kind == Kind::point && !curved_.count(ref.entity); }
    /** Whether an outline can go on from there. A rectangle is complete as it is. */
    bool is_end(const Ref &ref) const {
        return !is_fixed(ref) && !in_rectangle_.count(ref.entity) && (ref.spot == Spot::start || ref.spot == Spot::end || curved_.count(ref.entity));
    }

    void join_rectangles(const Sketch &sketch) {
        for (const auto &one : rectangles(sketch)) {
            if (std::any_of(one.outline.begin(), one.outline.end(), [](const Step &step) { return step.entity->reference; }))
                continue;
            for (const auto &step : one.outline) {
                in_rectangle_.emplace(step.entity->id, sides_.size());
                sets_.join(step.entity->id, one.top->id);
            }
            sides_.push_back({one.top->id, one.bottom->id, one.left->id, one.right->id});
        }
    }

    /** Takes a helper into the shape of `to`, the first that it helps. */
    void attach(const std::string &helper, const Ref &to, std::optional<Ref> centre) {
        if (is_fixed(to) || !helpers_.insert(helper).second)
            return;
        sets_.join(helper, to.entity);
        if (centre)
            centres_.emplace(sets_.root(to.entity), *centre);
    }

    /** Lone points at a corner, in the middle of an edge or of the whole, and circles that a polygon stands on. */
    void attach_helpers(const Sketch &sketch) {
        for (const auto &rule : sketch.constraints) {
            const auto &refs = rule.refs;
            if (!rule.driving || std::any_of(refs.begin(), refs.end(), [&](const Ref &ref) { return is_fixed(ref); }))
                continue;
            if (rule.type == "symmetric" && refs.size() == 3 && is_lone(refs[2]) && !is_lone(refs[0]))
                attach(refs[2].entity, refs[0], refs[2]);
            if (rule.type != "coincident" && rule.type != "midpoint" && rule.type != "on")
                continue;
            for (const std::size_t k : {0U, 1U}) {
                const auto &helper = refs[k], &to = refs[1 - k];
                if (rule.type == "on") {
                    if (of(helper).kind == Kind::circle && of(helper).construction && !is_lone(to) && !of(to).construction)
                        attach(helper.entity, to, Ref{helper.entity, Spot::center});
                } else if (is_lone(helper) && !is_lone(to)) {
                    attach(helper.entity, to, {});
                }
            }
        }
    }

    /** Construction lines that go from one place of a shape to another of the same, such as the middle line of a slot. */
    void attach_lines(const Sketch &sketch) {
        std::map<std::string, std::map<Spot, std::set<std::string>>> touched; // by line and end: the shapes there
        for (const auto &rule : sketch.constraints)
            if (rule.type == "coincident" && rule.driving)
                for (const std::size_t k : {0U, 1U})
                    if (const auto &line = of(rule.refs[k]); line.kind == Kind::line && line.construction && !is_fixed(rule.refs[1 - k]))
                        if (const auto root = sets_.root(rule.refs[1 - k].entity); root != sets_.root(line.id))
                            touched[line.id][rule.refs[k].spot].insert(root);
        for (const auto &[line, ends] : touched)
            if (ends.size() == 2 && ends.begin()->second == ends.rbegin()->second && ends.begin()->second.size() == 1 && sets_.root(line) == line)
                sets_.join(line, *ends.begin()->second.begin());
    }

    Sets sets_;
    std::map<std::string_view, const Entity *> entities_;
    std::set<std::string_view> curved_; // points of splines
    std::map<std::string, std::size_t> in_rectangle_;
    std::vector<std::vector<std::string>> sides_;
    std::set<std::string> helpers_;
    std::map<std::string, Ref> centres_;
};

/** The lowest end of some edges, and of those at the same height the left one. */
Ref lowest(const Sketch &sketch, const std::vector<std::string> &edges) {
    std::optional<Ref> found;
    std::array<double, 2> where{};
    const auto look = [&](const Ref &ref) {
        const auto at = position(sketch, ref).value();
        if (found && (at[1] > where[1] + 1e-6 || (at[1] > where[1] - 1e-6 && at[0] >= where[0])))
            return;
        found = ref;
        where = at;
    };
    for (const auto &id : edges) {
        const auto &entity = *sketch.find(id);
        for (const auto &point : points_of(entity))
            if (point.spot != Spot::center)
                look(point);
        for (const auto &point : entity.through)
            look({point, Spot::whole});
    }
    return found.value_or(Ref{edges.front(), Spot::center});
}

} // namespace

std::vector<Figure> figures(const Sketch &sketch, const Words &words) {
    const Groups groups(sketch);
    const Names names(sketch, words);
    std::map<std::string, std::size_t> places; // by root
    std::vector<std::vector<const Entity *>> members;
    for (const auto &entity : sketch.entities) {
        if (entity.reference)
            continue;
        const auto [place, is_new] = places.emplace(groups.root(entity.id), members.size());
        if (is_new)
            members.emplace_back();
        members[place->second].push_back(&entity);
    }
    std::vector<Figure> out(members.size());
    for (const auto &[root, place] : places) {
        auto &figure = out[place];
        const auto &all = members[place];
        for (const auto *entity : all)
            figure.entities.push_back(entity->id);
        for (const bool helpers : {false, true})
            if (figure.edges.empty())
                for (const auto *entity : all)
                    if (entity->kind != Kind::point && (helpers || !entity->construction))
                        figure.edges.push_back(entity->id);
        if (figure.edges.empty())
            figure.edges = figure.entities;
        for (const auto *entity : all)
            if (const auto number = groups.rectangle(entity->id)) {
                figure.form = Figure::Form::rectangle;
                figure.sides = groups.sides()[*number];
            }
        if (figure.form != Figure::Form::rectangle && figure.edges.size() > 1)
            figure.form = Figure::Form::outline;
        const auto &first = *sketch.find(figure.edges.front());
        const bool is_round = first.kind == Kind::circle || first.kind == Kind::arc || first.kind == Kind::ellipse;
        const auto *centre = groups.centre(root);
        figure.is_centred = centre || (figure.form == Figure::Form::single && is_round);
        figure.anchor = text_at(sketch, first.id) ? Ref{first.id, Spot::start} : centre ? *centre : figure.is_centred ? Ref{first.id, Spot::center} : lowest(sketch, figure.edges);
    }
    std::size_t rectangles = 0, shapes = 0;
    for (auto &figure : out)
        figure.name = figure.form == Figure::Form::rectangle ? fill(words, "rectangle", {{"n", std::to_string(++rectangles)}})
                      : figure.form == Figure::Form::outline ? fill(words, "shape", {{"n", std::to_string(++shapes)}})
                                                             : names.of(figure.edges.front());
    return out;
}

} // namespace sketch
