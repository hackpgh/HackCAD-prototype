#include "core/assembly/touching.h"

#include "core/assembly/instances.h"
#include "core/assembly/mates.h"
#include "core/assembly/solver.h"
#include "core/bodies.h"
#include "core/kernel/measure.h"
#include "core/kernel/motion.h"

#include <algorithm>
#include <cstddef>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace assembly {
namespace {

using core::Model;

/** A body at its place, with a box along the axes around it. */
struct There {
    kernel::Shape shape;
    kernel::Vec3 low, high;
};

bool may_touch(const There &a, const There &b) {
    constexpr double ROOM = 0.001; // mm
    return a.low.x <= b.high.x + ROOM && b.low.x <= a.high.x + ROOM && a.low.y <= b.high.y + ROOM && b.low.y <= a.high.y + ROOM &&
           a.low.z <= b.high.z + ROOM && b.low.z <= a.high.z + ROOM;
}

/** Whether two parts meet without one being in the other. */
bool touch(const std::vector<There> &first, const std::vector<There> &second) {
    bool meet = false;
    for (const auto &a : first)
        for (const auto &b : second) {
            if (!may_touch(a, b))
                continue;
            const auto lies = kernel::between({.shape = a.shape, .part = kernel::Part::face, .number = 1}, {.shape = b.shape, .part = kernel::Part::face, .number = 1});
            if (!lies || lies->contact == kernel::Contact::overlapping)
                return false;
            meet = meet || lies->contact == kernel::Contact::touching;
        }
    return meet;
}

} // namespace

std::vector<TouchingPair> loose_pairs(const Model &model, const std::function<bool()> &stop) {
    std::vector<TouchingPair> pairs;
    if (model.instances.size() < 2)
        return pairs;
    const auto plan = eval::plan_of(model);
    std::map<std::string, std::vector<kernel::Shape>> of_part; // each part once, wherever it stands
    std::vector<std::string> parents{{}};
    for (const auto &group : model.assemblies)
        parents.push_back(group->id);
    for (const auto &parent : parents) {
        const auto there = held(model, parent);
        if (there.bodies.size() < 2)
            continue;
        std::vector<std::vector<There>> bodies(there.bodies.size());
        for (std::size_t i = 0; i < there.bodies.size(); ++i) {
            const auto one = find(model, there.bodies[i]);
            if (one->kind != "part" || one->mode == "reference" || one->hidden)
                continue; // a sub-assembly is joined by hand
            auto known = of_part.find(one->source);
            if (known == of_part.end()) {
                known = of_part.emplace(one->source, std::vector<kernel::Shape>()).first;
                for (const auto *body : bodies_of(plan, one->source)) {
                    if (stop())
                        return pairs;
                    if (const auto shape = core::shape(model, body->id); shape && *shape)
                        known->second.push_back(**shape);
                }
            }
            for (const auto &shape : known->second)
                if (const auto placed = kernel::placed(shape, there.assembly.bodies[i]))
                    if (const auto box = kernel::bounding_box(placed->shape))
                        bodies[i].push_back({placed->shape, box->low, box->high});
        }
        const auto roots = solver::roots(there.assembly);
        std::vector<bool> reached(bodies.size());
        // From the still one outwards; what is left then is looked at among itself in the same way.
        for (std::size_t next = 0; next <= bodies.size(); ++next) {
            const auto start = next == 0 ? there.assembly.still : next - 1;
            if (reached[start])
                continue;
            std::deque<std::size_t> wait;
            const auto reach = [&](std::size_t root) {
                for (std::size_t i = 0; i < bodies.size(); ++i)
                    if (!reached[i] && roots[i] == root) {
                        reached[i] = true;
                        wait.push_back(i);
                    }
            };
            reach(roots[start]);
            for (; !wait.empty(); wait.pop_front()) {
                const auto still = wait.front();
                for (std::size_t i = 0; i < bodies.size(); ++i) {
                    if (stop())
                        return pairs;
                    // What others already hang on moves with them all, and only one that hangs on nothing is loose.
                    if (reached[i] || roots[i] != i || find(model, there.bodies[i])->loose || !touch(bodies[still], bodies[i]))
                        continue;
                    pairs.push_back({.still = there.bodies[still], .moving = there.bodies[i]});
                    reach(i);
                }
            }
        }
    }
    return pairs;
}

} // namespace assembly
