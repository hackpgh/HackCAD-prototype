#include "core/eval/model_interfaces.h"

#include "core/assembly/interfaces.h"
#include "core/assembly/mates.h"
#include "core/attach/attachment.h"
#include "core/eval/model_steps.h"
#include "core/features/extrude.h"
#include "core/features/fits.h"
#include "core/kernel/motion.h"
#include "core/kernel/splits.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace eval::model_interfaces {
namespace {

using kernel::Error;
using kernel::Failure;
using model_steps::reference;
using model_steps::refuse;
using model_steps::text_of;
using model_steps::value;

/** Less than this is no gap at all. */
constexpr double NOTHING = 1e-9;

/** A point just inside the outline of a region, which runs counter-clockwise, beside the middle of its longest side. */
sketch::Vec inside(const sketch::Region &region) {
    const auto &outline = region.outlines.front();
    sketch::Vec found = outline.front();
    double longest = 0;
    for (std::size_t i = 0; i < outline.size(); ++i) {
        const auto &a = outline[i], &b = outline[(i + 1) % outline.size()];
        const double dx = b.x - a.x, dy = b.y - a.y, length = std::hypot(dx, dy);
        if (length <= longest)
            continue;
        longest = length;
        const double by = 1e-4 * length;
        found = {(a.x + b.x) / 2 - dy / length * by, (a.y + b.y) / 2 + dx / length * by};
    }
    return found;
}

/** The regions that are filled: those outside, not the holes in them, but what lies in a hole again. */
json::Array filled(const sketch::Regions &regions) {
    json::Array names;
    for (const auto &region : regions.list) {
        if (region.outlines.empty())
            continue;
        const auto point = inside(region);
        const auto around = std::ranges::count_if(regions.list, [&](const sketch::Region &other) {
            if (other.name == region.name || other.outlines.empty())
                return false;
            auto whole = other;
            whole.outlines.resize(1);
            return sketch::contains(whole, point);
        });
        if (around % 2 == 0)
            names.emplace_back(region.name);
    }
    return names;
}

/** The regions a gap larger all round, and the holes in them smaller; one that vanishes is no hole any longer. */
std::optional<Failure> grow(std::vector<features::Region> &regions, double by) {
    if (std::abs(by) <= NOTHING)
        return {};
    for (auto &region : regions) {
        auto &profile = region.profile;
        const auto outer = kernel::grown(profile.outer, profile.plane, by);
        if (!outer)
            return outer.failure();
        profile.outer = *outer;
        std::vector<kernel::Outline> holes;
        for (const auto &hole : profile.holes)
            if (const auto smaller = kernel::grown(hole, profile.plane, -by))
                holes.push_back(*smaller);
        profile.holes = std::move(holes);
    }
    return {};
}

/** How far what two shapes have in common reaches along the normal of a plane; 0 when they have nothing in common. */
double common_height(const kernel::Shape &a, const kernel::Shape &b, const kernel::Plane &plane) {
    const auto common = kernel::combine_traced(kernel::Boolean::intersect, a, b);
    if (!common)
        return 0;
    const auto &x = plane.x_axis, &n = plane.normal;
    const kernel::Vec3 y{n.y * x.z - n.z * x.y, n.z * x.x - n.x * x.z, n.x * x.y - n.y * x.x};
    const auto flat = kernel::placed(common->shape, {{x.x, x.y, x.z, y.x, y.y, y.z, n.x, n.y, n.z}, {}});
    const auto box = flat ? kernel::volume_and_box(flat->shape) : kernel::Result<kernel::Measures>(flat.failure());
    return box ? box->high.z - box->low.z : 0;
}

/** Whether a body has a face with this name. */
bool has_face(const Solid &solid, const std::string &name) {
    return std::ranges::any_of(solid.faces, [&](const auto &names) { return std::ranges::find(names, name) != names.end(); });
}

} // namespace

kernel::Result<Solid> interface_step(const Inputs &in) {
    const auto &step = in.step;
    if (!in.body)
        return Failure{Error::bad_input, "There is no body before it to work on."};
    const auto plane = model_steps::plane_of(in);
    if (!plane)
        return plane.failure();
    auto regions = model_steps::regions_from(reference(step, "regions"), *plane);
    if (regions.empty())
        return Failure{Error::bad_input, "Draw the shape of the join."};
    const bool cuts = reference(step, "operation") == "cut";
    const double by = cuts ? value(step, "grow") : 0, depth = value(step, "depth") + std::max(by, 0.0);
    if (const auto problem = grow(regions, by))
        return *problem;
    if (cuts)
        for (auto &region : regions)
            for (auto &pieces : region.pieces) // the pieces of the larger outline are not in the order of those drawn
                std::ranges::fill(pieces, "wall");
    const auto tool = features::extrude(regions, {.distance = depth, .reverse = reference(step, "reverse") == "yes"}, step.id);
    if (!tool)
        return tool.failure();
    const auto beside = Failure{Error::touches_nothing, "The shape does not reach " + reference(step, "partName") + "."};
    auto made = model_steps::combined(in, *tool);
    if (!made)
        return made.failure().error == Error::touches_nothing ? beside : made.failure();
    if (!cuts)
        return kernel::solid_count(made->shape) > kernel::solid_count(in.body->shape) ? kernel::Result<Solid>(beside) : made;
    // A floor that is not there: the cut comes out on the other side.
    for (const auto &region : regions)
        if (!has_face(*made, step.id + "/" + region.name + "/end")) {
            const auto thick = common_height(in.body->shape, tool->shape, *plane);
            if (thick <= 1e-6)
                return beside;
            return Failure{Error::bad_input, "The cut goes through " + reference(step, "partName") + ", which is only " + features::number_text(thick) + " mm thick."};
        }
    return made;
}

void read_interface(Step &step, const core::Feature &feature, const core::Model &model, const Plan &, std::string_view part) {
    const auto lost = [&](const std::string &why) { refuse(step, Error::lost_reference, why); };
    if (const auto *body = text_of(feature.params, "body"))
        step.references["body"] = *body;
    const auto main = assembly::main_step(model, feature);
    const auto *home = main ? core::attach::part_of(model, main->id) : nullptr;
    if (!home)
        return lost("The step in the other part that it belongs to is gone.");
    if (main->id != feature.id)
        for (const char *size : {"depth", "gap"})
            take_length(step, model, *main, *home, size);
    const auto *joint = text_of(main->params, "joint");
    const auto mate = joint ? assembly::find_mate(model, *joint) : nullptr;
    if (!mate)
        return lost("The joint that it belongs to is gone.");
    const auto met = assembly::meeting_of(model, *mate);
    if (const auto *why = std::get_if<std::string>(&met))
        return lost(*why);
    const auto drawing = model_steps::drawing_of(step, model, text_of(main->params, "sketch"));
    if (!drawing)
        return;
    const auto *side = text_of(feature.params, "side"), *adds = text_of(main->params, "adds"), *fit = text_of(main->params, "fit");
    const bool still = !side || *side == "still", still_adds = !adds || *adds == "still", cuts = still != still_adds;
    if (cuts) {
        const auto wanted = features::fit_named(fit ? *fit : "").value_or(features::Fit::slip);
        const bool typed = step.values.contains("gap");
        model_steps::default_gap(step, model, part, wanted);
        const double gap = step.values.at("gap");
        step.values["grow"] = !typed && wanted == features::Fit::press ? -gap / 2 : gap;
    }
    step.values.erase("gap"); // the part with the shape stays as it is when only the fit changes
    const auto attachment = drawing->params.find("attachment");
    const auto &meeting = std::get<assembly::Meeting>(met);
    const auto plane = assembly::at_middle(still ? meeting.still : meeting.moving, attachment == drawing->params.end() ? json::Value{} : attachment->second);
    step.references["plane"] = json::write(core::attach::to_json(plane));
    step.references["operation"] = cuts ? "cut" : "join";
    step.references["reverse"] = still_adds ? "" : "yes"; // the shape goes out of the part that has it, into the other one
    if (const auto *own = core::attach::part_of(model, feature.id))
        step.references["partName"] = own->name;
    const auto read = sketch::from_json(drawing->params);
    const auto *drawn = std::get_if<sketch::Sketch>(&read);
    const auto names = drawn ? filled(sketch::regions(*drawn)) : json::Array{};
    if (drawn && names.empty())
        return refuse(step, Error::bad_input, "Draw the shape of the join.");
    if (auto regions = model_steps::regions_json(step, *drawing, names); !step.problem)
        step.references["regions"] = json::write(regions);
}

} // namespace eval::model_interfaces
