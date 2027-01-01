// The changes of the module attach in the random walk: new sketches, and edges of bodies projected into one, given another source and
// set free, and named features projected.
#pragma once

#include "core/attach/named_features.h"
#include "core/attach/projection.h"
#include "core/json.h"
#include "core/model.h"

#include "walk.h"

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace walks {

// What a sketch with line-1 begins with, after the place where the line ends.
inline const std::string FIRST_RULES[] = {
    R"(,3]}],"constraints":[]})", R"(,3]}],"constraints":[{"id":"c-1","type":"horizontal","refs":[{"entity":"line-1"}]}]})",
    R"(,3]}],"constraints":[{"id":"c-1","type":"length","refs":[{"entity":"line-1"}],"value":5,"driving":false}]})"};

// Projects an edge of the first body into a sketch; with one in it already, gives that another source or breaks its link.
inline std::string change_of_projection(const core::Model &model, const core::Feature &sketch, bool breaks) {
    const auto feature = R"({"feature":")" + sketch.id + "\"";
    const auto drawn = std::get<sketch::Sketch>(sketch::from_json(sketch.params));
    const auto linked = std::find_if(drawn.entities.begin(), drawn.entities.end(), [](const auto &entity) { return entity.source.has_value(); });
    if (linked != drawn.entities.end() && breaks)
        return commands::make("break_link", feature + R"(,"entities":[")" + linked->id + "\"]}");
    const auto plane = core::attach::place_of(model, sketch).face.plane;
    const auto bodies = core::attach::bodies_of(model);
    for (const auto &part : model.parts)
        for (const auto &body : part->features)
            if (body->type == "extrude")
                for (const char *side : {"line-1", "line-2", "line-3", "line-4"}) {
                    const core::attach::Edge edge{body->id, body->id + "/" + side + "/side+" + body->id + "/region(line-1,line-2,line-3,line-4)/end"};
                    const auto named = R"({"feature":")" + edge.feature + R"(","path":")" + edge.path + "\"}";
                    if (linked == drawn.entities.end() && core::attach::project(drawn, plane, {edge}, bodies).index() == 0)
                        return commands::make("project_edges", feature + R"(,"edges":[)" + named + "]}");
                    if (linked != drawn.entities.end() && core::attach::relink(drawn, plane, linked->id, edge, bodies).index() == 0)
                        return commands::make("relink_edge", feature + R"(,"entity":")" + linked->id + R"(","edge":)" + named + "}");
                }
    return commands::make("rename_feature", feature + R"(,"name":"Nothing to project in )" + sketch.id + "\"}");
}

// Projects a named feature into a sketch (R-SKT-037); with none named yet, names the first extrude that has edges of its own.
inline std::optional<std::string> change_of_named(const core::Model &model, const core::Feature &sketch) {
    const auto drawn = std::get<sketch::Sketch>(sketch::from_json(sketch.params));
    const auto plane = core::attach::place_of(model, sketch).face.plane;
    const auto bodies = core::attach::bodies_of(model);
    for (const auto &part : model.parts)
        for (const auto &named : core::attach::named_features(model, *part, sketch.id)) {
            if (const auto found = core::attach::feature_of(model, named.id); !found || found->type != "extrude") // the hundreds of edges of a gear take half a minute
                continue;
            std::vector<core::attach::Edge> edges;
            for (const auto &[body, numbers] : core::attach::edges_of_feature(model, named.id, bodies))
                for (const auto number : numbers)
                    if (auto name = bodies(body)->name_of(kernel::Part::edge, number, body))
                        edges.push_back(std::move(*name));
            if (!edges.empty() && core::attach::project(drawn, plane, edges, bodies).index() == 0)
                return commands::make("project_feature", R"({"feature":")" + sketch.id + R"(","named":")" + named.id + R"(","on":true})");
        }
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->type == "extrude" && feature->name == core::attach::automatic_name(*feature) &&
                !core::attach::depends_on(model, feature->id, sketch.id) && !core::attach::edges_of_feature(model, feature->id, bodies).empty())
                return commands::make("rename_feature", R"({"feature":")" + feature->id + R"(","name":"Walked )" + feature->id + "\"}");
    return std::nullopt;
}

inline Walk attach() {
    Walk walk{.module = "attach", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.places = {{.place = 12, .part = [](const Step &step, const Part &part) -> std::optional<std::string> {
                        return commands::make("add_sketch", part.arg + R"(,"entities":[{"id":"line-1","kind":"line","start":[0,0],"end":[)" +
                                                                part.length + FIRST_RULES[step.below(3)]);
                    }, .feature = {}}};
    // The first sketch that can be gets an edge, then that another source, and then its link is broken, and then a named feature
    // (with a name given first when there is none); each takes the place of a command of a type that came before, after step 300.
    const auto projecting = std::make_shared<std::vector<std::string>>(std::vector<std::string>{"project_edges", "relink_edge", "break_link", "project_feature"});
    walk.waiting.emplace_back([projecting](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        std::optional<std::string> command;
        if (const std::string wanted = projecting->empty() ? "" : projecting->front();
            !wanted.empty() && step.number > 300 && step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            for (const auto &part : step.model.parts)
                for (const auto &feature : part->features)
                    if (feature->type == "sketch" && !projecting->empty() && projecting->front() == wanted && !command) {
                        if (wanted == "project_feature") { // a name first, when none is there, then the feature
                            command = change_of_named(step.model, *feature);
                            if (command && *json::parse(*command)->member("type")->as<std::string>() == wanted)
                                projecting->erase(projecting->begin());
                            continue;
                        }
                        const auto next = change_of_projection(step.model, *feature, wanted == "break_link");
                        if (*json::parse(next)->member("type")->as<std::string>() == wanted) {
                            command = next;
                            projecting->erase(projecting->begin());
                        }
                    }
        return command;
    });
    // After step 320 the first sketch is tagged and copied onto the top plane of its part, turned and mirrored, and the copy placed again
    // (R-SKT-038, R-SKT-039), each once in the place of a command of a type that came before.
    const auto copied = std::make_shared<int>(0);
    walk.waiting.emplace_back([copied](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*copied == 3 || step.number <= 320 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features) {
                if (feature->type != "sketch" || (*copied == 2) != feature->params.contains("placement"))
                    continue;
                if (++*copied == 3)
                    return commands::make("place_copy", R"({"feature":")" + feature->id + R"(","position":[-2,1],"rotation":1,"mirrored":false})");
                if (*copied == 1)
                    return commands::make("tag_sketch", R"({"feature":")" + feature->id + R"(","tags":["walked"]})");
                return commands::make("copy_sketch", R"({"from":")" + feature->id + R"(","part":")" + part->id +
                                                         R"(","attachment":{"plane":"top"},"anchor":{"kind":"outline"},"position":[3,4],"rotation":2,"mirrored":true})");
            }
        return std::nullopt;
    });
    // Between the steps of belts.h and marks.h the first sketch is linked onto the top plane of its part, again when the walk deleted that,
    // and the instance is placed again and unlinked (R-SKT-043), in the same way.
    enum class Linked { placed_once, placed_again, unlinked };
    const auto linked = std::make_shared<Linked>(Linked::placed_once);
    walk.waiting.emplace_back([linked](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*linked == Linked::unlinked || step.number <= 366 || (step.number >= 435 && step.number <= 500) || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        std::optional<std::string> link;
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features) {
                if (feature->type != "sketch")
                    continue;
                if (!feature->params.contains("linkedTo")) {
                    if (!link)
                        link = commands::make("copy_sketch", R"({"linked":true,"from":")" + feature->id + R"(","part":")" + part->id +
                                                                 R"(","attachment":{"plane":"top"},"position":[2,2]})");
                } else if (*linked == Linked::placed_once) {
                    *linked = Linked::placed_again;
                    return commands::make("place_copy", R"({"feature":")" + feature->id + R"(","position":[5,1],"rotation":3,"mirrored":true})");
                } else {
                    *linked = Linked::unlinked;
                    return commands::make("unlink_sketch", R"({"feature":")" + feature->id + "\"}");
                }
            }
        return link;
    });
    // After step 360 the second sketch of a part shows the first one, moved and turned, hidden, copied into it, shown again, removed, and
    // added at last (R-SKT-040, R-SKT-041), in the same way.
    const auto shown = std::make_shared<int>(0);
    walk.waiting.emplace_back([shown](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*shown == 7 || step.number <= 360 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        std::vector<std::string> sketches;
        std::string overlay;
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features)
                if (feature->type == "sketch" && !feature->params.at("entities").as<json::Array>()->empty()) {
                    sketches.push_back(feature->id);
                    if (const auto found = feature->params.find("overlays"); found != feature->params.end() && sketches.size() == 2)
                        overlay = *found->second.as<json::Array>()->front().member("id")->as<std::string>();
                }
        if (sketches.size() < 2 || overlay.empty() != (*shown == 0 || *shown == 4 || *shown == 6))
            return std::nullopt;
        const auto on = R"({"feature":")" + sketches[1] + "\"", its = on + R"(,"overlay":")" + overlay + "\"";
        switch (++*shown) {
        case 1:
        case 5:
            return commands::make("show_overlay", on + R"(,"sketch":")" + sketches[0] + "\"}");
        case 2:
            return commands::make("place_overlay", its + R"(,"shift":[2,1],"rotation":1,"mirrored":true})");
        case 3:
            return commands::make("hide_overlay", its + R"(,"hidden":true})");
        case 4:
            return commands::make("copy_overlay", its + "}");
        case 6:
            return commands::make("remove_overlay", its + "}");
        default:
            return commands::make("add_from_sketch", on + R"(,"from":")" + sketches[0] + "\"}");
        }
    });
    return walk;
}

} // namespace walks
