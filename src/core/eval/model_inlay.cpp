#include "core/eval/model_inlay.h"

#include "core/attach/attachment.h"
#include "core/eval/model_artwork.h"
#include "core/eval/model_splits.h"
#include "core/eval/model_steps.h"
#include "core/features/extrude.h"
#include "core/features/hole.h"
#include "core/inlay/shape.h"
#include "core/kernel/face.h"
#include "core/kernel/relief.h"
#include "core/naming/names.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_inlay {
namespace {

using core::artwork::Shapes;
using kernel::Error;
using kernel::Failure;
using kernel::Plane;
using kernel::Point2;
using model_steps::reference;
using model_steps::refuse;
using model_steps::text_of;
using model_steps::value;

/** Kept with a pocket that is as deep as the stock is thick. */
constexpr double SAME = 1e-6;

/** The outlines of both parts on the face, and what cuts them. */
struct Outlines {
    Plane plane;
    inlay::Pair pair;
    inlay::Reached reached;
    double bit = 0;
};

std::string bit_text(double bit) { return "A " + stock::length_text(bit, core::Units::inch_fractions) + " bit"; }

// trace: R-WOOD-015.C2, C3, C4
kernel::Result<Outlines> outlines_of(const Inputs &inputs) {
    const auto there = model_artwork::laid(inputs);
    if (!there) // C8
        return there.failure().reason == model_artwork::NOTHING_CLOSED ? Failure{Error::bad_input, "The shape is not closed."} : there.failure();
    if (!there->flat)
        return Failure{Error::bad_input, "An inlay goes on a flat face."};
    if (there->shapes.size() != 1)
        return Failure{Error::bad_input, "An inlay takes one closed shape. This has " + std::to_string(there->shapes.size()) + "."};
    const auto &shape = there->shapes.front();
    std::size_t pieces = shape.outer.size();
    for (const auto &hole : shape.holes)
        pieces += hole.size();
    if (pieces > inlay::MOST_PIECES)
        return Failure{Error::bad_input, "This shape is too large for an inlay: it takes up to " + std::to_string(inlay::MOST_PIECES) + " lines and curves."};
    const Failure crossed{Error::bad_input, "This shape crosses itself, so it has no inside to cut."};
    const auto &step = inputs.step;
    const auto best = step.values.contains("bit") ? std::optional(value(step, "bit")) : inlay::best_bit(shape);
    if (!best)
        return crossed;
    auto reached = inlay::reached(shape, *best);
    auto pair = inlay::pair_of(shape, *best, value(step, "gap"));
    if (!reached || !pair)
        return crossed;
    if (pair->pocket.empty())
        return Failure{Error::bad_input, bit_text(*best) + " does not fit into this shape."};
    if (pair->insert.empty())
        return Failure{Error::bad_input, "With this fit nothing is left of the insert."};
    return Outlines{there->plane, std::move(*pair), std::move(*reached), *best};
}

json::Value on_face(const Plane &plane, const std::vector<Point2> &line) {
    json::Array points;
    for (const auto &point : line) {
        const auto at = features::on_frame(plane, point.x, point.y);
        points.push_back(model_steps::numbers({at.x, at.y, at.z}));
    }
    return {std::move(points)};
}

/** What the panel shows of it: the bit, what it cannot reach, the corners it rounds and the outline of the insert (SCR-WOOD-07 E5). */
std::string about(const Outlines &lines) {
    json::Array missed, insert;
    for (const auto &line : lines.reached.missed)
        missed.push_back(on_face(lines.plane, line));
    const auto add = [&](const kernel::Outline &outline) {
        auto points = core::artwork::points_of(outline, 6);
        if (!points.empty())
            points.push_back(points.front());
        insert.push_back(on_face(lines.plane, points));
    };
    for (const auto &shape : lines.pair.insert) {
        add(shape.outer);
        for (const auto &hole : shape.holes)
            add(hole);
    }
    json::Object marks{{"bit", {lines.bit}},
                       {"corners", on_face(lines.plane, lines.reached.corners)},
                       {"missed", {std::move(missed)}},
                       {"insert", {std::move(insert)}}};
    return json::write(json::Value{json::Object{{"inlay", {std::move(marks)}}}});
}

/** Names of the pieces of an outline of the insert, as extrude() takes them. */
std::vector<std::string> pieces_of(std::size_t outline, std::size_t count) {
    std::vector<std::string> names;
    for (std::size_t i = 0; i < count; ++i)
        names.push_back("insert/outline-" + std::to_string(outline) + "/piece-" + std::to_string(i + 1));
    return names;
}

// trace: R-WOOD-015.C1, C6
kernel::Result<Solid> insert_of(const Inputs &inputs) {
    const auto &step = inputs.step;
    const auto *original = model_steps::solid_of(inputs, reference(step, "base"), reference(step, "after"));
    if (!original)
        return Failure{Error::lost_reference, "The body with the pocket is not there."};
    const auto named = json::parse(reference(step, "face"));
    const auto face = core::attach::part_name_from(named ? &*named : nullptr);
    if (!face)
        return Failure{Error::bad_input, "It names no face to go on."};
    const auto names = naming::Index::of(original->shape, std::make_shared<const naming::FaceNames>(original->faces));
    if (!names)
        return names.failure();
    auto found = naming::resolve(*names, {kernel::Part::face, face->path, face->seen ? std::optional(*face->seen) : std::nullopt, naming::Takes::plane});
    if (!found)
        return found.failure();
    if (found->numbers.empty())
        return Failure{Error::lost_reference, "The face of the pocket is not there any longer."};
    Inputs of_face = inputs;
    of_face.body = original;
    of_face.picks = {std::move(*found)};
    const auto lines = outlines_of(of_face);
    if (!lines)
        return lines.failure();
    std::vector<features::Region> regions;
    std::size_t outline = 0;
    for (auto shape : lines->pair.insert) {
        shape.plane = model_steps::moved_by(lines->plane, -value(step, "depth"));
        features::Region region{shape, regions.empty() ? std::string("insert") : "insert-" + std::to_string(regions.size() + 1), {pieces_of(++outline, shape.outer.size())}};
        for (const auto &hole : shape.holes)
            region.pieces.push_back(pieces_of(++outline, hole.size()));
        regions.push_back(std::move(region));
    }
    auto made = features::extrude(regions, {.distance = value(step, "thickness")}, step.id);
    if (!made)
        return made.failure();
    return Solid{made->shape, made->faces};
}

// trace: R-WOOD-015.C1, C3, C5
kernel::Result<Solid> pocket_of(const Inputs &inputs) {
    const auto lines = outlines_of(inputs);
    if (!lines)
        return lines.failure();
    const auto &step = inputs.step;
    const auto made = kernel::relief(inputs.body->shape, lines->pair.pocket,
                                     {.face = inputs.picks.front().numbers.front(), .plane = lines->plane, .depth = value(step, "depth"), .raise = false, .through = false});
    if (!made)
        return made.failure();
    const auto names = naming::follow(made->made.faces, {&inputs.body->faces}, [&](const kernel::From &from) -> std::string {
        if (from.what == kernel::From::What::end)
            return step.id + "/floor";
        if (from.what == kernel::From::What::piece)
            return step.id + "/outline-" + std::to_string(from.operand + 1) + "/piece-" + std::to_string(from.number + 1) + "/side";
        return {};
    });
    Solid solid{made->made.shape, names, std::max(made->tolerance, inputs.body->tolerance)};
    if (!lines->reached.missed.empty())
        solid.check = bit_text(lines->bit) + " can't reach here.";
    if (made->over_edge)
        solid.check += std::string(solid.check.empty() ? "" : " ") + "Runs over the edge of the face.";
    solid.about = about(*lines);
    return solid;
}

} // namespace

kernel::Result<Solid> inlay(const Inputs &inputs) { return reference(inputs.step, "side") == "insert" ? insert_of(inputs) : pocket_of(inputs); }

void read_inlay(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    const auto &params = feature.params;
    model_artwork::read_artwork(step, feature, model, plan, part);
    step.values.erase("nozzle");
    step.references["side"] = "pocket";
    step.references["operation"] = "pocket";
    if (!step.values.contains("gap")) { // C2
        const auto *chosen = text_of(params, "fit");
        const auto fit = std::ranges::find_if(inlay::FITS, [&](const inlay::Fit &one) { return chosen && *chosen == one.id; });
        step.values["gap"] = (fit == inlay::FITS.end() ? inlay::FITS[1] : *fit).gap;
    }
    const auto given = params.find("face");
    if (given != params.end())
        step.references["face"] = json::write(given->second);
    const auto found = params.find("stock");
    const auto stock = found == params.end() ? nullptr : core::read_source(found->second);
    if (!stock)
        return refuse(step, Error::bad_input, "Pick a stock for the insert.");
    const auto entry = stock::entry_of(*stock);
    const double thick = entry.actual.thickness;
    if (thick < value(step, "depth") - SAME) // C6
        refuse(step, Error::bad_input, stock->name + " is thinner than the pocket is deep.");
    step.values["thickness"] = thick;
    step.references["material"] = entry.material;
}

void place_inlay(Plan &plan, Step step, std::string_view part) {
    const auto body = reference(step, "body");
    const auto found = std::ranges::find_if(plan.bodies, [&](const Body &one) { return one.id == body && one.part == part; });
    if (found == plan.bodies.end() || found->steps.empty())
        return onto_body(plan, std::move(step), part);
    const auto before = model_splits::last_step(*found);
    Step insert = step;
    for (const char *name : {"body", "operation"})
        insert.references.erase(name);
    insert.picks.clear();
    insert.references["side"] = "insert";
    insert.references["process"] = "cnc"; // C6; R-FAB-001 asks the first step of a body
    insert.references["base"] = body; // not `original`: the insert is cut by itself, whatever the panel is made with
    insert.references["after"] = model_splits::after_id(plan, before, body);
    insert.after.push_back(insert.references["after"]);
    model_steps::use(insert, plan, body);
    auto material = reference(step, "material");
    onto_body_after_uses(plan, std::move(step), part);
    own_body(plan, std::move(insert), part);
    std::string called = material;
    if (!called.empty())
        called.front() = static_cast<char>(std::tolower(static_cast<unsigned char>(called.front())));
    plan.bodies.back().name = called.empty() ? "Insert" : "Insert, " + called;
    plan.bodies.back().material = std::move(material);
}

} // namespace eval::model_inlay
