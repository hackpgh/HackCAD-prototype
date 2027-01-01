// Parts that are positioned by constraints, for the tests of R-ASM-011 and R-ASM-012.
#pragma once

#include "core/assembly/placing.h"
#include "core/assembly/placing_rules.h"

#include "mate_work.h"

#include <array>
#include <string>
#include <vector>

namespace placing_work {

using assembly_work::number_of;
using assembly_work::text_of;
using mate_work::in_quotes;
using mate_work::shifted;
using mate_work::turned;

inline std::string rule(const std::string &kind, const std::vector<std::string> &ends, const std::string &more = {}) {
    std::string text = R"({"kind":)" + in_quotes(kind) + R"(,"ends":[)";
    for (std::size_t i = 0; i < ends.size(); ++i)
        text += (i ? "," : "") + ends[i];
    return text + "]" + more + "}";
}

struct Bench : mate_work::Bench {
    using mate_work::Bench::Bench;

    /** Adds a constraint; its ID. */
    std::string hold(const std::string &kind, const std::vector<std::string> &ends, const std::string &more = {}) {
        act("add_placing", rule(kind, ends, more));
        return model().placings.empty() ? std::string() : model().placings.back()->id;
    }
    std::string no(const std::string &kind, const std::vector<std::string> &ends, const std::string &more = {}) {
        return refused("add_placing", rule(kind, ends, more));
    }
    std::string edit(const std::string &placing, const std::string &more) { return refused("edit_placing", R"({"placing":)" + in_quotes(placing) + "," + more + "}"); }

    /** What the view says of a constraint. */
    json::Value its(const std::string &id) const {
        const auto all = look("placements");
        for (const auto &one : *all.member("placings")->as<json::Array>())
            if (text_of(one, "id") == id)
                return one;
        return {};
    }
    std::string words(const std::string &id) const { return text_of(its(id), "words"); }
    /** `placed`, `free`, or the ways of an instance that is partly placed: `partly: up-down turn`. */
    std::string state(const std::string &instance, const std::string &into = {}) const {
        const auto all = look("placements", into.empty() ? "{}" : R"({"into":)" + in_quotes(into) + "}");
        for (const auto &one : *all.member("states")->as<json::Array>())
            if (text_of(one, "instance") == instance) {
                auto text = text_of(one, "state");
                const auto &ways = *one.member("ways")->as<json::Array>();
                for (std::size_t i = 0; i < ways.size(); ++i)
                    text += (i ? " " : ": ") + text_of(ways[i], "name");
                return text;
            }
        return "none";
    }
    std::array<double, 3> totals() const {
        const auto all = look("placements");
        const auto &its = *all.member("totals");
        return {number_of(its, "placed"), number_of(its, "partly"), number_of(its, "free")};
    }
    /** Where a point of a part is. */
    kernel::Vec3 point(const std::string &instance, double x, double y, double z = 0) const { return kernel::applied(at(instance), {x, y, z}); }

    /** The front of a case, 120 x 60 x 3, with an opening `wide` x 40 whose left edge is `left` from the left, both parameters. */
    std::string front(const std::string &left = "25", const std::string &wide = "70") {
        act("add_parameter", R"({"name":"left","formula":")" + left + " mm\"}");
        act("add_parameter", R"({"name":"wide","formula":")" + wide + " mm\"}");
        const auto part = box("Case", 120, 60, 3);
        act("add_sketch", R"({"part":)" + in_quotes(part) + R"(,"attachment":{"plane":"top","offset":3},"entities":[)"
            R"({"id":"line-1","kind":"line","start":[25,10],"end":[95,10]},{"id":"line-2","kind":"line","start":[95,10],"end":[95,50]},)"
            R"({"id":"line-3","kind":"line","start":[95,50],"end":[25,50]},{"id":"line-4","kind":"line","start":[25,50],"end":[25,10]},)"
            R"({"id":"point-1","kind":"point","position":[0,10]}],"constraints":[)"
            R"({"id":"c-1","type":"horizontal","refs":[{"entity":"line-1"}]},{"id":"c-2","type":"vertical","refs":[{"entity":"line-2"}]},)"
            R"({"id":"c-3","type":"horizontal","refs":[{"entity":"line-3"}]},{"id":"c-4","type":"vertical","refs":[{"entity":"line-4"}]}]})");
        for (const char *corner : {"1:2", "2:3", "3:4", "4:1"})
            act("add_rule", std::string(R"({"feature":"sketch-1","type":"coincident","items":[{"at":"end","entity":"line-)") + corner[0] +
                                R"("},{"at":"start","entity":"line-)" + corner[2] + "\"}]}");
        act("add_rule", R"({"feature":"sketch-1","type":"lock","items":[{"entity":"point-1"}]})");
        act("add_rule", R"({"feature":"sketch-1","type":"length","items":[{"entity":"line-2"}],"value":40})");
        act("add_rule", R"({"feature":"sketch-1","type":"horizontal_distance","items":[{"entity":"point-1"},{"entity":"line-1","at":"start"}],"value":"left"})");
        act("add_rule", R"({"feature":"sketch-1","type":"length","items":[{"entity":"line-1"}],"value":"wide"})");
        act("add_extrude", R"({"part":)" + in_quotes(part) + R"(,"sketch":"sketch-1","regions":["line-1+line-2+line-3+line-4"],"distance":10,)"
            R"("operation":"cut","body":"extrude-1","reverse":true})");
        act("rename_feature", R"({"feature":"extrude-2","name":"Screen window"})");
        return part;
    }
    /** An edge of that opening. */
    static std::string opening(const std::string &instance, const std::string &line = "line-1") {
        return R"({"place":)" + in_quotes(instance) + R"(,"on":"edge","opening":true,"name":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end+extrude-2/)" +
               line + "/side\"}}";
    }
    /** What the application does by itself when a shape has changed; it is undone with that change. */
    void settle() { act("settle_mates", "{}"); }
    void set(const std::string &name, const std::string &formula) {
        mate_work::run(*this, params_fixtures::edit(params_fixtures::id_of(document(), name), formula));
    }
};

} // namespace placing_work
