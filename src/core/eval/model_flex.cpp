/**
 * @file
 * What the steps of snap fits, living hinges and springs share: axes, rays, named prisms and the settings of the printer.
 */
#include "core/eval/model_flex.h"

#include "core/eval/model_steps.h"
#include "core/kernel/history.h"
#include "core/kernel/thread.h"
#include "core/model.h"
#include "core/naming/names.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace eval::model_flex {

using kernel::Error;
using kernel::From;
using kernel::Vec3;
using model_steps::refuse;
using model_steps::text_of;

Vec3 axis(int index, double sign) {
    return {index == 0 ? sign : 0, index == 1 ? sign : 0, index == 2 ? sign : 0};
}

double along(const Vec3 &point, int index) { return index == 0 ? point.x : index == 1 ? point.y : point.z; }

Vec3 with(Vec3 point, int index, double coordinate) {
    (index == 0 ? point.x : index == 1 ? point.y : point.z) = coordinate;
    return point;
}

Vec3 cross(const Vec3 &a, const Vec3 &b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }

kernel::Result<std::optional<double>> first_hit(const kernel::Shape &shape, const Vec3 &from, const Vec3 &way) {
    const auto found = kernel::crossings(shape, from, way);
    if (!found)
        return found.failure();
    if (found->empty())
        return std::optional<double>{};
    return std::optional<double>{*std::min_element(found->begin(), found->end())};
}

kernel::Outline polygon(const std::vector<kernel::Point2> &points) {
    kernel::Outline outline;
    for (std::size_t i = 0; i < points.size(); ++i)
        outline.emplace_back(kernel::Line{points[i], points[(i + 1) % points.size()]});
    return outline;
}

kernel::Result<features::Named> slab(const kernel::Outline &outline, const Vec3 &origin, const Vec3 &u, const Vec3 &v, double length,
                                     const std::string &id, const std::string &parts, const std::vector<std::string> &roles) {
    const auto normal = cross(u, v);
    const kernel::Profile profile{outline, {}, kernel::Plane{origin, u, normal}};
    const auto made = kernel::extrude_traced(profile, normal, length);
    if (!made)
        return made.failure();
    naming::FaceNames names(made->faces.size());
    for (std::size_t i = 0; i < made->faces.size(); ++i)
        for (const auto &one : made->faces[i]) {
            if (one.what == From::What::start || one.what == From::What::end)
                names[i].push_back(naming::made_from(id, parts, one.what == From::What::start ? "start" : "end"));
            else if (one.what == From::What::piece && one.operand == 0 && one.number < roles.size())
                names[i].push_back(naming::made_from(id, parts, roles[one.number]));
        }
    return features::Named{made->shape, std::move(names)};
}

kernel::Result<Solid> joined(const Solid &body, const features::Named &tool) {
    double tolerance = 0;
    const auto made = kernel::combine_traced(kernel::Boolean::join, body.shape, tool.shape, &tolerance);
    if (!made)
        return made.failure();
    return Solid{made->shape, naming::follow(made->faces, {&body.faces, &tool.faces}), std::max(tolerance, body.tolerance)};
}

void from_printer(Step &step, const core::Model &model, const std::string &name, const char *setting, double otherwise) {
    if (step.values.contains(name))
        return;
    step.values[name] = otherwise;
    if (model.printer)
        if (const auto found = model.printer->values.find(setting); found != model.printer->values.end())
            step.values[name] = found->second;
}

void take_two(Step &step, const json::Object &params, const char *first, const char *second, const Plan &plan) {
    const auto *one = text_of(params, first);
    const auto *other = text_of(params, second);
    if (!one || !other)
        return refuse(step, Error::bad_input, std::string("It names no `") + (one ? second : first) + "` body.");
    if (*one == *other)
        return refuse(step, Error::bad_input, "It needs two different bodies.");
    if (!body_in(plan, *one))
        return refuse(step, Error::lost_reference, "The body " + *one + " is not before it.");
    step.references["body"] = *one;
    model_steps::use(step, plan, *other);
}

} // namespace eval::model_flex
