// Steps and bodies for tests of the evaluator, and a gate that holds steps without sleeping.
//
// HackCAD's kernel has no fillets and shells yet (#40, #41): `fillet` and `shell` here cut the corners and the inside out
// of a block with the booleans that it has. What the evaluator does with them is the same.
#pragma once

#include "core/eval/evaluator.h"

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace evals {

inline kernel::Result<eval::Solid> solid(const kernel::Result<kernel::Shape> &shape, const eval::Step &step) {
    if (!shape)
        return shape.failure();
    eval::Solid made{*shape, {}};
    for (std::uint32_t i = 1, faces = kernel::face_count(*shape); i <= faces; ++i)
        made.faces.push_back({step.id + "/" + std::to_string(i)});
    return made;
}

/** A block at a place, for cutting and joining. */
inline kernel::Result<kernel::Shape> block(double x, double y, double z, double width, double depth, double height) {
    using kernel::Line;
    return kernel::extrude({{Line{{x, y}, {x + width, y}}, Line{{x + width, y}, {x + width, y + depth}},
                             Line{{x + width, y + depth}, {x, y + depth}}, Line{{x, y + depth}, {x, y}}},
                            {},
                            {{0, 0, z}}},
                           {0, 0, 1}, height);
}

inline kernel::Result<eval::Solid> combine(kernel::Boolean how, const eval::Inputs &inputs, const kernel::Result<kernel::Shape> &with) {
    if (!with)
        return with.failure();
    return solid(kernel::combine(how, inputs.body->shape, *with), inputs.step);
}

/** The types of steps that the tests have. */
inline const eval::Registry &types() {
    static const eval::Registry all{
        {"block", {1, [](const eval::Inputs &in) {
                       const auto &v = in.step.values;
                       return solid(kernel::box(v.at("width"), v.at("depth"), v.at("height")), in.step);
                   }}},
        {"fillet", {1, [](const eval::Inputs &in) -> kernel::Result<eval::Solid> {
                        const auto size = kernel::measure(in.body->shape);
                        const double r = in.step.values.at("radius");
                        if (r * 2 >= size->high.x || r * 2 >= size->high.y)
                            return kernel::Failure{kernel::Error::bad_input, "The radius does not fit on the edges."};
                        eval::Solid now = *in.body;
                        for (const double x : {0.0, size->high.x - r})
                            for (const double y : {0.0, size->high.y - r}) {
                                const auto cut = combine(kernel::Boolean::cut, {in.step, &now, {}}, block(x, y, 0, r, r, size->high.z));
                                if (!cut)
                                    return cut;
                                now = *cut;
                            }
                        return now;
                    }}},
        {"shell", {1, [](const eval::Inputs &in) {
                       const auto size = kernel::measure(in.body->shape);
                       const double t = in.step.values.at("wall") + 3; // clear of the corners that `fillet` cuts
                       return combine(kernel::Boolean::cut, in, block(t, t, t, size->high.x - 2 * t, size->high.y - 2 * t, size->high.z));
                   }}},
        {"boss", {1, [](const eval::Inputs &in) {
                      const auto &v = in.step.values;
                      return combine(kernel::Boolean::join, in, block(v.at("x"), v.at("y"), 0, 2, 2, v.at("height")));
                  }}},
        {"socket", {1, [](const eval::Inputs &in) {
                        return solid(kernel::combine(kernel::Boolean::cut, in.body->shape, in.others.front()->shape), in.step);
                    }}},
    };
    return all;
}

inline eval::Step step(const std::string &type, int number, std::map<std::string, double> values) {
    auto name = type + " " + std::to_string(number);
    name[0] = static_cast<char>(name[0] - 'a' + 'A');
    return {type + "-" + std::to_string(number), name, type, std::move(values), {}};
}

inline eval::Step block_step(int number, double height, double width = 40, double depth = 30) {
    return step("block", number, {{"width", width}, {"depth", depth}, {"height", height}});
}

/** A block of 80 x 80 mm with bosses on its top; `steps` in all. Each one is a boolean on the result of those before. */
inline eval::Body tower(int steps, double height = 10) {
    eval::Body body{"tower", "part-1", {block_step(1, height, 80, 80)}};
    for (int i = 2; i <= steps; ++i)
        body.steps.push_back(step("boss", i, {{"x", 1.0 + (i % 10) * 7}, {"y", 1.0 + (i / 10) * 7}, {"height", height + 5}}));
    return body;
}

inline double volume(const eval::BodyReport &body) { return body.solid ? kernel::measure(body.solid->shape)->volume : -1; }

/** The states of the steps of a body, such as "built failed not_built". */
inline std::string states(const eval::BodyReport &body) {
    std::string all;
    for (const auto &one : body.steps)
        all += (all.empty() ? "" : " ") + std::string(eval::name(one.state));
    return all;
}

/** Looks at every step that is really computed, by whatever thread, as long as it lives. */
class Probed {
  public:
    explicit Probed(eval::Probe probe) { eval::set_probe(std::move(probe)); }
    ~Probed() { eval::set_probe(nullptr); }
    Probed(const Probed &) = delete;
    Probed &operator=(const Probed &) = delete;
};

/** Holds the thread that passes until someone opens it, and tells who has come. Nothing sleeps. */
class Gate {
  public:
    /** Waits until the gate is open for this visitor. */
    void pass(double visitor) {
        std::unique_lock guard(lock_);
        ++visits_[visitor];
        moved_.notify_all();
        moved_.wait(guard, [&] { return visitor <= open_for_; });
    }

    /** Lets everyone through whose number is not higher. */
    void open(double up_to = 1e300) {
        {
            const std::scoped_lock guard(lock_);
            open_for_ = up_to;
        }
        moved_.notify_all();
    }

    /** Whether the visitor came; waits for it, up to a minute. */
    bool came(double visitor) {
        std::unique_lock guard(lock_);
        return moved_.wait_for(guard, std::chrono::minutes(1), [&] { return visits_.contains(visitor); });
    }

    int visits(double visitor) {
        const std::scoped_lock guard(lock_);
        const auto found = visits_.find(visitor);
        return found == visits_.end() ? 0 : found->second;
    }

  private:
    std::mutex lock_;
    std::condition_variable moved_;
    std::map<double, int> visits_;
    double open_for_ = -1e300;
};

} // namespace evals
