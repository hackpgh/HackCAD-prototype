// The changes of the modules artwork and inlay in the random walk: words on a block of their own, other words, and an inlay from
// a drawing beside them, between the steps that other modules take.
#pragma once

#include "walk.h"

#include <cstddef>
#include <optional>
#include <string>

namespace walks {

/** The part that the changes of this file decorate: their own, so that no other change finds its shape altered. */
inline constexpr const char *DECORATED = "Decorated";

/** The step `add` of the walk makes a feature with `made` on the block of the part above, and the next one changes it with `change`. */
inline Change added_and_changed(std::size_t add, std::string type, std::string made, std::string change) {
    return [=](const Step &step) -> std::optional<std::string> {
        if (step.number != add && step.number != add + 1)
            return std::nullopt;
        for (const auto &part : step.model.parts)
            if (part->name == DECORATED) {
                const auto &block = part->features.front()->id, &last = part->features.back()->id;
                if (step.number == add)
                    return commands::make("add_" + type, R"({"face":{"feature":")" + block + R"(","path":")" + block +
                                                             R"(/region(line-1,line-2,line-3,line-4)/end"},)" + made + "}");
                return commands::make("edit_" + type, R"({"feature":")" + last + "\"," + change + "}");
            }
        return std::nullopt;
    };
}

/** The part above and its block, at the steps `first` and the one after it; it goes again five steps later, so that chance finds what it did before. */
inline Change block_of_its_own(std::size_t first) {
    return [=](const Step &step) -> std::optional<std::string> {
        if (step.number == first)
            return commands::make("create_part", R"({"name":")" + std::string(DECORATED) + "\"}");
        if (step.number == first + 1)
            return commands::make("add_extrude", R"({"part":")" + step.model.parts.back()->id + R"(","width":200,"depth":200,"distance":20})");
        if (step.number == first + 6)
            for (const auto &part : step.model.parts)
                if (part->name == DECORATED)
                    return commands::make("delete_part", R"({"part":")" + part->id + "\"}");
        return std::nullopt;
    };
}

inline Walk artwork() {
    Walk walk{.module = "artwork", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.scheduled.emplace_back(block_of_its_own(28));
    walk.scheduled.emplace_back(added_and_changed(30, "artwork", R"("source":"text","words":"NORTH","height":10,"depth":0.5)", R"("words":"SOUTH","angle":90)"));
    return walk;
}

inline Walk inlay() {
    Walk walk{.module = "inlay", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.scheduled.emplace_back(added_and_changed(
        32, "inlay",
        R"("source":"drawing","file":"square.svg","width":15,"y":50,"depth":2,)"
        R"("drawing":"{\"drawing\":1,\"filled\":[],\"loops\":[[[0,0,10,0],[10,0,10,10],[10,10,0,10],[0,10,0,0]]],\"open\":[]}",)"
        R"("stock":{"id":"maple-1-8","name":"Maple 1/8 in","values":{"thickness":3.175,"width":152.4,"length":609.6},"material":"Maple"})",
        R"("fit":"tight","width":20)"));
    return walk;
}

} // namespace walks
