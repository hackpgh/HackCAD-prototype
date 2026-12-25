#include "core/attach/follow.h"

#include "core/sketch/commands.h"
#include "core/sketch/solver.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace core::attach {
namespace {

constexpr double SMALLEST = 1e-5; // mm: a distance below this does not say on which side a shape is

/** How far the projected geometry may go at once without drawn shapes changing the side they are on. */
double longest_step(const sketch::Sketch &sketch) {
    double least = 1e9;
    for (const auto &rule : sketch.constraints) {
        if (rule.driving && rule.value && rule.type.find("distance") != std::string::npos && std::abs(*rule.value) > SMALLEST)
            least = std::min(least, std::abs(*rule.value));
        for (const auto &ref : rule.refs)
            if (const auto *entity = sketch.find(ref.entity); entity && (entity->kind == sketch::Kind::circle || entity->kind == sketch::Kind::arc))
                least = std::min(least, entity->numbers[2]);
    }
    return least / 2;
}

} // namespace

bool has_rules_on_projected(const sketch::Sketch &sketch) {
    std::set<std::string> projected;
    for (const auto &entity : sketch.entities)
        if (entity.reference)
            projected.insert(entity.id);
    return std::any_of(sketch.constraints.begin(), sketch.constraints.end(), [&](const sketch::Constraint &rule) {
        return std::any_of(rule.refs.begin(), rule.refs.end(), [&](const sketch::Ref &ref) { return projected.count(ref.entity) > 0; });
    });
}

std::optional<sketch::Sketch> follow(const sketch::Sketch &was, const sketch::Sketch &now) {
    double distant = 0;
    std::vector<std::size_t> moving; // places in both lists, which have the same entities
    for (std::size_t i = 0; i < now.entities.size(); ++i) {
        const auto &from = was.entities[i].numbers, &to = now.entities[i].numbers;
        if (from == to)
            continue;
        moving.push_back(i);
        for (std::size_t k = 0; k < to.size(); ++k)
            distant = std::max(distant, std::abs(to[k] - from[k]));
    }
    const int steps = static_cast<int>(std::clamp(std::ceil(distant / longest_step(was)), 1.0, 32.0));
    auto sketch = now;
    for (const auto i : moving)
        sketch.entities[i].numbers = was.entities[i].numbers;
    for (int step = 1; step < steps; ++step) {
        const double share = static_cast<double>(step) / steps;
        for (const auto i : moving)
            for (std::size_t k = 0; k < sketch.entities[i].numbers.size(); ++k)
                sketch.entities[i].numbers[k] = was.entities[i].numbers[k] * (1 - share) + now.entities[i].numbers[k] * share;
        auto solved = sketch::solve_quick(sketch);
        if (solved.status != sketch::Status::solved)
            break; // the last step is tried from as far as this came
        sketch = std::move(solved.sketch);
    }
    for (const auto i : moving)
        sketch.entities[i].numbers = now.entities[i].numbers;
    auto solved = sketch::solve(sketch);
    if (solved.status != sketch::Status::solved && steps > 1)
        solved = sketch::solve(now);
    return solved.status == sketch::Status::solved ? std::optional(std::move(solved.sketch)) : std::nullopt;
}

void put_drawing(std::shared_ptr<const Part> &part, std::size_t i, const sketch::Sketch &drawing) {
    auto copy = *part;
    copy.features[i] = std::make_shared<const Feature>(sketch_commands::with_drawing(*part->features[i], drawing));
    part = std::make_shared<const Part>(std::move(copy));
}

} // namespace core::attach
