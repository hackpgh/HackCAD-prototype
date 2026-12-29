/**
 * @file
 * The commands and views of holes (R-FEAT-016, R-FEAT-017 C1, C2).
 */
#include "core/features/hole_commands.h"

#include "core/attach/body.h"
#include "core/features/fits.h"
#include "core/features/hole.h"
#include "core/features/hole_sizes.h"
#include "core/features/shape_commands.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/face.h"
#include "core/kernel/measure.h"
#include "core/project_commands.h"
#include "core/session.h"
#include "core/sketch/args.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <utility>
#include <vector>

namespace core::hole_commands {
namespace {

using Outcome = std::variant<Applied, Refusal>;

/** A text setting of a feature; empty when it has none. */
std::string text_in(const json::Object &params, const char *name) {
    const auto found = params.find(name);
    const auto *text = found == params.end() ? nullptr : found->second.as<std::string>();
    return text ? *text : std::string();
}

/** A number setting of a feature, or 0. */
double number_in(const json::Object &params, const char *name) {
    const auto found = params.find(name);
    const auto *number = found == params.end() ? nullptr : found->second.as<double>();
    return number ? *number : 0;
}

/** Why the settings of a hole do not go together; nothing when they do. */
std::optional<Refusal> refused(const Model &, const std::string &, const json::Object &params) {
    const auto kind = features::hole_kind(text_in(params, "kind"));
    if (!kind)
        return Refusal{"`args.kind` is not a type of hole."};
    const auto size = text_in(params, "size");
    // An insert hole takes the insert for the screw it names, any other hole the screw of an insert it names.
    const auto *found = size == "custom" ? nullptr : features::matching_size(size, *kind == features::HoleKind::insert);
    if (size != "custom" && !found)
        return Refusal{"The library has no size " + size + "."};
    const auto fit = text_in(params, "fit");
    if (!fit.empty() && (size != "custom" || !features::fit_named(fit) || text_in(params, "holds").empty()))
        return Refusal{"A hole with a `fit` is of custom size and names the body it `holds`; the fit is clearance, running, slip or press."};
    if (size == "custom" && fit.empty() && !params.contains("diameter"))
        return Refusal{"A hole of custom size takes a `diameter`."};
    const auto through = params.find("through");
    const auto *goes = through == params.end() ? nullptr : through->second.as<bool>();
    if (!(goes && *goes) && !params.contains("depth") && !(found && found->insert))
        return Refusal{"A hole goes `through` or to a `depth`."};
    if (*kind == features::HoleKind::tapped && found && params.contains("diameter"))
        if (auto why = features::refused_drill(*found, number_in(params, "diameter")))
            return Refusal{std::move(*why)};
    const auto positions = params.find("positions");
    const auto *list = positions == params.end() ? nullptr : positions->second.as<json::Array>();
    if (!list || list->empty())
        return Refusal{"A hole takes one or more `positions`."};
    if (text_in(params, "thread") == "modelled" && (*kind != features::HoleKind::tapped || !found))
        return Refusal{"Only a tapped hole for a screw of the library can have a modelled thread."};
    return std::nullopt;
}

Outcome add_hole(const Model &before, const json::Value &args) {
    return shape_commands::add_step(before, args, "hole", "Hole", &refused);
}

/**
 * A new screw or type brings its standard sizes: what the member typed over the ones before goes, unless the command gives it again.
 * Only the drill for a thread stays, and refused() says when the new thread cannot take it.
 */
// trace: R-MACH-004.C5 R-MACH-005.C5
void drop_own_sizes(json::Object &params, json::Object &formulas, const json::Value &args) {
    const auto now = [&](const char *name) {
        const auto *given = args.member(name);
        const auto *text = given ? given->as<std::string>() : nullptr;
        return text ? *text : text_in(params, name);
    };
    const auto kind = now("kind"), size = now("size");
    if (size == "custom" || (kind == text_in(params, "kind") && size == text_in(params, "size")))
        return;
    const bool keeps_drill = kind == "tapped" && text_in(params, "kind") == "tapped" && text_in(params, "size") != "custom";
    for (const char *name : {"diameter", "head", "headDepth"}) {
        if (args.member(name) || (keeps_drill && std::string_view(name) == "diameter"))
            continue;
        params.erase(name);
        formulas.erase(name);
    }
}

Outcome edit_hole(const Model &before, const json::Value &args) {
    auto ready = project_commands::with_feature(before, sketch_args::text(args, "feature"), [&](Applied &, auto &features, std::size_t i) {
        if (features[i]->type == "hole")
            project_commands::replace(features[i], [&](Feature &step) { drop_own_sizes(step.params, step.formulas, args); });
    });
    if (std::holds_alternative<Refusal>(ready))
        return ready;
    return shape_commands::edit_step(std::get<Applied>(ready).model, args, "hole", &refused);
}

/** A drill of a table: its diameter, and its name where it has one. */
json::Value drill_json(const features::Drill &drill) {
    json::Object made{{"diameter", {drill.diameter}}};
    if (!drill.name.empty())
        made.emplace("name", json::Value{drill.name});
    return {std::move(made)};
}

/** The screws and inserts of the library, in the order of the list, each number with the standard it is from (UXR-MACH-001 C1). */
json::Value read_hole_sizes(const Session &, const json::Value &) {
    json::Array sizes;
    for (const auto &size : features::hole_sizes()) {
        json::Object one{{"id", {size.id}},
                         {"label", {size.label}},
                         {"series", {size.series}},
                         {"insert", {size.insert}},
                         {"inch", {size.inch}},
                         {"nominal", {size.nominal}},
                         {"pitch", {size.pitch}},
                         {"clearance", {size.clearance}},
                         {"head", {size.head}},
                         {"headDepth", {size.head_depth}},
                         {"flatHead", {size.flat_head}},
                         {"sinkAngle", {size.sink_angle}},
                         {"tapDrill", {size.tap_drill}},
                         {"source", {size.source}}};
        if (!size.insert) {
            one.emplace("thread", json::Value{features::thread_name(size)});
            one.emplace("minor", json::Value{features::minor_diameter(size)});
            one.emplace("percent", json::Value{features::thread_percent(size, size.tap_drill)});
            one.emplace("drill", drill_json(size.tap));
            one.emplace("close", drill_json(size.close));
            one.emplace("normal", drill_json(size.normal));
            one.emplace("loose", drill_json(size.loose));
            one.emplace("socketHead", json::Value{size.socket_head});
            one.emplace("sources", json::Value{json::Object{{"thread", {size.sources.thread}},
                                                            {"tapDrill", {size.sources.tap_drill}},
                                                            {"clearance", {size.sources.clearance}},
                                                            {"head", {size.sources.head}},
                                                            {"flatHead", {size.sources.flat_head}}}});
        }
        sizes.push_back({std::move(one)});
    }
    return {json::Object{{"sizes", {std::move(sizes)}}}};
}

/** The threads that the tapped holes of a part record (R-FEAT-017 C1, C2): for drawings, toolpaths and the view. */
json::Value read_threads(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &id = sketch_args::text(args, "part");
    const Part *part = nullptr;
    for (const auto &one : model->parts)
        if (one->id == id)
            part = one.get();
    if (!part)
        return sketch_args::problem("There is no part " + id + ".");
    json::Array threads;
    for (const auto &feature : part->features) {
        if (feature->type != "hole" || text_in(feature->params, "kind") != "tapped")
            continue;
        const auto *size = features::matching_size(text_in(feature->params, "size"), false);
        if (!size)
            continue;
        const auto through = feature->params.find("through");
        const auto *goes = through == feature->params.end() ? nullptr : through->second.as<bool>();
        json::Object thread{{"feature", {feature->id}},
                            {"standard", {std::string(size->inch ? "Unified" : "ISO metric")}},
                            {"size", {size->id}},
                            {"name", {features::thread_name(*size)}},
                            {"drill", {feature->params.contains("diameter") ? number_in(feature->params, "diameter") : size->tap_drill}},
                            {"pitch", {size->pitch}},
                            {"hand", {std::string(text_in(feature->params, "hand") == "left" ? "left" : "right")}},
                            {"modelled", {text_in(feature->params, "thread") == "modelled"}},
                            {"through", {goes && *goes}}};
        if (!(goes && *goes)) {
            thread.emplace("depth", json::Value{number_in(feature->params, "depth")});
            thread.emplace("drilled", json::Value{features::drilled_depth(*size, number_in(feature->params, "depth"))});
        }
        threads.push_back({std::move(thread)});
    }
    return {json::Object{{"threads", {std::move(threads)}}}};
}

/** The flat face that a round edge bounds and that holes start on. */
struct RimFace {
    std::uint32_t face = 0;
    kernel::Vec3 centre; ///< Of the edge.
};

/** The face beside a round edge that lies across its axis, or why holes cannot be centred on the edge. */
std::variant<RimFace, std::string> rim_face(const kernel::Shape &shape, double number) {
    const auto anatomy = kernel::anatomy(shape);
    if (!anatomy || number != std::floor(number) || number < 1 || number > static_cast<double>(anatomy->edges.size()))
        return std::string("The body has no such edge.");
    const auto edge = static_cast<std::uint32_t>(number);
    const auto size = kernel::size_of(shape, kernel::Part::edge, edge);
    if (!size || !size->centre)
        return std::string("The edge is not round.");
    const auto &beside = anatomy->edges[edge - 1];
    for (const auto face : {beside.first, beside.second}) {
        if (face != 0 && kernel::flat_face(shape, face))
            return RimFace{face, *size->centre};
    }
    return std::string("Holes start on a flat face.");
}

/** Where a click puts a hole on a face; on a round edge the hole goes to its centre and names the edge, which it can follow (C5). */
json::Value read_hole_place(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto body = sketch_args::text(args, "body");
    const auto *edge = args.member("edge");
    std::optional<json::Value> followed;
    double face_number = edge ? 0 : *args.member("face")->as<double>();
    std::optional<kernel::Vec3> at;
    if (edge) {
        const auto holder = attach::bodies_of(*model)(body);
        if (!holder)
            return sketch_args::problem("There is no body " + body + ".");
        const auto rim = rim_face(holder->shape(), *edge->as<double>());
        if (const auto *why = std::get_if<std::string>(&rim))
            return sketch_args::problem(*why);
        face_number = std::get<RimFace>(rim).face;
        at = std::get<RimFace>(rim).centre;
        if (const auto name = holder->name_of(kernel::Part::edge, static_cast<std::uint32_t>(*edge->as<double>()), body))
            followed = attach::to_json(*name);
    } else {
        const auto *given = args.member("at")->as<json::Array>();
        const auto coordinate = [&](std::size_t i) {
            const auto *value = i < given->size() ? (*given)[i].as<double>() : nullptr;
            return value ? *value : 0.0;
        };
        at = kernel::Vec3{coordinate(0), coordinate(1), coordinate(2)};
    }
    const auto clicked = attach::clicked_face(*model, body, face_number);
    if (const auto *why = std::get_if<std::string>(&clicked))
        return sketch_args::problem(*why);
    const auto &[made, face, name] = std::get<attach::ClickedFace>(clicked);
    const auto flat = kernel::flat_face(made, face);
    if (!flat)
        return sketch_args::problem("Holes start on a flat face.");
    const auto place = features::in_frame(features::hole_frame(flat->plane), *at);
    json::Object answer{{"face", attach::to_json(name)}, {"x", {place.x}}, {"y", {place.y}}};
    if (followed)
        answer.emplace("edge", std::move(*followed));
    return {std::move(answer)};
}

} // namespace

std::vector<Command> commands() {
    return {{"add_hole", &add_hole, &always_needs_bodies}, {"edit_hole", &edit_hole, &always_needs_bodies}};
}

std::vector<NamedView> views() {
    return {{"hole_sizes", &read_hole_sizes}, {"threads", &read_threads}, {"hole_place", &read_hole_place, true}};
}

} // namespace core::hole_commands
