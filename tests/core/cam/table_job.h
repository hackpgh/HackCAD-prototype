// The router table top on a machine, for the tests of operations and of their paths.
#pragma once

#include "../drawing_parts.h"
#include "bit_work.h"

#include <string>
#include <utility>

namespace cam_work {

/** The router table with engraved words, before it has a job. */
struct RouterTable : Mill {
    RouterTable() {
        for (const auto &one : drawings::router_table())
            params_fixtures::run(*this, one);
        params_fixtures::run(*this, commands::make("add_artwork", R"({"source":"text","words":"HACK","height":12,"depth":1,"y":-150,"raise":false,)"
                                                                 R"("face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}})"));
    }
    std::string order(std::size_t setup = 0) const {
        std::string result;
        for (const auto &one : job().setups.at(setup).operations)
            result += one.type + "; ";
        return result;
    }
    json::Value paths(std::size_t setup = 0) const {
        return cam_work::list(cam_work::list(read("toolpaths", {json::Object{}}), "jobs").at(0), "setups").at(setup);
    }
    std::string id_of(const std::string &type, std::size_t setup = 0) const {
        for (const auto &one : job().setups.at(setup).operations)
            if (one.type == type)
                return one.id;
        return {};
    }
};

inline json::Object from_model() { return {{"fromModel", {true}}}; }

} // namespace cam_work
