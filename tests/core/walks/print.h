// The changes of the module print in the random walk: after step 440, the filament of slot 2 chosen, a block set to print, put
// on that slot, printed twice, laid on its bottom, a printer chosen, the block packed and moved on its plate, each once in the
// place of a change of a type the walk has made already.
#pragma once

#include "core/eval/plan.h"
#include "core/json.h"

#include "walk.h"

#include <memory>
#include <optional>
#include <string>

namespace walks {

/** A body that is a block of its own, such as set_slot takes; empty when there is none. */
inline std::string block_body(const core::Model &model) {
    for (const auto &body : eval::plan_of(model).bodies) {
        if (!body.merged_into.empty())
            continue;
        for (const auto &part : model.parts)
            for (const auto &feature : part->features)
                if (feature->id == body.id && feature->type == "extrude" && !feature->params.contains("sketch"))
                    return body.id;
    }
    return {};
}

inline Walk print() {
    Walk walk{.module = "print", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto done = std::make_shared<int>(0);
    walk.waiting.emplace_back([done](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*done == 8 || step.number <= 440 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        if (*done == 0) {
            *done += 1;
            return commands::make("set_filament", R"({"slot":2,"material":"PETG","colour":"#1F6FD6"})");
        }
        const auto body = block_body(step.model);
        if (body.empty())
            return std::nullopt;
        *done += 1;
        switch (*done) {
        case 2: // first, as the walk may have set the body to be cut, which has no slot
            return commands::make("set_process", R"({"bodies":[")" + body + R"("],"process":"print"})");
        case 3:
            return commands::make("set_slot", R"({"body":")" + body + R"(","slot":2})");
        case 4:
            return commands::make("set_quantity", R"({"body":")" + body + R"(","quantity":2})");
        case 5:
            return commands::make("set_orientation", R"({"body":")" + body + R"(","down":[0,0,-1]})");
        case 6: // move_on_plate needs a bed
            return commands::make("set_printer", R"({"printer":{"id":"prusa-mk4","name":"Prusa MK4","values":{},"buildVolume":{"x":250,"y":210,"z":220},"slots":1}})");
        case 7:
            return commands::make("set_plates", R"({"packing":{"fingerprint":"0","leftOff":[],"plates":[{"material":"PETG","edge":5,"bodies":[{"body":")" +
                                                    body + R"(","copy":1,"x":5,"y":5,"width":20,"depth":20,"turned":false,"at":[1,0,0,0,1,0,0,0,1,5,5,0]}]}]}})");
        default:
            return commands::make("move_on_plate", R"({"body":")" + body + R"(","copy":1,"x":40,"y":30})");
        }
    });
    return walk;
}

} // namespace walks
