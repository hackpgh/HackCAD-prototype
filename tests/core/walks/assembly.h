// The changes of the module assembly in the random walk: the rail of the module joints made too short, made to fit again, and an order
// for the parts, in turn, after the joints are made and before the other modules use the last steps. Before them
// a part placed three times and joined in every way, and placed twice, grouped, taken apart and out again, one place left.
#pragma once

#include "core/assembly/mate.h"
#include "core/assembly/placing.h"
#include "core/assembly/motion_link.h"
#include "core/json.h"
#include "core/library/part.h"

#include "belts.h"
#include "interfaces.h"
#include "lifts.h"
#include "studies.h"
#include "walk.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string>

namespace walks {

inline Walk assembly() {
    Walk walk{.module = "assembly", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.scheduled.emplace_back([](const Step &step) -> std::optional<std::string> {
        static constexpr std::array<std::size_t, 3> STEPS = {474, 475, 476};
        const auto at = std::find(STEPS.begin(), STEPS.end(), step.number);
        if (at == STEPS.end())
            return std::nullopt;
        const auto found = std::ranges::find_if(step.model.parts, [](const auto &one) { return one->name == "Joined"; });
        if (found == step.model.parts.end())
            return std::nullopt;
        std::string rail, joint;
        for (const auto &feature : (*found)->features) {
            if (feature->type == "extrude" && rail.empty())
                rail = feature->id;
            if (feature->type == "joint")
                joint = feature->id;
        }
        switch (at - STEPS.begin()) {
        case 0:
            return commands::make("edit_extrude", R"({"feature":")" + rail + R"(","width":38})");
        case 1:
            return commands::make("fix_fit", R"({"joint":")" + joint + R"("})");
        default:
            return commands::make("set_build_order", R"({"bodies":[")" + rail + R"("]})");
        }
    });
    walk.scheduled.emplace_back([](const Step &step) -> std::optional<std::string> {
        static constexpr std::size_t FIRST = 172;
        if (step.number < FIRST || step.number > FIRST + 14 || step.number % 2 != 0 || step.model.parts.empty())
            return std::nullopt;
        const auto id = [&](std::size_t back) {
            const auto &all = step.model.instances;
            return all.size() > back ? "\"" + all[all.size() - 1 - back]->id + "\"" : std::string(R"("inst-0")");
        };
        switch ((step.number - FIRST) / 2) {
        case 0:
        case 1:
            return commands::make("insert_instance", R"({"part":")" + step.model.parts.back()->id + R"(","at":[1,0,0,0,1,0,0,0,1,300,0,0]})");
        case 2:
            return commands::make("create_assembly", R"({"name":"Group","instances":[)" + id(0) + "," + id(1) + "]}");
        case 3:
            return commands::make("set_instance", R"({"instance":)" + id(0) + R"(,"name":"Gantry"})");
        case 4:
            return commands::make("move_instances", R"({"instances":[)" + id(0) + R"(],"by":[0,1,0,-1,0,0,0,0,1,0,50,0]})");
        case 5:
            return commands::make("regroup_instances", R"({"instances":[)" + id(1) + R"(],"from":)" + id(0) + "}");
        case 6:
            return commands::make("dissolve_assembly", R"({"instance":)" + id(0) + "}");
        default:
            return commands::make("delete_instances", R"({"instances":[)" + id(0) + "]}");
        }
    });
    walk.scheduled.emplace_back([](const Step &step) -> std::optional<std::string> {
        static constexpr std::size_t FIRST = 132;
        if (step.number < FIRST || step.number > FIRST + 16 || step.number % 2 != 0 || step.model.parts.empty())
            return std::nullopt;
        const auto quoted = [](const std::string &id) { return "\"" + id + "\""; };
        const auto id = [&](std::size_t place) {
            const auto &all = step.model.instances;
            return quoted(all.size() > place ? all[place]->id : "inst-0");
        };
        const auto joint = quoted(step.model.mates.empty() ? "mate-0" : step.model.mates.front()->id);
        switch ((step.number - FIRST) / 2) {
        case 0:
        case 1:
        case 2:
            return commands::make("insert_instance", R"({"part":")" + step.model.parts.front()->id + R"("})");
        case 3:
            return commands::make("add_mate", R"({"type":"fastened","still":{"place":)" + id(0) + R"(},"moving":{"place":)" + id(1) + "}}");
        case 4:
            return commands::make("edit_mate", R"({"mate":)" + joint + R"(,"align":true})");
        case 5:
            return commands::make("repeat_mate", R"({"mate":)" + joint + R"(,"instances":[)" + id(2) + "]}");
        case 6:
            return commands::make("delete_mates", R"({"mates":[)" + joint + "," + quoted(step.model.mates.empty() ? "mate-0" : step.model.mates.back()->id) + "]}");
        case 7:
            return commands::make("add_automatic_mates", R"({"pairs":[{"still":)" + id(0) + R"(,"moving":)" + id(1) + "}]}");
        default:
            return commands::make("settle_mates", "{}");
        }
    });
    walk.scheduled.emplace_back([](const Step &step) -> std::optional<std::string> {
        if ((step.number != 152 && step.number != 154) || step.model.instances.size() < 3)
            return std::nullopt;
        const auto &all = step.model.instances;
        if (step.number == 154)
            return commands::make("delete_instances", R"({"instances":[")" + all[0]->id + R"(",")" + all[1]->id + R"(",")" + all[2]->id + "\"]}");
        return commands::make("accept_offer", R"({"instance":")" + all[2]->id + R"(","at":[1,0,0,0,1,0,0,0,1,0,400,0],"still":{"place":")" + all[0]->id + "\"}}");
    });
    walk.scheduled.emplace_back([](const Step &step) -> std::optional<std::string> { // while the three instances from above are there
        if ((step.number != 149 && step.number != 151 && step.number != 153) || step.model.instances.size() < 3)
            return std::nullopt;
        if (step.number == 149)
            return commands::make("add_placing", R"({"kind":"lock","ends":[{"place":")" + step.model.instances[2]->id + "\"}]}");
        const auto id = "\"" + (step.model.placings.empty() ? "placing-0" : step.model.placings.back()->id) + "\"";
        return step.number == 151 ? commands::make("edit_placing", R"({"placing":)" + id + R"(,"off":true})")
                                  : commands::make("delete_placings", R"({"placings":[)" + id + "]}");
    });
    walk.scheduled.emplace_back([](const Step &step) -> std::optional<std::string> {
        static constexpr std::size_t FIRST = 240;
        if (step.number < FIRST || step.number > FIRST + 12 || step.model.parts.empty())
            return std::nullopt;
        const auto quoted = [](const std::string &id) { return "\"" + id + "\""; };
        const auto last = [&](const auto &all, std::size_t back, const char *none) { return quoted(all.size() > back ? all[all.size() - 1 - back]->id : none); };
        const auto place = [&](std::size_t back) { return last(step.model.instances, back, "inst-0"); };
        const auto joint = [&](std::size_t back) { return last(step.model.mates, back, "mate-0"); };
        const auto link = last(step.model.links, 0, "link-0"), drive = last(step.model.drives, 0, "drive-0");
        const auto block = [&](const std::string &of) { // the last extrusion of a part
            std::string id;
            for (const auto &part : step.model.parts)
                for (const auto &feature : part->features)
                    if (part->id == of && feature->type == "extrude")
                        id = feature->id;
            return id;
        };
        const auto newest = std::find_if(step.model.parts.rbegin(), step.model.parts.rend(), [&](const auto &one) { return !block(one->id).empty(); });
        const auto edge = [&](std::size_t back) {
            const auto of = step.model.instances.size() > back ? block(step.model.instances[step.model.instances.size() - 1 - back]->source) : "";
            return R"({"place":)" + place(back) + R"(,"on":"edge","name":{"feature":")" + of + R"(","path":")" + of + "/line-1/side+" + of + R"(/line-2/side"}})";
        };
        const auto joined = [&](const std::string &type, std::size_t moving) {
            return commands::make("add_mate", R"({"type":)" + quoted(type) + R"(,"still":)" + edge(2) + R"(,"moving":)" + edge(moving) + "}");
        };
        switch (step.number - FIRST) {
        case 0:
            return commands::make("add_extrude", R"({"part":")" + step.model.parts.back()->id + R"(","width":30,"depth":30,"distance":10})");
        case 1:
        case 2:
        case 3:
            return commands::make("insert_instance", R"({"part":")" + (newest == step.model.parts.rend() ? "part-0" : (*newest)->id) + R"("})");
        case 4:
            return joined("revolute", 1);
        case 5:
            return joined("slider", 0);
        case 6:
            return commands::make("add_link", R"({"kind":"belt","drivers":[)" + joint(1) + R"(],"driven":)" + joint(0) + "}");
        case 7:
            return commands::make("edit_link", R"({"link":)" + link + R"(,"reverse":true})");
        case 8:
            return commands::make("add_drive", R"({"mate":)" + joint(1) + "}");
        case 9:
            return commands::make("edit_drive", R"({"drive":)" + drive + R"(,"speed":12.5})");
        case 10:
            return commands::make("drive_joint", R"({"mate":)" + joint(1) + R"(,"value":400})");
        case 11:
            return commands::make("delete_drives", R"({"drives":[)" + drive + "]}");
        default:
            return commands::make("delete_links", R"({"links":[)" + link + "]}");
        }
    });
    walk.scheduled.emplace_back([](const Step &step) -> std::optional<std::string> { // a pair of gears with its motor, on a block of its own
        static constexpr std::size_t FIRST = 64;
        if (step.number < FIRST || step.number > FIRST + 8)
            return std::nullopt;
        const auto last = [&](const auto &all, std::size_t back, const char *none) {
            return "\"" + (all.size() > back ? all[all.size() - 1 - back]->id : std::string(none)) + "\"";
        };
        const auto link = last(step.model.links, 0, "link-0");
        const auto place = [&](std::size_t back) { return last(step.model.instances, back, "inst-0"); };
        switch (step.number - FIRST) {
        case 0:
            return commands::part("Carrier");
        case 1:
            return commands::make("add_extrude", R"({"part":)" + last(step.model.parts, 0, "part-0") + R"(,"width":60,"depth":60,"distance":3})");
        case 2:
            return commands::make("insert_instance", R"({"part":)" + last(step.model.parts, 0, "part-0") + "}");
        case 3: {
            const std::string block = step.model.parts.empty() || step.model.parts.back()->features.empty() ? "extrude-0" : step.model.parts.back()->features.back()->id;
            return commands::make("add_gear_pair", R"({"host":{"place":)" + place(0) + R"(,"on":"face","name":{"feature":")" + block + R"(","path":")" + block +
                                                       R"(/region(line-1,line-2,line-3,line-4)/end"}},"ratio":2.5})");
        }
        case 4:
            return commands::make("edit_gear_pair", R"({"link":)" + link + R"(,"module":0.8})");
        case 5:
            return commands::make("move_gear", R"({"link":)" + link + R"(,"direction":180})");
        case 6:
            return commands::make("drive_gear", R"({"mate":)" + last(step.model.mates, 1, "mate-0") + R"(,"motor":{"file":)" +
                                                    json::write(json::Value{library::find_part(library::builtin_library(), "gear-motor-n20")->text}) + "}}");
        case 7:
            return commands::make("delete_links", R"({"links":[)" + link + "]}");
        default:
            return commands::make("delete_instances", R"({"instances":[)" + place(0) + "," + place(1) + "," + place(2) + "," + place(3) + "]}");
        }
    });
    walk.scheduled.emplace_back(belts);
    walk.scheduled.emplace_back(interfaces);
    walk.scheduled.emplace_back(lifts);
    walk.scheduled.emplace_back(studies);
    return walk;
}

} // namespace walks
