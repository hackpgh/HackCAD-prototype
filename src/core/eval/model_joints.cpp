/**
 * @file
 * The step of a joint of woodworking.
 */
#include "core/eval/model_joints.h"

#include "core/eval/model_flex.h"
#include "core/eval/model_steps.h"
#include "core/json.h"
#include "core/kernel/history.h"
#include "core/kernel/motion.h"
#include "core/naming/names.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_joints {

using features::Named;
using features::joint::Kind;
using features::joint::Piece;
using kernel::Error;
using kernel::Failure;
using kernel::Result;
using model_steps::reference;

namespace {

/** The joints whose mortise or hole a new one runs into, by the names of the walls that lie inside it (R-WOOD-006 C4). */
Result<std::set<std::string>> met(const Solid &body, const Named &tool) {
    std::set<std::string> joints;
    const auto common = kernel::combine_traced(kernel::Boolean::intersect, body.shape, tool.shape);
    if (!common)
        return common.failure().error == Error::nothing_left || common.failure().error == Error::empty_result ? Result(joints)
                                                                                                             : Result<std::set<std::string>>(common.failure());
    for (const auto &face : common->faces)
        for (const auto &from : face) {
            if (from.what != kernel::From::What::face || from.operand != 0 || from.number == 0 || from.number > body.faces.size())
                continue;
            for (const auto &name : body.faces[from.number - 1]) {
                const auto slash = name.find("/(");
                if (name.starts_with("joint-") && slash != std::string::npos &&
                    (name.compare(slash + 2, 7, "mortise") == 0 || name.compare(slash + 2, 4, "hole") == 0))
                    joints.insert(name.substr(0, slash));
            }
        }
    return joints;
}

/** All screws as one body. */
Result<Solid> screws(const features::joint::Layout &layout, const std::string &id) {
    std::vector<kernel::Shape> all;
    std::vector<naming::FaceNames> names;
    for (std::size_t i = 0; i + 1 < layout.screws.size(); i += 2) {
        std::optional<Named> one;
        for (const auto &piece : {layout.screws[i], layout.screws[i + 1]}) {
            auto made = features::joint::solid_of(piece, id);
            if (!made)
                return made.failure();
            if (auto failed = model_steps::join_into(one, *made))
                return *failed;
        }
        all.push_back(one->shape);
        names.push_back(one->faces);
    }
    const auto together = kernel::gathered(all);
    if (!together)
        return together.failure();
    std::vector<const naming::FaceNames *> operands;
    for (const auto &one : names)
        operands.push_back(&one);
    return Solid{.shape = together->shape, .faces = naming::follow(together->faces, operands)};
}

} // namespace

std::string last_step(const Body &body) {
    const auto found = std::find_if(body.steps.rbegin(), body.steps.rend(),
                                    [](const Step &one) { return !one.suppressed && one.because.empty(); });
    return found == body.steps.rend() ? std::string() : found->id + "@" + body.id;
}

features::joint::Settings settings_of(const Step &step) {
    features::joint::Settings all;
    all.kind = features::joint::kind_named(reference(step, "kind")).value_or(Kind::dado);
    for (const auto &[name, place] : {std::pair{"depth", &all.depth}, std::pair{"length", &all.length}, std::pair{"thickness", &all.thickness},
                                      std::pair{"shoulder", &all.shoulder}, std::pair{"diameter", &all.diameter}, std::pair{"edge", &all.edge},
                                      std::pair{"spacing", &all.spacing}, std::pair{"screw", &all.screw}, std::pair{"fingers", &all.fingers}})
        if (const auto found = step.values.find(name); found != step.values.end())
            *place = found->second;
    all.gap = model_steps::value(step, "gap");
    all.other_face = reference(step, "otherFace") == "yes";
    all.units = static_cast<core::Units>(static_cast<int>(model_steps::value(step, "units")));
    return all;
}

Result<Solid> joint(const Inputs &in) {
    const auto &step = in.step;
    const auto *first = model_steps::solid_of(in, reference(step, "first"), reference(step, "firstAfter"));
    const auto *second = model_steps::solid_of(in, reference(step, "second"), reference(step, "secondAfter"));
    if (!first || !second)
        return Failure{Error::bad_input, "A part of this joint has no shape."};
    if (first->mesh || second->mesh)
        return Failure{Error::bad_input, "A part of this joint is only triangles, which cannot be joined."};
    const auto layout = features::joint::layout(first->shape, second->shape, settings_of(step));
    if (!layout)
        return layout.failure();
    const auto side = reference(step, "side");
    if (side == "screws")
        return screws(*layout, step.id);
    if (!in.body)
        return Failure{Error::bad_input, "There is no body before it."};

    Solid made = *in.body;
    made.check.clear();
    std::set<std::string> meeting;
    for (const auto &piece : layout->pieces) {
        if (piece.first != (side == "first"))
            continue;
        const auto tool = features::joint::solid_of(piece, step.id);
        if (!tool)
            return tool.failure();
        if (piece.first && (layout->used.kind == Kind::tenon || layout->used.kind == Kind::dowel)) {
            const auto others = met(*in.body, *tool);
            if (!others)
                return others.failure();
            meeting.insert(others->begin(), others->end());
        }
        const auto next = piece.adds ? model_flex::joined(made, *tool) : model_steps::cut_by(made, *tool);
        if (!next)
            return next.failure();
        made = *next;
    }
    if (!meeting.empty()) {
        const auto names = json::parse(reference(step, "named"));
        std::string all;
        for (const auto &id : meeting) {
            const auto *name = names ? names->member(id) : nullptr;
            const auto *text = name ? name->as<std::string>() : nullptr;
            all += (all.empty() ? "" : ", ") + (text ? *text : id);
        }
        made.check = (layout->used.kind == Kind::tenon ? "The mortises of " : "The holes of ") + step.name + " and " + all + " meet inside the part.";
    }
    return made;
}

void read_joint(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view /*part*/) {
    const auto &params = feature.params;
    const auto text = [&](const char *name) {
        const auto *found = model_steps::text_of(params, name);
        return found ? *found : std::string();
    };
    step.references["kind"] = text("kind");
    step.values["units"] = static_cast<double>(model.units); // for the reasons
    if (const auto other = params.find("otherFace"); other != params.end())
        if (const auto *yes = other->second.as<bool>(); yes && *yes)
            step.references["otherFace"] = "yes";
    const std::array<std::string, 2> ids{text("first"), text("second")};
    step.references["first"] = ids[0];
    step.references["second"] = ids[1];
    if (ids[0] == ids[1])
        return model_steps::refuse(step, Error::bad_input, "A joint needs two parts.");
    json::Object named;
    for (std::size_t i = 0; i < 2; ++i) {
        const auto *body = body_in(plan, ids[i]);
        if (!body)
            return model_steps::refuse(step, Error::lost_reference, "A part of this joint, " + ids[i] + ", is not there any more.");
        if (!body->merged_into.empty())
            return model_steps::refuse(step, Error::bad_input, "A part of this joint was combined into another one.");
        const auto last = last_step(*body);
        if (last.empty()) {
            const auto off = std::ranges::find_if(body->steps, [](const Step &one) { return !one.off.empty() || !one.because.empty(); });
            if (off == body->steps.end())
                return model_steps::refuse(step, Error::bad_input, "A part of this joint is switched off.");
            step.because = off->because.empty() ? off->name : off->because;
            return;
        }
        step.references[i == 0 ? "firstAfter" : "secondAfter"] = last;
        step.after.push_back(last);
        for (const auto &one : body->steps) {
            if (one.type != "joint" || one.suppressed)
                continue;
            if (i == 0)
                named[one.id] = {one.name};
            const auto pair = std::pair{reference(one, "first"), reference(one, "second")};
            if (i == 0 && (pair == std::pair{ids[0], ids[1]} || pair == std::pair{ids[1], ids[0]}))
                return model_steps::refuse(step, Error::bad_input, "These parts are already joined by " + one.name + ".");
        }
    }
    step.references["named"] = json::write(json::Value{std::move(named)});
}

void place_joint(Plan &plan, Step step, std::string_view part) {
    bool placed = false;
    const auto id = step.id;
    for (const char *side : {"first", "second"})
        for (auto &body : plan.bodies)
            if (body.id == reference(step, side) && (placed ? body.id != reference(step, "first") : true)) {
                auto half = step;
                half.references["body"] = body.id;
                half.references["side"] = side;
                body.steps.push_back(std::move(half));
                placed = true;
                break;
            }
    if (!placed) // nothing to change any more: a body of its own that says so
        return own_body(plan, std::move(step), part);
    if (step.references["kind"] != "pocket" || step.problem || !step.because.empty())
        return;
    step.references["side"] = "screws";
    step.references["bought"] = "yes";
    own_body(plan, std::move(step), part);
    plan.bodies.back().name = "Pocket-hole screws";
}

} // namespace eval::model_joints
