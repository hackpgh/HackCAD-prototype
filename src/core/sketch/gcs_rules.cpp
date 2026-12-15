#include "core/sketch/gcs_rules.h"

#include <cmath>
#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

namespace sketch::gcs {
namespace {

/** A rule given by a function of its numbers, which returns the error and fills in how it changes with each of them. */
class Rule : public GCS::Constraint {
  public:
    using Error = std::function<double(const std::vector<double> &numbers, std::vector<double> &slopes)>;

    Rule(std::vector<double *> numbers, Error error) : error_(std::move(error)) {
        pvec = std::move(numbers);
        origpvec = pvec;
    }

    void errorgrad(double *err, double *grad, double *param) override {
        std::vector<double> numbers, slopes(pvec.size());
        for (const double *number : pvec)
            numbers.push_back(*number);
        const double error = error_(numbers, slopes);
        if (err)
            *err = error;
        if (!grad)
            return;
        *grad = 0;
        for (std::size_t i = 0; i < pvec.size(); ++i)
            if (pvec[i] == param)
                *grad += slopes[i];
    }

  private:
    Error error_;
};

} // namespace

bool left_of(const GCS::Line &line, const GCS::Point &point) {
    return (*line.p2.x - *line.p1.x) * (*point.y - *line.p1.y) - (*line.p2.y - *line.p1.y) * (*point.x - *line.p1.x) >= 0;
}

GCS::Constraint *tangent(GCS::Line &line, GCS::Circle &circle, std::optional<GCS::Point> joined) {
    if (joined)
        return new GCS::ConstraintPerpendicular(line.p1, line.p2, circle.center, *joined);
    return new GCS::ConstraintP2LDistance(circle.center, line, circle.rad, left_of(line, circle.center));
}

GCS::Constraint *tangent(GCS::Circle &a, GCS::Circle &b, std::optional<GCS::Point> joined) {
    if (joined)
        return new GCS::ConstraintPointOnLine(b.center, a.center, *joined);
    const double apart = std::hypot(*b.center.x - *a.center.x, *b.center.y - *a.center.y);
    return new GCS::ConstraintTangentCircumf(a.center, b.center, a.rad, b.rad, apart < *a.rad || apart < *b.rad);
}

std::array<GCS::Constraint *, 2> halfway(const GCS::Point &a, const GCS::Point &b, const GCS::Point &middle) {
    const std::vector<double> halves{0.5, 0.5};
    return {new GCS::ConstraintCenterOfGravity({middle.x, a.x, b.x}, halves),
            new GCS::ConstraintCenterOfGravity({middle.y, a.y, b.y}, halves)};
}

GCS::Constraint *overall_length(const GCS::Circle &a, const GCS::Circle &b, double *value) {
    return new Rule({a.center.x, a.center.y, b.center.x, b.center.y, a.rad, b.rad, value},
                    [](const std::vector<double> &n, std::vector<double> &slopes) {
                        const double x = n[2] - n[0], y = n[3] - n[1], apart = std::hypot(x, y);
                        if (apart > 0)
                            slopes = {-x / apart, -y / apart, x / apart, y / apart, 1, 1, -1};
                        return apart + n[4] + n[5] - n[6];
                    });
}

GCS::Constraint *major_diameter(const GCS::Ellipse &ellipse, double *value) {
    return new Rule({ellipse.center.x, ellipse.center.y, ellipse.focus1.x, ellipse.focus1.y, ellipse.radmin, value},
                    [](const std::vector<double> &n, std::vector<double> &slopes) {
                        const double x = n[2] - n[0], y = n[3] - n[1], half = std::hypot(x, y, n[4]);
                        if (half > 0)
                            slopes = {-2 * x / half, -2 * y / half, 2 * x / half, 2 * y / half, 2 * n[4] / half, -1};
                        return 2 * half - n[5];
                    });
}

GCS::Constraint *to_left(const GCS::Line &line, const GCS::Point &point, double *value) {
    return new Rule({line.p1.x, line.p1.y, line.p2.x, line.p2.y, point.x, point.y, value},
                    [](const std::vector<double> &n, std::vector<double> &slopes) {
                        const double x = n[2] - n[0], y = n[3] - n[1], size = std::hypot(x, y), u = n[4] - n[0], v = n[5] - n[1];
                        if (!(size > 0))
                            return -n[6];
                        const double away = (x * v - y * u) / size;
                        const double along = (x * u + y * v) / (size * size); // how far along the line the point is, of 1
                        slopes = {(1 - along) * y / size, (along - 1) * x / size, along * y / size, -along * x / size,
                                  -y / size, x / size, -1};
                        return away - n[6];
                    });
}

GCS::Constraint *across(const GCS::Line &line, const GCS::Point &a, const GCS::Point &b) {
    return new Rule({line.p1.x, line.p1.y, line.p2.x, line.p2.y, a.x, a.y, b.x, b.y},
                    [](const std::vector<double> &n, std::vector<double> &slopes) {
                        const double size = std::hypot(n[2] - n[0], n[3] - n[1]);
                        if (!(size > 0))
                            return 0.0;
                        const double x = (n[2] - n[0]) / size, y = (n[3] - n[1]) / size, u = n[6] - n[4], v = n[7] - n[5];
                        const double along = x * u + y * v, dx = (u - along * x) / size, dy = (v - along * y) / size;
                        slopes = {-dx, -dy, dx, dy, -x, -y, x, y};
                        return along;
                    });
}

GCS::Constraint *same_way(double *a, double *b) {
    return new Rule({a, b}, [](const std::vector<double> &n, std::vector<double> &slopes) {
        const double apart = n[0] - n[1];
        slopes = {std::cos(apart), -std::cos(apart)};
        return std::sin(apart);
    });
}

GCS::Constraint *mirrored_way(double *a, double *b, const GCS::Line &line) {
    return new Rule({a, b, line.p1.x, line.p1.y, line.p2.x, line.p2.y}, [](const std::vector<double> &n, std::vector<double> &slopes) {
        const double x = n[4] - n[2], y = n[5] - n[3], size = x * x + y * y;
        const double apart = n[0] + n[1] - 2 * std::atan2(y, x), steep = std::cos(apart);
        if (size > 0)
            slopes = {steep, steep, -2 * steep * y / size, 2 * steep * x / size, 2 * steep * y / size, -2 * steep * x / size};
        return std::sin(apart);
    });
}

} // namespace sketch::gcs
