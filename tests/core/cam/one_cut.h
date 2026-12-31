// A part with one operation that has its bit, for the tests of the paths of operations.
#pragma once

#include "bit_work.h"

#include <cstddef>
#include <functional>
#include <string>
#include <utility>

namespace cam_work {

/** A bit in mm that cuts at its middle and knows its feed in softwood. */
inline cam::Bit flat(double diameter, double reach = 25) {
    auto result = feeder();
    result.diameter = result.shank = diameter;
    result.cutting_length = result.reach = reach;
    result.centre_cutting = true;
    return result;
}

inline json::Object with_bit(const std::string &operation, const cam::Bit &bit, json::Object settings) {
    return {{"operation", text(operation)}, {"tool", text("feeder")}, {"bit", cam::library_json(bit)}, {"settings", {std::move(settings)}}};
}

inline json::Object cutting(json::Object more = {}) {
    more.merge(json::Object{{"feed", num(1200)}, {"plungeFeed", num(300)}, {"depthPerPass", num(3)}});
    return more;
}

inline json::Value tabs(double count, double width, double height) { return {json::Object{{"count", num(count)}, {"width", num(width)}, {"height", num(height)}}}; }

/** A sheet, or a disc of it, with one operation. */
struct OneCut : Mill {
    std::string operation;

    std::string start(const std::string &body, const std::string &type, json::Value geometry, const cam::Bit &bit, json::Object settings = cutting()) {
        EXPECT_EQ(add_job(body), "");
        good("add_operation", {{"setup", text("setup-1")}, {"type", text(type)}, {"geometry", {json::Array{std::move(geometry)}}}});
        operation = job().setups[0].operations.back().id;
        return refused("change_operation", with_bit(operation, bit, std::move(settings)));
    }
    json::Value path() const {
        const auto read_now = read("toolpaths", {json::Object{}});
        return cam_work::list(cam_work::list(cam_work::list(read_now, "jobs").at(0), "setups").at(0), "operations").at(0);
    }
    std::string set(const char *name, json::Value value) { return refused("change_operation", {{"operation", text(operation)}, {"settings", {json::Object{{name, std::move(value)}}}}}); }
};

/** The points of the lines that cut in an operation of the view. */
inline void each_point(const json::Value &operation, const std::function<void(double, double, double)> &see) {
    for (const auto &line : list(operation, "cuts")) {
        const auto &numbers = *line.as<json::Array>();
        for (std::size_t i = 0; i + 2 < numbers.size(); i += 3)
            see(*numbers[i].as<double>(), *numbers[i + 1].as<double>(), *numbers[i + 2].as<double>());
    }
}

} // namespace cam_work
