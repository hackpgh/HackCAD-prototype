// What the tests of the proto boards share: a project with a board, commands on it and its views (R-ELEC-003 to R-ELEC-007).
#pragma once

#include "core/electronics/boards.h"
#include "core/electronics/holes.h"
#include "core/electronics/layout.h"
#include "core/electronics/netlist.h"
#include "core/files.h"
#include "core/json.h"
#include "core/model.h"
#include "core/schema.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "library/insert_work.h"
#include "night_light.h"

namespace proto_work {

using commands::make;
using core::electronics::Holes;
using core::electronics::Layout;
using json::Value;

inline double number(const Value &value, const char *name) { return *value.member(name)->as<double>(); }
inline std::string text(const Value &value, const char *name) { return *value.member(name)->as<std::string>(); }
inline json::Array list(const Value &value, const char *name) {
    const auto *found = value.member(name);
    return found ? *found->as<json::Array>() : json::Array{};
}

inline Layout board(const std::string &type, int columns = 0, int rows = 0) {
    Layout layout;
    layout.type = type;
    const auto fixed = core::electronics::fixed_size(type);
    layout.columns = fixed ? fixed->first : columns;
    layout.rows = fixed ? fixed->second : rows;
    return layout;
}

// A project whose layouts are proto boards; `view` answers for the first one unless told otherwise.
struct Proto : insert_work::Work {
    std::string add(const std::string &type, const std::string &more = "") {
        return run(make("add_layout", R"({"type":")" + type + "\"" + (more.empty() ? "" : "," + more) + "}"));
    }
    std::string place(const std::string &what, const std::string &more) {
        const bool listed = model().netlist && core::electronics::part_named(*model().netlist, what);
        return run(make("place_in_holes", R"({"layout":"layout-1",")" + std::string(listed ? "part" : "library") + R"(":")" + what + "\"," + more + "}"));
    }
    void put(const std::string &what, const std::string &more) { EXPECT_EQ(place(what, more), "ok") << what << " " << more; }
    void circuit() {
        for (const auto &command : night_light::circuit())
            good(command);
    }
    const Layout &layout(std::size_t at = 0) const { return *model().layouts.at(at); }
    std::string file() const { return json::write(core::to_json(model())); }

    static Value answer(const core::Model &model, const std::string &name, const std::string &more = "") {
        const auto args = *json::parse(R"({"layout":"layout-1")" + (more.empty() ? "" : "," + more) + "}");
        for (const auto &one : core::electronics::proto_apart_views())
            if (one.name == name) {
                EXPECT_EQ(schema::check(args, *schema::definition("query:" + name)).value_or(""), "") << more;
                auto result = one.read(model, args, {});
                EXPECT_EQ(schema::check(result, *schema::definition("view:" + name)).value_or(""), "") << json::write(result).substr(0, 2000);
                return result;
            }
        throw std::runtime_error("no view " + name);
    }
    Value view(const std::string &name, const std::string &more = "") const { return answer(model(), name, more); }

    // The model with something else on the first board.
    template <typename Change> core::Model with(Change change) const {
        auto changed = model();
        auto layout = *changed.layouts.front();
        change(layout);
        changed.layouts.front() = std::make_shared<const Layout>(std::move(layout));
        return changed;
    }
};

inline std::set<std::string> names(const Value &joined) {
    std::set<std::string> result;
    for (const auto &hole : list(joined, "holes"))
        result.insert(*hole.as<std::string>());
    return result;
}

inline std::size_t count(const Value &preview, const std::string &reason) {
    return std::size_t(std::ranges::count_if(list(preview, "legs"), [&](const Value &leg) { return text(leg, "reason") == reason; }));
}

inline bool starts(const std::string &text, const std::string &with) { return text.starts_with(with); }

} // namespace proto_work
