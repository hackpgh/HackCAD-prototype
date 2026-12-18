// A part to preview steps on, and the previews as a shell takes them (R-FEAT-008).
#pragma once

#include "hackcad/hc_api.h"

#include "core/json.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"

namespace preview_work {

/** The square that every step stands on: a sketch on the top of the block, 10 by 5. */
inline const char *const SQUARE = "line-1+line-2+line-3+line-4";

/** An extrude of the square of `sketch-1` onto the block, or `operation` such as `cut`, into it when `reverse`. */
inline std::string join(double distance, const std::string &operation = "join", bool reverse = false) {
    return commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":[")" + std::string(SQUARE) +
                                             R"("],"distance":)" + std::to_string(distance) + R"(,"operation":")" + operation +
                                             R"(","body":"extrude-1","reverse":)" + (reverse ? "true" : "false") + "}");
}

/** A block `extrude-1`, a sketch on its top, and joins of its square until the part has `steps` steps, rebuilt. */
inline hc_context *tower_of(int steps) {
    hc_context *context = hc_create();
    EXPECT_EQ(hc_execute(context, commands::part("Box").c_str(), nullptr), HC_OK) << hc_last_error();
    EXPECT_EQ(hc_execute(context, commands::extrude("part-1", 40, 20, 10).c_str(), nullptr), HC_OK) << hc_last_error();
    // The sketch names a face of the block, which waits for the rebuild only 100 ms and is then refused as busy (A-API-1
    // K5): under Node that was too short (#247).
    EXPECT_EQ(hc_wait_rebuild(context, 60000), HC_OK) << hc_last_error();
    const std::string top = R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";
    EXPECT_EQ(hc_execute(context,
                         commands::make("add_sketch", R"({"part":"part-1","attachment":{"face":)" + top +
                                                          R"(},"entities":[{"id":"line-1","kind":"line","start":[0,0],"end":[10,0]},)"
                                                          R"({"id":"line-2","kind":"line","start":[10,0],"end":[10,5]},)"
                                                          R"({"id":"line-3","kind":"line","start":[10,5],"end":[0,5]},)"
                                                          R"({"id":"line-4","kind":"line","start":[0,5],"end":[0,0]}],"constraints":[]})")
                             .c_str(),
                         nullptr),
              HC_OK)
        << hc_last_error();
    for (int i = 1; i < steps; ++i)
        EXPECT_EQ(hc_execute(context, join(1.0 + i).c_str(), nullptr), HC_OK) << hc_last_error();
    EXPECT_EQ(hc_wait_rebuild(context, 60000), HC_OK) << hc_last_error();
    const char *events = nullptr;
    EXPECT_EQ(hc_poll_events(context, &events), HC_OK);
    return context;
}

/** The numbers of the previews that the events since the last call say are ready. */
inline std::vector<std::uint64_t> ready(hc_context *context) {
    const char *text = nullptr;
    EXPECT_EQ(hc_poll_events(context, &text), HC_OK) << hc_last_error();
    std::vector<std::uint64_t> numbers;
    if (const auto events = json::parse(text ? text : "[]"))
        if (const auto *all = events->as<json::Array>())
            for (const auto &event : *all)
                if (*event.member("type")->as<std::string>() == "preview_ready")
                    numbers.push_back(static_cast<std::uint64_t>(*event.member("number")->as<double>()));
    return numbers;
}

/** The size of a box around a mesh in x, y and z; zeros for none. */
using Size = std::array<double, 3>;

/** Asks for the preview of a command and takes it when it is ready, as `preview` in hc_schema.json; nothing after 30 s. */
inline std::optional<json::Value> preview_of(hc_context *context, const std::string &command, Size *size = nullptr) {
    std::uint64_t number = 0;
    EXPECT_EQ(hc_request_preview(context, command.c_str(), &number), HC_OK) << hc_last_error();
    for (int wait = 0; wait < 3000; ++wait) {
        for (const auto one : ready(context))
            if (one == number) {
                const char *result = nullptr;
                const hc_mesh *mesh = nullptr;
                EXPECT_EQ(hc_take_preview(context, &result, &mesh), HC_OK) << hc_last_error();
                if (size) {
                    *size = {};
                    for (std::size_t axis = 0; mesh && mesh->point_count > 0 && axis < 3; ++axis) {
                        double low = mesh->positions[axis], high = low;
                        for (std::size_t i = 0; i < mesh->point_count; ++i) {
                            low = std::min(low, double{mesh->positions[3 * i + axis]});
                            high = std::max(high, double{mesh->positions[3 * i + axis]});
                        }
                        (*size)[axis] = high - low;
                    }
                }
                hc_free_mesh(mesh);
                return json::parse(result ? result : "");
            }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return {};
}

} // namespace preview_work
