// The project netlist (R-ELEC-001): one per project, made by the first layout or part; parts numbered by prefix; nets counted, grown,
// merged and refused; every change one undoable command. Netlists in files are untrusted: what breaks a rule is refused whole.
#include "core/electronics/module.h"
#include "core/electronics/netlist.h"
#include "core/files.h"
#include "core/json.h"
#include "core/model.h"

#include <cstddef>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "night_light.h"

namespace {

using commands::make;
using commands::Work;
using core::electronics::Netlist;

const Netlist &netlist(const Work &work) { return *work.model().netlist; }

std::vector<std::size_t> pin_counts(const Netlist &netlist) {
    std::vector<std::size_t> counts;
    for (const auto &net : netlist.nets)
        counts.push_back(net.pins.size());
    return counts;
}

const core::electronics::Net *net_named(const Netlist &netlist, const std::string &name) {
    for (const auto &net : netlist.nets)
        if (net.name == name)
            return &net;
    return nullptr;
}

void build(Work &work) {
    for (const auto &command : night_light::circuit())
        work.good(command);
}

std::string connect(const std::string &from, const std::string &to, const std::string &keep = "") {
    return make("connect_pins", R"({"from":")" + from + R"(","to":")" + to + "\"" + (keep.empty() ? "" : R"(,"keep":")" + keep + "\"") + "}");
}

} // namespace

// R-ELEC-001 TC-1
TEST(netlist, night_light_circuit_counts) {
    Work work;
    EXPECT_FALSE(work.model().netlist);
    work.good(make("add_layout", R"({"type":"breadboard-half"})"));
    work.good(make("add_layout", R"({"type":"milled","width":70,"height":50})"));
    ASSERT_TRUE(work.model().netlist);
    ASSERT_EQ(work.model().layouts.size(), 2u);
    EXPECT_EQ(work.model().layouts[0]->netlist, netlist(work).id);
    EXPECT_EQ(work.model().layouts[1]->netlist, netlist(work).id);
    EXPECT_EQ(work.model().layouts[0]->columns, 30);
    EXPECT_TRUE(netlist(work).parts.empty());
    EXPECT_TRUE(netlist(work).nets.empty());

    build(work);
    EXPECT_EQ(netlist(work).parts.size(), 6u);
    EXPECT_EQ(pin_counts(netlist(work)), (std::vector<std::size_t>{2, 2, 2, 2, 3, 5}));
    EXPECT_EQ(core::electronics::connections(netlist(work)), 10u);

    const auto *led = core::electronics::part_named(netlist(work), "D1");
    ASSERT_TRUE(led);
    EXPECT_EQ(led->ratings.forward_voltage, 2.0);
    EXPECT_EQ(led->ratings.forward_current, 0.02);
    EXPECT_FALSE(led->ratings.logic_voltage);
    const auto ratings = core::electronics::ratings_json(led->ratings);
    EXPECT_TRUE(std::holds_alternative<std::monostate>(ratings.at("logic_voltage").content)) << "an unknown rating is null (C2)";

    const auto before = core::write(work.model());
    const auto refused = work.run(make("add_to_net", R"({"net":")" + net_named(netlist(work), "A0")->id + R"(","pin":"S1.1"})"));
    EXPECT_NE(refused.find("already on the net D2"), std::string::npos) << refused;
    EXPECT_EQ(core::write(work.model()), before);
}

// R-ELEC-001 TC-2
TEST(netlist, numbering_parts) {
    Work work;
    for (const auto &command : {night_light::resistor("220 Ω"), night_light::resistor("10 kΩ"), night_light::red_led(),
                                night_light::button(), night_light::photoresistor()})
        work.good(command);
    std::vector<std::string> designators;
    for (const auto &part : netlist(work).parts)
        designators.push_back(part.designator);
    EXPECT_EQ(designators, (std::vector<std::string>{"R1", "R2", "D1", "S1", "LDR1"}));

    work.good(make("delete_electronic_part", R"({"part":"R1"})"));
    work.good(night_light::resistor("1 kΩ"));
    EXPECT_EQ(netlist(work).parts.back().designator, "R1");
    EXPECT_EQ(netlist(work).parts.back().value, "1 kΩ");
}

// R-ELEC-004 C8: another value is typed on a part that is there; its nets stay.
TEST(netlist, another_value_on_a_part) {
    Work work;
    build(work);
    const auto nets = netlist(work).nets.size();
    work.good(make("set_part_value", R"({"part":"R1","value":"220 Ω"})"));
    EXPECT_EQ(core::electronics::part_named(netlist(work), "R1")->value, "220 Ω");
    EXPECT_EQ(netlist(work).nets.size(), nets);
    EXPECT_NE(work.run(make("set_part_value", R"({"part":"Q1","value":"1"})")).find("Q1"), std::string::npos);
    EXPECT_NE(work.run(make("set_part_value", R"({"part":"R1","value":")" + std::string(65, '1') + R"("})")).find("64"), std::string::npos);
}

// R-ELEC-001 TC-3
TEST(netlist, merging_and_refusing) {
    Work work;
    work.good(night_light::arduino_nano());
    work.good(night_light::resistor("220 Ω"));
    work.good(connect("U1.D9", "R1.1")); // an unnamed net, net-1, shown as N1
    ASSERT_EQ(netlist(work).nets.size(), 1u);
    EXPECT_EQ(core::electronics::shown_name(netlist(work).nets[0]), "N1");
    const auto older = netlist(work).nets[0].id;
    work.good(make("delete_electronic_part", R"({"part":"R1"})")); // leaves N1 with U1.D9 alone
    work.good(night_light::resistor("220 Ω"));
    work.good(night_light::net("D9", "signal", R"("R1.1")"));
    work.good(connect("U1.D9", "R1.1"));
    ASSERT_EQ(netlist(work).nets.size(), 1u);
    EXPECT_EQ(netlist(work).nets[0].name, "D9");
    EXPECT_EQ(netlist(work).nets[0].id, older);
    EXPECT_EQ(netlist(work).nets[0].pins, (std::vector<std::string>{"U1.D9", "R1.1"}));

    Work light;
    build(light);
    const auto before = core::write(light.model());
    const auto refused = light.run(connect("U1.5V", "U1.GND1"));
    EXPECT_EQ(refused.rfind("net_name_conflict", 0), 0u) << refused;
    EXPECT_NE(refused.find("5V"), std::string::npos);
    EXPECT_NE(refused.find("GND"), std::string::npos);
    EXPECT_EQ(core::write(light.model()), before);

    light.good(connect("U1.5V", "U1.GND1", "GND"));
    EXPECT_FALSE(net_named(netlist(light), "5V"));
    ASSERT_TRUE(net_named(netlist(light), "GND"));
    EXPECT_EQ(net_named(netlist(light), "GND")->pins.size(), 7u);
    EXPECT_EQ(net_named(netlist(light), "GND")->id, "net-1") << "the older ID survives (C6): 5V was made first";
    EXPECT_EQ(net_named(netlist(light), "GND")->role, "ground");
}

// R-ELEC-001 TC-4
TEST(netlist, undo_and_deletion) {
    Work work;
    build(work);
    const auto original = json::write(core::electronics::to_json(*work.model().netlist));
    work.good(make("delete_electronic_part", R"({"part":"LDR1"})"));
    ASSERT_TRUE(net_named(netlist(work), "5V"));
    EXPECT_EQ(net_named(netlist(work), "5V")->pins.size(), 1u);
    EXPECT_EQ(core::electronics::connections(*net_named(netlist(work), "5V")), 0u);
    EXPECT_EQ(core::electronics::connections(netlist(work)), 8u);
    work.good(make("delete_electronic_part", R"({"part":"U1"})"));
    ASSERT_TRUE(net_named(netlist(work), "5V"));
    EXPECT_TRUE(net_named(netlist(work), "5V")->pins.empty());
    EXPECT_TRUE(work.document.undo());
    EXPECT_TRUE(work.document.undo());
    EXPECT_EQ(json::write(core::electronics::to_json(netlist(work))), original);
}

TEST(netlist, connections_grow_and_refuse_what_cannot_be) {
    Work work;
    build(work);
    EXPECT_NE(work.run(connect("U1.D9", "R1.1")).find("already"), std::string::npos);
    EXPECT_NE(work.run(connect("U1.D9", "U1.D9")).find("same pin"), std::string::npos);
    EXPECT_NE(work.run(connect("U1.D9", "Q7.1")).find("no pin"), std::string::npos);
    EXPECT_NE(work.run(night_light::net("GND", "ground", "")).find("already"), std::string::npos);
    EXPECT_NE(work.run(make("add_net", R"({"pins":[]})")).find("needs a pin"), std::string::npos);
    EXPECT_NE(work.run(make("add_electronic_part", R"({"library":"x","prefix":"R2","pins":[]})")).find("prefix"), std::string::npos);
    EXPECT_NE(work.run(make("add_electronic_part", R"({"library":"x","prefix":"R","pins":[{"number":"1"},{"number":"1"}]})")).find("twice"),
              std::string::npos);
    EXPECT_NE(work.run(make("add_layout", R"({"type":"perfboard"})")).find("columns"), std::string::npos);
    EXPECT_NE(work.run(make("delete_electronic_part", R"({"part":"Q1"})")).find("Q1"), std::string::npos);

    work.good(night_light::resistor("1 kΩ")); // R3, on no net
    work.good(connect("R3.1", "U1.D2"));     // joins the named net D2
    EXPECT_EQ(net_named(netlist(work), "D2")->pins.back(), "R3.1");
    work.good(night_light::resistor("1 kΩ")); // R4
    work.good(connect("R4.1", "R4.2"));        // a new unnamed net
    EXPECT_EQ(core::electronics::shown_name(netlist(work).nets.back()), "N7");
    work.good(connect("R4.1", "R3.2"));
    work.good(connect("R3.2", "U1.D9")); // the unnamed net goes into D9, which is older
    EXPECT_EQ(net_named(netlist(work), "D9")->pins.size(), 5u);
    EXPECT_EQ(netlist(work).nets.size(), 6u);
}

TEST(netlist, the_view_lists_parts_nets_and_layouts) {
    Work work;
    EXPECT_TRUE(std::holds_alternative<std::monostate>(core::electronics::read_netlist(work.model()).member("netlist")->content));
    work.good(make("add_layout", R"({"type":"stripboard","columns":24,"rows":10})"));
    build(work);
    const auto view = core::electronics::read_netlist(work.model());
    EXPECT_EQ(*view.member("connections")->as<double>(), 10);
    EXPECT_EQ(*view.member("electronics")->as<bool>(), true);
    const auto &nets = *view.member("nets")->as<json::Array>();
    ASSERT_EQ(nets.size(), 6u);
    EXPECT_EQ(*nets[5].member("shown")->as<std::string>(), "GND");
    EXPECT_EQ(*nets[5].member("connections")->as<double>(), 4);
    EXPECT_EQ(*view.member("layouts")->as<json::Array>()->front().member("name")->as<std::string>(), "Stripboard");
}

// A netlist survives the document text unchanged; older documents have none and write none (A-DOC-1: older projects open unchanged).
TEST(netlist, kept_in_the_document_and_absent_from_older_ones) {
    Work work;
    work.good(make("add_layout", R"({"type":"breadboard-half"})"));
    build(work);
    const auto text = core::write(work.model());
    const auto read = core::read(text);
    ASSERT_TRUE(std::holds_alternative<core::Model>(read)) << std::get<core::Refusal>(read).reason;
    EXPECT_EQ(json::write(core::electronics::to_json(*std::get<core::Model>(read).netlist)), json::write(core::electronics::to_json(netlist(work))));
    EXPECT_EQ(core::write(std::get<core::Model>(read)), text);

    const auto older = core::read(R"({"lastNumbers":{},"parts":[]})");
    ASSERT_TRUE(std::holds_alternative<core::Model>(older));
    EXPECT_FALSE(std::get<core::Model>(older).netlist);
    EXPECT_EQ(core::write(std::get<core::Model>(older)).find("netlist"), std::string::npos);
    EXPECT_EQ(core::write(std::get<core::Model>(older)).find("layouts"), std::string::npos);
}

// Netlists in files are untrusted: each broken rule is refused with a reason, whatever the schema lets through.
TEST(netlist, broken_netlists_in_files_are_refused) {
    Work work;
    work.good(make("add_layout", R"({"type":"breadboard-half"})"));
    build(work);
    const auto good = core::write(work.model());
    const auto broken = [&](const std::string &from, const std::string &to) {
        auto text = good;
        const auto at = text.find(from);
        EXPECT_NE(at, std::string::npos) << from;
        text.replace(at, from.size(), to);
        const auto read = core::read(text);
        return std::holds_alternative<core::Refusal>(read) ? std::get<core::Refusal>(read).reason : std::string("read");
    };
    EXPECT_NE(broken(R"("designator": "R2")", R"("designator": "R1")").find("twice"), std::string::npos);
    EXPECT_NE(broken(R"("designator": "R2")", R"("designator": "X2")").find("designator"), std::string::npos);
    EXPECT_NE(broken(R"("U1.A0")", R"("U1.Q5")").find("no part has"), std::string::npos);
    EXPECT_NE(broken(R"("U1.A0")", R"("U1.D2")").find("two nets"), std::string::npos);
    EXPECT_NE(broken(R"("name": "D9")", R"("name": "D2")").find("twice"), std::string::npos);
    EXPECT_NE(broken(R"("id": "net-6")", R"("id": "net-60")").find("lastNumbers"), std::string::npos);
    EXPECT_NE(broken(R"("netlist": "netlist-1")", R"("netlist": "netlist-9")").find("netlist"), std::string::npos);
    EXPECT_NE(broken(R"("type": "breadboard-half")", R"("type": "veroboard")").find("does not know"), std::string::npos);
    EXPECT_NE(broken(R"("columns": 30)", R"("columns": 30000)").find("columns"), std::string::npos);
    EXPECT_NE(broken(R"("pins": [)", R"("pins": 7, "x": [)").find("pins"), std::string::npos);

    std::string huge = R"({"lastNumbers":{"netlist":1},"parts":[],"netlist":{"id":"netlist-1","nets":[],"parts":[)";
    for (std::size_t i = 1; i <= core::electronics::MOST_PARTS + 1; ++i)
        huge += (i > 1 ? "," : "") + std::string(R"({"designator":"R)") + std::to_string(i) + R"(","prefix":"R","library":"r","pins":[]})";
    huge += "]}}";
    const auto read = core::read(huge);
    ASSERT_TRUE(std::holds_alternative<core::Refusal>(read));
    EXPECT_NE(std::get<core::Refusal>(read).reason.find("more than"), std::string::npos);
}
