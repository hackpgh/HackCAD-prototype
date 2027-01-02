#include "spikes/auto_place/connect.h"

#include "core/commands.h"
#include "core/document.h"
#include "core/electronics/board.h"
#include "core/electronics/board_check.h"
#include "core/electronics/jumper.h"
#include "core/electronics/layout.h"
#include "core/electronics/netlist.h"
#include "core/electronics/route_assist.h"
#include "core/electronics/route_change.h"
#include "core/json.h"
#include "core/refusal.h"
#include "spikes/auto_place/measure.h"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "../../core/commands.h"

namespace auto_place {
namespace {

using core::electronics::JumperSuggestion;
using core::electronics::NotRouted;
using core::electronics::RouteSuggestion;

// A board on which connections are made with the commands of the app, as a member would.
class Work {
public:
    explicit Work(const core::Model &model) : m_document(model, core::builtin_commands()) {}

    const core::Model &model() const { return *m_document.snapshot(); }

    // The connections of a net that have no way; empty when the net is made.
    std::vector<NotRouted> route(const std::string &net) {
        const auto answer = core::electronics::route_net(model(), layout(), net, {});
        if (const auto *refused = std::get_if<core::Refusal>(&answer))
            throw std::runtime_error(refused->reason);
        const auto &found = std::get<RouteSuggestion>(answer);
        if (!found.change.empty())
            run("apply_routes", {{"layout", {layout().id}}, {"net", {net}}, {"change", core::electronics::change_json(found.change)}});
        return found.open;
    }

    bool jump(const NotRouted &open) {
        const core::electronics::JumperPads pads{core::electronics::JUMPER_DRILL, core::electronics::JUMPER_SIZE};
        const auto answer = core::electronics::find_jumper(model(), layout(), open.from, open.to, pads, {});
        const auto *found = std::get_if<JumperSuggestion>(&answer);
        if (!found || !found->jumper)
            return false;
        const auto &jumper = *found->jumper;
        run("make_jumper", {{"layout", {layout().id}},
                            {"jumper", {json::Object{{"net", {jumper.net}}, {"points", core::electronics::points_json({jumper.from, jumper.to})},
                                                     {"drill", {jumper.drill}}, {"size", {jumper.size}}}}},
                            {"change", core::electronics::change_json(found->change)}});
        return true;
    }

    const core::electronics::Layout &layout() const { return *model().layouts.back(); }

private:
    core::Document m_document;

    void run(const std::string &type, json::Object args) {
        const auto done = m_document.execute(commands::make(type, json::write({std::move(args)})));
        if (const auto *refused = std::get_if<core::Refusal>(&done))
            throw std::runtime_error(type + ": " + refused->reason);
    }
};

std::vector<std::size_t> in_order(const core::Model &model, const Bench &bench, const Places &places) {
    const auto wires = airwires(bench, places);
    std::vector<std::pair<double, std::size_t>> order;
    for (std::size_t net = 0; net < bench.nets.size(); ++net) {
        std::vector<Wire> own;
        std::ranges::copy_if(wires, std::back_inserter(own), [&](const Wire &wire) { return std::size_t(wire.net) == net; });
        order.emplace_back(model.netlist->nets[net].role == "signal" ? length(own) : -1, net);
    }
    std::ranges::sort(order);
    std::vector<std::size_t> result;
    for (const auto &[way, net] : order)
        result.push_back(net);
    return result;
}

} // namespace

Connected connect(const core::Model &model, const Bench &bench, const Places &places) {
    Work work(moved_to(model, bench, places));
    Connected result{.connections = core::electronics::connections(*model.netlist), .model = {}};
    std::vector<std::size_t> left;
    for (const auto net : in_order(model, bench, places)) {
        if (work.route(bench.nets[net]).empty())
            result.first += core::electronics::connections(model.netlist->nets[net]);
        else
            left.push_back(net);
    }
    for (const auto net : left) {
        auto open = work.route(bench.nets[net]);
        while (!open.empty() && std::ranges::any_of(open, [&](const NotRouted &one) { return work.jump(one); })) {
            ++result.jumpers;
            open = work.route(bench.nets[net]);
        }
    }
    const auto checked = core::electronics::check_board(work.model(), work.layout());
    const auto &found = std::get<core::electronics::Checked>(checked);
    result.open = found.unrouted.size();
    result.faults = found.errors.size();
    result.model = work.model();
    return result;
}

} // namespace auto_place
