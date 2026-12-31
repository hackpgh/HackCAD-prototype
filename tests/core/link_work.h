// Shafts, a table and a carriage on a frame, with joints to link, for the tests of links and motors.
#pragma once

#include "core/assembly/link_views.h"
#include "core/assembly/motion_link.h"
#include "core/assembly/motion_links.h"

#include "mate_work.h"

#include <cstdio>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

namespace link_work {

using assembly_work::number_of;
using assembly_work::text_of;
using mate_work::in_quotes;
using mate_work::shifted;

inline std::string number(double value) {
    char text[64];
    std::snprintf(text, sizeof text, "%.17g", value);
    return text;
}

struct Machine : mate_work::Bench {
    std::string frame;
    int made = 0;
    Machine() { frame = place(box("Frame", 1000, 1000, 20)); }
    /** On with a model that a test changed by hand. */
    explicit Machine(core::Model model) : Bench(std::move(model)) {}

    /** A wheel that turns about a line along z through a corner of a post at (x, y); the joint. */
    std::string wheel(double x, double y, const std::string &more = {}) {
        const auto post = place(box("Post " + std::to_string(++made), 10, 10, 40), shifted(x, y, 20));
        join("fastened", whole(frame), whole(post));
        const auto shaft = place(box("Wheel " + std::to_string(made), 20, 20, 5), shifted(x, y, 60));
        return join("revolute", edge(post, "line-1", "line-4"), edge(shaft, "line-1", "line-4"), more);
    }
    /** A carriage that slides along x on the edge of the frame; the joint. */
    std::string slide(const std::string &more = {}) {
        const auto carriage = place(box("Carriage " + std::to_string(++made), 40, 40, 10), shifted(0, 0, 20));
        return join("slider", edge(frame, "end", "line-1"), edge(carriage, "start", "line-1"), more);
    }
    static std::string limits(const std::string &freedom, double lowest, double highest) {
        return R"(,"limits":{")" + freedom + R"(":{"lowest":)" + number(lowest) + R"(,"highest":)" + number(highest) + "}}";
    }

    static std::string wish(const std::string &kind, const std::string &drivers, const std::string &driven, const std::string &more = {}) {
        std::string ids;
        for (std::size_t from = 0; from < drivers.size();) {
            const auto end = std::min(drivers.find(' ', from), drivers.size());
            ids += (ids.empty() ? "" : ",") + in_quotes(drivers.substr(from, end - from));
            from = end + 1;
        }
        return R"({"kind":)" + in_quotes(kind) + R"(,"drivers":[)" + ids + R"(],"driven":)" + in_quotes(driven) + more + "}";
    }
    /** `drivers` with a space between them; the ID of the link. */
    std::string link(const std::string &kind, const std::string &drivers, const std::string &driven, const std::string &more = {}) {
        act("add_link", wish(kind, drivers, driven, more));
        return model().links.back()->id;
    }
    void bring(const std::string &joint, double value) { act("drive_joint", R"({"mate":)" + in_quotes(joint) + R"(,"value":)" + number(value) + "}"); }
    double value(const std::string &joint, std::size_t freedom = 0) const { return mate(joint).values[freedom]; }

    json::Value link_shown(const std::string &id) const {
        const auto all = look("links");
        for (const auto &one : *all.member("links")->as<json::Array>())
            if (text_of(one, "id") == id)
                return one;
        throw std::runtime_error("no link " + id);
    }
    /** What the panel reads while a link is made. */
    json::Value tried(const std::string &type, const std::string &args) const { return look("link_preview", R"({"type":)" + in_quotes(type) + R"(,"args":)" + args + "}"); }
    /** What a running motor reads. */
    json::Value step(const std::string &joint, double value, const std::string &more = {}) const {
        return apart("drive_preview", R"({"mate":)" + in_quotes(joint) + R"(,"value":)" + number(value) + more + "}");
    }
    /** What the last command told the member. */
    std::string told() {
        std::string all;
        for (const auto &event : document().events())
            if (const auto *notices = event.member("notices"))
                for (const auto &one : *notices->as<json::Array>())
                    all += *one.as<std::string>();
        clear_events();
        return all;
    }
};

} // namespace link_work
