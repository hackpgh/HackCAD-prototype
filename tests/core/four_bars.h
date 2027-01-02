// Four bars on revolute joints, for the tests of motors and of motion studies.
#pragma once

#include "link_work.h"

#include <cmath>
#include <string>
#include <vector>

namespace link_work {

inline constexpr double PI = 3.14159265358979323846;

/** The command that gives a part a value of its own. */
inline std::string stating(const std::string &name, const std::string &value, const std::string &part) {
    return commands::make("add_parameter", R"({"name":)" + in_quotes(name) + R"(,"formula":)" + in_quotes(value) + R"(,"part":)" + in_quotes(part) + "}");
}

// Four bars of these lengths on revolute joints.
struct FourBars : Machine {
    std::string crank, swing;
    double degrees = 0; ///< Where the crank stands when its joint is at 0.
    FourBars(double length, double coupler, double rocker, double ground, double start = 0) {
        const auto bar = [&](const std::string &name, double size, double x, double y, double turn) { return place(box(name, size, 2, 2), mate_work::turned(turn, x, y, 100)); };
        const double x = length * std::cos(start * PI / 180), y = length * std::sin(start * PI / 180), apart = std::hypot(ground - x, y);
        const double along = (coupler * coupler - rocker * rocker + apart * apart) / (2 * apart), up = std::sqrt(coupler * coupler - along * along);
        const double toward = std::atan2(-y, ground - x), meet = toward + std::atan2(up, along);
        const double end_x = x + coupler * std::cos(meet), end_y = y + coupler * std::sin(meet);
        const auto base = bar("Ground", ground, 0, 0, 0), first = bar("Crank", length, 0, 0, start), second = bar("Coupler", coupler, x, y, meet * 180 / PI),
                   third = bar("Rocker", rocker, ground, 0, std::atan2(end_y, end_x - ground) * 180 / PI);
        const auto inner = [&](const std::string &one) { return edge(one, "line-1", "line-4"); };
        const auto outer = [&](const std::string &one) { return edge(one, "line-1", "line-2"); };
        crank = join("revolute", inner(base), inner(first));
        join("revolute", outer(first), inner(second));
        swing = join("revolute", outer(base), inner(third));
        join("revolute", outer(third), outer(second));
        ends_ = {third, second};
        lengths_ = {rocker, coupler};
    }
    double open() const {
        const auto a = kernel::applied(at(ends_[0]), {lengths_[0], 0, 0}), b = kernel::applied(at(ends_[1]), {lengths_[1], 0, 0});
        return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z);
    }

  private:
    std::vector<std::string> ends_;
    std::vector<double> lengths_;
};

} // namespace link_work
