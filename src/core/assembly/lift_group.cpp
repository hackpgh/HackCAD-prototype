#include "core/assembly/lift_group.h"

#include "core/assembly/instances.h"
#include "core/assembly/mate_frames.h"
#include "core/assembly/mates.h"
#include "core/assembly/placing_rules.h"
#include "core/kernel/kernel.h"
#include "core/library/spring.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace assembly {
namespace {

using core::Model;
using kernel::Motion;
using kernel::Vec3;

constexpr double ON_FACE = 0.5;   ///< In mm: what ends this near to the face of a mechanism ends at it.
constexpr double IN_PLANE = 0.05; ///< In mm: a pick this near to a face is on it.
constexpr double PARALLEL = 1e-6; ///< How much less than 1 the product of two ways may be.
constexpr double TOUCHES = 0.1;   ///< In mm: bodies this near to each other rest on each other.

/** Something that moves as one: a part at a place, or a sub-assembly without mechanisms. */
struct Node {
    std::string path, name;
    std::vector<std::string> parts; ///< The paths of its parts.
    std::vector<const PlacedBody *> bodies;
    bool grounded = false;
};

/** Two nodes that a joint ties; a mechanism is a node too. */
struct Tie {
    std::size_t still = 0, moving = 0;
    const Mate *mate = nullptr;
};

/** A placing with the nodes of its ends. */
struct Rule {
    std::vector<std::size_t> ends;
    const Placing *placing = nullptr;
};

enum class Side { panel, frame, unsure, apart };
enum class Role { open, fully, partly, frame };

bool is_turning(solver::Type type) { return type == solver::Type::revolute || type == solver::Type::ball; }
bool is_sliding(solver::Type type) { return type != solver::Type::fastened && !is_turning(type); }

std::string joined(const std::string &around, const std::string &place) { return around.empty() ? place : around + "/" + place; }
std::string_view last_of(std::string_view path) { return path.substr(path.rfind('/') + 1); }

/** Sets that grow together. */
class Clusters {
  public:
    explicit Clusters(std::size_t size) : up_(size) { std::iota(up_.begin(), up_.end(), std::size_t{0}); }
    std::size_t of(std::size_t one) const {
        while (up_[one] != one)
            one = up_[one];
        return one;
    }
    void join(std::size_t one, std::size_t other) { up_[of(one)] = of(other); }

  private:
    std::vector<std::size_t> up_;
};

/** Everything that is placed, with the joints and placings between it. */
class Scheme {
  public:
    Scheme(const Model &model, const PlacedParts &placed) : model_(model) {
        for (const auto &leaf : leaves(model))
            add_lifter(leaf, placed.plan);
        for (const auto &one : all.lifters)
            for (auto slash = one.path.find('/'); slash != std::string::npos; slash = one.path.find('/', slash + 1))
                open_.insert(one.path.substr(0, slash));
        for (const auto &leaf : leaves(model))
            node_at(leaf.path);
        for (const auto &body : placed.bodies)
            nodes[*node_of(body.path)].bodies.push_back(&body);
        read_ties({}, {});
        for (const auto &path : open_)
            read_ties(path, find(model, last_of(path))->source);
    }

    /** The node of a part, also of one that is a whole open sub-assembly: then what stays still in it. */
    std::optional<std::size_t> node_of(std::string path) const {
        while (open_.contains(path)) {
            const auto still = still_in(model_, find(model_, last_of(path))->source);
            if (still.empty())
                return std::nullopt;
            path += "/" + still;
        }
        const auto found = by_path_.find(unit_of(path));
        return found == by_path_.end() ? std::nullopt : std::optional(found->second);
    }
    bool is_lifter(std::size_t node) const { return std::ranges::find(all.lifters, nodes[node].path, &Lifter::path) != all.lifters.end(); }

    /** On which side of a mechanism something is that a joint or a placing ties to it, by where the mechanism was picked. */
    Side side_of(const Lifter &lifter, const End &pick, std::size_t other, bool by_placing) const {
        const auto &part = all.parts.find(lifter.source)->second;
        const auto panel = part.connector(library::SPRING_CONNECTOR), seat = part.connector("seat");
        if (!panel)
            return Side::unsure;
        if (pick.sort == Sort::plane && !by_placing) {
            const auto on = [&](const Motion &face) {
                const auto picked = motion_of(pick.frame);
                return std::abs(dot(column(picked, 2), column(face, 2))) > 1 - PARALLEL && std::abs(dot(add(picked.shift, face.shift, -1), column(face, 2))) < IN_PLANE;
            };
            if (on(*panel))
                return Side::panel;
            if (seat && on(*seat))
                return Side::frame;
        }
        const auto face = kernel::then(*panel, lifter.at);
        double lowest = std::numeric_limits<double>::max(), highest = -lowest;
        for (const auto *body : nodes[other].bodies)
            if (body->mesh)
                for (const auto &point : body->mesh->points) {
                    const double above = dot(add(kernel::applied(body->at, point.position), face.shift, -1), column(face, 2));
                    lowest = std::min(lowest, above);
                    highest = std::max(highest, above);
                }
        if (lowest > highest)
            return Side::unsure;
        if (lowest >= -ON_FACE)
            return by_placing && lowest > ON_FACE ? Side::apart : Side::panel;
        if (highest <= ON_FACE)
            return Side::frame;
        return by_placing ? Side::apart : Side::unsure;
    }

    std::vector<Node> nodes;
    std::vector<Tie> ties;
    std::vector<Rule> rules;
    Lifts all;

  private:
    void add_lifter(const Leaf &leaf, const eval::Plan &plan) {
        const auto &source = leaf.instance->source;
        if (leaf.missing || (!all.parts.contains(source) && !library_part_of(model_, source)))
            return;
        if (!all.parts.contains(source)) {
            auto part = shelf_part(model_, plan, source);
            if (!part || !part->part.spring)
                return;
            all.parts.emplace(source, *std::move(part));
        }
        all.lifters.push_back({.path = leaf.path, .name = leaf.instance->name, .source = source, .at = leaf.at});
    }

    /** The outermost sub-assembly of a path that is not open, or all of it. */
    std::string unit_of(const std::string &path) const {
        auto end = path.find('/');
        while (end != std::string::npos && open_.contains(path.substr(0, end)))
            end = path.find('/', end + 1);
        return path.substr(0, end);
    }

    void node_at(const std::string &path) {
        const auto unit = unit_of(path);
        const auto [known, fresh] = by_path_.try_emplace(unit, nodes.size());
        if (!fresh) {
            nodes[known->second].parts.push_back(path);
            return;
        }
        const auto instance = find(model_, last_of(unit));
        nodes.push_back({.path = unit, .name = instance->name, .parts = {path}, .bodies = {}, .grounded = instance->grounded});
    }

    void read_ties(const std::string &around, const std::string &parent) {
        for (const auto &mate : model_.mates) {
            if (mate->parent != parent)
                continue;
            const auto still = node_of(joined(around, mate->still.place)), moving = node_of(joined(around, mate->moving.place));
            if (still && moving && still != moving)
                ties.push_back({*still, *moving, mate.get()});
        }
        for (const auto &placing : model_.placings) {
            if (placing->parent != parent || !placing->active() || placing->kind == Holds::lock)
                continue;
            Rule rule{.ends = {}, .placing = placing.get()};
            for (const auto &spot : placing->ends)
                if (const auto node = node_of(joined(around, spot.end.place)))
                    rule.ends.push_back(*node);
            if (rule.ends.size() == placing->ends.size())
                rules.push_back(std::move(rule));
        }
    }

    const Model &model_;
    std::set<std::string, std::less<>> open_; ///< The sub-assemblies with a mechanism somewhere in them.
    std::map<std::string, std::size_t, std::less<>> by_path_;
};

bool touch(const Node &one, const Node &other) {
    for (const auto *a : one.bodies)
        for (const auto *b : other.bodies) {
            if (a->reference || b->reference || !a->mesh || !b->mesh || !share(a->box, b->box, -TOUCHES))
                continue;
            if (!a->solid || !b->solid)
                return true; // only their boxes can be told
            const auto first = kernel::placed(a->solid->shape, a->at), second = kernel::placed(b->solid->shape, b->at);
            const auto gap = first && second ? kernel::gap(first->shape, second->shape) : kernel::Result<double>(kernel::Failure{});
            if (!gap || *gap <= TOUCHES)
                return true;
        }
    return false;
}

/** Works out what some mechanisms lift. */
class Lifting {
  public:
    Lifting(const Scheme &scheme, std::size_t first) : scheme_(scheme), fixed_(scheme.nodes.size()), roles_(scheme.nodes.size(), Role::open) {
        for (const auto &tie : scheme.ties)
            if (tie.mate->type == solver::Type::fastened && !scheme.is_lifter(tie.still) && !scheme.is_lifter(tie.moving))
                fixed_.join(tie.still, tie.moving);
        result.lifters = {first};
        // What one mechanism lifts may rest on another one as well: then both lift it.
        for (std::size_t i = 0; i < result.lifters.size(); ++i) {
            seed(result.lifters[i]);
            for (std::size_t node = 0; node < scheme.nodes.size(); ++node) // what is set to stay still carries the rest
                if (scheme.nodes[node].grounded && is_open(node))
                    roles_[fixed_.of(node)] = Role::frame;
            spread();
            take_others();
        }
        if (result.first.empty())
            fault(scheme.all.lifters[first].name + " isn't joined to what it lifts. Join the part that it lifts to its upper plate.");
        // One that hangs loose carries nothing, whatever the others do.
        for (const auto lifter : result.lifters)
            if (!carried_.contains(lifter))
                fault(scheme.all.lifters[lifter].name + " isn't joined to what carries it. Join its back to the frame, so that it is clear what is lifted and what stays.");
        check();
        for (std::size_t node = 0; node < scheme.nodes.size(); ++node)
            if (is_lifted(node)) {
                auto &list = role(node) == Role::fully ? result.fully : result.partly;
                list.insert(list.end(), scheme.nodes[node].parts.begin(), scheme.nodes[node].parts.end());
            }
    }

    Lifted result;

  private:
    Role role(std::size_t node) const { return roles_[fixed_.of(node)]; }
    bool is_lifted(std::size_t node) const { return !scheme_.is_lifter(node) && (role(node) == Role::fully || role(node) == Role::partly); }
    const std::string &name(std::size_t node) const { return scheme_.nodes[node].name; }
    /** The first one counts. */
    void fault(const std::string &reason) {
        if (result.problem.empty())
            result.problem = reason;
    }

    /** What is tied to a mechanism goes to the panel or to the frame. */
    void take(std::size_t lifter, std::size_t node, Side side) {
        if (side == Side::apart || scheme_.is_lifter(node))
            return;
        if (side == Side::frame)
            carried_.insert(lifter);
        if (side == Side::unsure) {
            fault("It isn't clear whether " + name(node) + " is lifted by " + scheme_.all.lifters[lifter].name + " or carries it. Join it to the top face or to the back of the mechanism.");
            return;
        }
        const auto wanted = side == Side::panel ? Role::fully : Role::frame;
        auto &now = roles_[fixed_.of(node)];
        result.stuck = result.stuck || (now != Role::open && now != wanted && (now == Role::frame || wanted == Role::frame));
        if (result.stuck)
            fault(name(node) + " is fixed to what the mechanism lifts and to what carries it, so nothing can move.");
        else
            now = wanted;
        if (side == Side::panel && result.first.empty())
            result.first = name(node);
    }

    void seed(std::size_t lifter) {
        const auto &its = scheme_.all.lifters[lifter];
        const auto self = *scheme_.node_of(its.path);
        if (scheme_.nodes[self].grounded)
            carried_.insert(lifter);
        for (const auto &tie : scheme_.ties) {
            if ((tie.still == self || tie.moving == self) && (tie.mate->still.state == "lost" || tie.mate->moving.state == "lost"))
                fault("The joint \"" + words_of(tie) + "\" has lost what it was picked on. Pick it again.");
            if (tie.still == self)
                take(lifter, tie.moving, scheme_.side_of(its, tie.mate->still, tie.moving, false));
            if (tie.moving == self)
                take(lifter, tie.still, scheme_.side_of(its, tie.mate->moving, tie.still, false));
        }
        for (const auto &rule : scheme_.rules)
            for (std::size_t i = 0; i < rule.ends.size(); ++i)
                if (rule.ends[i] == self)
                    for (const auto other : rule.ends)
                        if (other != self)
                            take(lifter, other, scheme_.side_of(its, rule.placing->ends[i].end, other, true));
    }

    /** Gives a role to what hangs on something that has one, until nothing changes. */
    void spread() {
        bool changed = true;
        while (changed) {
            changed = false;
            for (const auto &group : movable_groups())
                changed = by_joints(group) || changed;
            if (changed)
                continue;
            for (const auto &group : movable_groups())
                if (by_placings(group)) {
                    changed = true;
                    break;
                }
        }
    }

    /** What has no role yet, in groups that joints of any type hold together. */
    std::vector<std::vector<std::size_t>> movable_groups() const {
        auto linked = fixed_;
        for (const auto &tie : scheme_.ties)
            if (is_open(tie.still) && is_open(tie.moving))
                linked.join(tie.still, tie.moving);
        std::map<std::size_t, std::vector<std::size_t>> groups;
        for (std::size_t node = 0; node < scheme_.nodes.size(); ++node)
            if (is_open(node))
                groups[linked.of(node)].push_back(node);
        std::vector<std::vector<std::size_t>> all;
        for (auto &[root, group] : groups)
            all.push_back(std::move(group));
        return all;
    }
    bool is_open(std::size_t node) const { return !scheme_.is_lifter(node) && role(node) == Role::open; }

    void give(const std::vector<std::size_t> &group, Role wanted) {
        for (const auto node : group)
            roles_[fixed_.of(node)] = wanted;
    }

    bool by_joints(const std::vector<std::size_t> &group) {
        bool full = false, part = false, frame = false;
        for (const auto &tie : scheme_.ties)
            for (const auto &[inside, outside] : {std::pair(tie.still, tie.moving), std::pair(tie.moving, tie.still)})
                if (std::ranges::find(group, inside) != group.end() && !scheme_.is_lifter(outside)) {
                    full = full || role(outside) == Role::fully;
                    part = part || role(outside) == Role::partly;
                    frame = frame || role(outside) == Role::frame;
                }
        if (!full && !part && !frame)
            return false;
        give(group, full && !part && !frame ? Role::fully : full || part ? Role::partly : Role::frame);
        return true;
    }

    /** A part that a rule sets on a lifted one goes along; only when it rests on nothing else is all of its weight lifted. */
    bool by_placings(const std::vector<std::size_t> &group) {
        bool lifted = false, frame = false, sure = true;
        for (const auto &rule : scheme_.rules) {
            const auto moving = movers(*rule.placing);
            const auto is_mover = [&](std::size_t end) { return std::ranges::find(moving, end) != moving.end(); };
            bool ours = false;
            for (const auto end : moving)
                ours = ours || std::ranges::find(group, rule.ends[end]) != group.end();
            if (!ours)
                continue;
            for (std::size_t end = 0; end < rule.ends.size(); ++end) {
                if (is_mover(end) || scheme_.is_lifter(rule.ends[end]))
                    continue;
                const bool up = is_lifted(rule.ends[end]);
                lifted = lifted || up;
                sure = sure && up && role(rule.ends[end]) == Role::fully;
                frame = frame || role(rule.ends[end]) == Role::frame;
            }
        }
        if (!lifted && !frame)
            return false;
        if (lifted)
            sure = sure && std::ranges::any_of(group, [&](auto node) { return rests_on(node, true); }) &&
                   std::ranges::none_of(group, [&](auto node) { return rests_on(node, false); });
        give(group, !lifted ? Role::frame : sure ? Role::fully : Role::partly);
        return true;
    }

    /** Whether something touches a lifted part, or one that is not and is not of its own group. */
    bool rests_on(std::size_t node, bool lifted) const {
        for (std::size_t other = 0; other < scheme_.nodes.size(); ++other)
            if (fixed_.of(other) != fixed_.of(node) && is_lifted(other) == lifted && touch(scheme_.nodes[node], scheme_.nodes[other]))
                return true;
        return false;
    }

    /** Other mechanisms on what these lift. */
    void take_others() {
        for (std::size_t lifter = 0; lifter < scheme_.all.lifters.size(); ++lifter) {
            if (std::ranges::find(result.lifters, lifter) != result.lifters.end())
                continue;
            const auto &its = scheme_.all.lifters[lifter];
            const auto self = *scheme_.node_of(its.path);
            bool lifts = false, stands = false;
            const auto look = [&](const End &pick, std::size_t other, bool by_placing) {
                if (!is_lifted(other))
                    return;
                const auto side = scheme_.side_of(its, pick, other, by_placing);
                lifts = lifts || side == Side::panel;
                stands = stands || side == Side::frame || side == Side::unsure;
            };
            for (const auto &tie : scheme_.ties) {
                if (tie.still == self)
                    look(tie.mate->still, tie.moving, false);
                if (tie.moving == self)
                    look(tie.mate->moving, tie.still, false);
            }
            for (const auto &rule : scheme_.rules)
                for (std::size_t i = 0; i < rule.ends.size(); ++i)
                    if (rule.ends[i] == self)
                        for (const auto other : rule.ends)
                            look(rule.placing->ends[i].end, other, true);
            if (stands)
                fault(its.name + " stands on what is lifted here, and its own weight isn't known.");
            else if (lifts)
                result.lifters.push_back(lifter);
        }
    }

    /** What would make the weight wrong, and what a member should know of it. */
    void check() {
        for (const auto &tie : scheme_.ties) {
            if (scheme_.is_lifter(tie.still) || scheme_.is_lifter(tie.moving))
                continue;
            const auto one = role(tie.still), other = role(tie.moving);
            const bool across = (one == Role::fully && other == Role::frame) || (one == Role::frame && other == Role::fully);
            if (across && is_turning(tie.mate->type))
                fault("The joint \"" + words_of(tie) + "\" also holds what is lifted, so the mechanism carries only a part of the weight. How much can't be worked out here.");
            if (across && is_sliding(tie.mate->type))
                result.notes.push_back("The joint \"" + words_of(tie) + "\" guides what is lifted. It is taken to carry no weight.");
        }
        for (std::size_t node = 0; node < scheme_.nodes.size(); ++node) {
            if (is_lifted(node) && scheme_.nodes[node].grounded)
                result.notes.push_back(name(node) + " is set to stay still, although the mechanism lifts it.");
            if (!is_open(node) || scheme_.nodes[node].grounded || !result.problem.empty())
                continue;
            for (std::size_t lifted = 0; lifted < scheme_.nodes.size(); ++lifted)
                if (is_lifted(lifted) && touch(scheme_.nodes[node], scheme_.nodes[lifted])) {
                    fault(name(node) + " touches " + name(lifted) + " but isn't joined to it or to the frame. Join it, so that it is clear whether it is lifted too.");
                    break;
                }
        }
    }
    std::string words_of(const Tie &tie) const { return name(tie.moving) + " on " + name(tie.still); }

    const Scheme &scheme_;
    Clusters fixed_;
    std::vector<Role> roles_; ///< By the root of what is fixed together.
    std::set<std::size_t> carried_; ///< The mechanisms that something holds.
};

} // namespace

Lifts lifts_of(const Model &model, const PlacedParts &placed) {
    Scheme scheme(model, placed);
    std::set<std::size_t> done;
    for (std::size_t lifter = 0; lifter < scheme.all.lifters.size(); ++lifter) {
        if (done.contains(lifter))
            continue;
        auto set = Lifting(scheme, lifter).result;
        done.insert(set.lifters.begin(), set.lifters.end());
        scheme.all.sets.push_back(std::move(set));
    }
    return std::move(scheme.all);
}

} // namespace assembly
