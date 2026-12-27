// The changes of the module joints in the random walk: a rail and a post that meet, in a part of their own, a tenon between them, and the
// tenon made longer, in turn, near the end, where they change no step that another module counts on.
#pragma once

#include "walk.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string>

namespace walks {

inline Walk joints() {
    Walk walk{.module = "joints", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.scheduled.emplace_back([](const Step &step) -> std::optional<std::string> {
        static constexpr std::array<std::size_t, 6> STEPS = {463, 465, 467, 468, 470, 471};
        const auto at = std::find(STEPS.begin(), STEPS.end(), step.number);
        if (at == STEPS.end())
            return std::nullopt;
        if (at == STEPS.begin())
            return commands::make("create_part", R"({"name":"Joined"})");
        const auto found = std::ranges::find_if(step.model.parts, [](const auto &one) { return one->name == "Joined"; });
        if (found == step.model.parts.end())
            return std::nullopt;
        const auto &part = **found;
        const auto newest = [&](const char *type) {
            std::string id;
            for (const auto &feature : part.features)
                if (feature->type == type)
                    id = feature->id;
            return id;
        };
        const auto in = R"({"part":")" + part.id + R"(",)";
        switch (at - STEPS.begin()) {
        case 1:
            return commands::make("add_extrude", in + R"("width":40,"depth":20,"distance":10})");
        case 2:
            return commands::make("add_sketch", in + R"("attachment":{"plane":"top","offset":-40},"entities":[)"
                                                     R"({"id":"line-1","kind":"line","start":[40,0],"end":[80,0]},)"
                                                     R"({"id":"line-2","kind":"line","start":[80,0],"end":[80,20]},)"
                                                     R"({"id":"line-3","kind":"line","start":[80,20],"end":[40,20]},)"
                                                     R"({"id":"line-4","kind":"line","start":[40,20],"end":[40,0]}],"constraints":[]})");
        case 3:
            return commands::make("add_extrude", in + R"("sketch":")" + newest("sketch") +
                                                     R"(","regions":["line-1+line-2+line-3+line-4"],"distance":80,"operation":"new_body"})");
        case 4:
            return commands::make("add_joint", R"({"kind":"tenon","first":")" + part.features.back()->id + R"(","second":")" + part.features.front()->id +
                                                   R"(","shoulder":4,"length":15})");
        default:
            return commands::make("edit_joint", R"({"feature":")" + newest("joint") + R"(","length":20})");
        }
    });
    return walk;
}

} // namespace walks
