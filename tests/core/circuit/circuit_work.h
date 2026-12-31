// A project with electronic parts of the built-in library in its model, for the tests of the wiring list and the pin map.
#pragma once

#include "core/electronics/boards.h"
#include "core/electronics/module.h"
#include "core/json.h"
#include "core/schema.h"

#include "../library/library_work.h"
#include "../mate_work.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

namespace circuit_work {

using assembly_work::number_of;
using assembly_work::text_of;
using json::Array;
using json::Value;
using mate_work::in_quotes;

/** A list in the answer of a view. */
inline Array list_of(const Value &answer, const std::string &name) { return *answer.member(name)->as<Array>(); }

struct Circuit : mate_work::Bench {
    /** Inserts a library part with its origin at a place; `more` as `insert_part` takes it, such as `"into":"part-1"`. */
    void insert(const std::string &id, double x = 0, double y = 0, double z = 0, const std::string &more = {}) {
        act("insert_part", R"({"file":)" + json::write(Value{library_work::builtin(id).text}) + R"(,"at":[1,0,0,0,1,0,0,0,1,)" + std::to_string(x) + "," +
                               std::to_string(y) + "," + std::to_string(z) + "]" + more + "}");
    }
    void wire(const std::string &from, const std::string &to) { act("connect_wire", ends(from, to)); }
    void assign(const std::string &pin, const std::string &to) { act("assign_pin", assigning(pin, to)); }
    static std::string ends(const std::string &from, const std::string &to, const std::string &more = {}) {
        return R"({"from":)" + in_quotes(from) + R"(,"to":)" + in_quotes(to) + more + "}";
    }
    static std::string assigning(const std::string &pin, const std::string &to) { return R"({"pin":)" + in_quotes(pin) + R"(,"to":)" + in_quotes(to) + "}"; }
    static std::string preset(const std::string &id, const std::string &controller = "U1") {
        return R"({"preset":)" + in_quotes(id) + R"(,"controller":)" + in_quotes(controller) + "}";
    }

    /** What a command says beside its change. */
    std::vector<std::string> notices(const std::string &type, const std::string &args) const {
        for (const auto &command : core::electronics::commands())
            if (command.name == type) {
                const auto done = command.apply(model(), *json::parse(args));
                if (const auto *refused = std::get_if<core::Refusal>(&done))
                    throw std::runtime_error(refused->reason);
                return std::get<core::Applied>(done).notices;
            }
        throw std::runtime_error("no command " + type);
    }

    /** A view of the circuit, checked against its schema. */
    Value read(const std::string &view, const std::string &args = "{}") const {
        for (const auto &one : core::electronics::views())
            if (one.name == view) {
                const auto result = one.read(*this, *json::parse(args));
                EXPECT_EQ(schema::check(result, *schema::definition("view:" + view)).value_or(""), "") << json::write(result);
                return result;
            }
        throw std::runtime_error("no view " + view);
    }
    Array rows() const { return list_of(read("wiring_list"), "rows"); }

    const core::electronics::Netlist &netlist() const {
        m_shown = model();
        return *m_shown.netlist;
    }
    /** The other pins on the net of a pin, by name, with spaces between them. */
    std::string with(const std::string &pin) const {
        const auto *net = core::electronics::net_of(netlist(), pin);
        std::vector<std::string> pins;
        if (net)
            std::ranges::copy_if(net->pins, std::back_inserter(pins), [&](const std::string &one) { return one != pin; });
        std::ranges::sort(pins);
        std::string all;
        for (const auto &one : pins)
            all += (all.empty() ? "" : " ") + one;
        return all;
    }

private:
    mutable core::Model m_shown;
};

} // namespace circuit_work
