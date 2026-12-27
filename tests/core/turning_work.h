// A square blank and the half profile of the table leg of R-WOOD-013 TC-1, for the tests of turning and of its template.
#pragma once

#include "core/eval/model_turning.h"
#include "core/stock/cut.h"
#include "core/stock/library.h"
#include "core/turning/turning.h"
#include "joint_work.h"

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace turning_work {

using joint_work::command;
using joint_work::INCH;

using Places = std::vector<std::pair<double, double>>; // from the centre line and from the top end, in inches

/** From the centre line at the square part round to the centre line at the foot; the stations are 5 1/2, 6 1/2, 7 1/2, 17 and 18 1/4. */
inline const Places LEG{{0, 5}, {1, 5}, {1, 5.5}, {0.75, 6.5}, {0.9375, 7.5}, {0.5625, 17}, {0.6875, 18.25}, {0, 18.25}};
inline const std::vector<std::size_t> STATIONS{2, 3, 4, 5, 6}; // in LEG

/** A project in inches with a blank cut from a stock, stock_cut-1, lying along X with its corner at 0,0,0. */
struct Lathe : core::Session {
    explicit Lathe(double thick = 2.25, const std::string &width = "2 1/4 in", const std::string &length = "18 1/4 in")
        : core::Session(core::Project{joint_work::in_inches(), nullptr}) {
        const auto *maple = stock::find(stock::builtin_library(), "maple-12-4");
        if (!maple)
            throw std::runtime_error("no stock maple-12-4");
        auto leg = *maple;
        leg.id = "turning-square";
        leg.name = "Turning square";
        auto source = stock::source_json(leg);
        auto whole = *source.as<json::Object>();
        for (const char *sizes : {"values", "actual"}) {
            auto changed = *whole.at(sizes).as<json::Object>();
            changed.insert_or_assign("thickness", json::Value{thick * INCH});
            whole.insert_or_assign(sizes, json::Value{std::move(changed)});
        }
        params_fixtures::run(*this, command("use_stock", {{"stock", {std::move(whole)}}, {"project", {true}}}));
        params_fixtures::run(*this, command("add_stock_cut", {{"length", {length}}, {"width", {width}}, {"name", {std::string("Leg")}}}));
    }

    static json::Value top() { return {json::Object{{"feature", {std::string("stock_cut-1")}}, {"path", {std::string("stock_cut-1/region(line-1,line-2,line-3,line-4)/end")}}}}; }

    /** Its turning profile, sketch-1; the ID of the sketch. */
    std::string start() {
        params_fixtures::run(*this, command("start_turning", {{"face", top()}}));
        return "sketch-1";
    }

    /** Draws lines through places, each joined to the one before, line-2 first, and gives the ends at some of them their diameters. */
    void draw(const Places &places, const std::vector<std::size_t> &sized = {}) {
        const auto at = [&](std::size_t i) { return json::Value{json::Array{{places[i].first * INCH}, {-places[i].second * INCH}}}; };
        const auto end = [](std::size_t i) { return json::Value{json::Object{{"entity", {"line-" + std::to_string(i + 1)}}, {"at", {std::string("end")}}}}; };
        for (std::size_t i = 0; i + 1 < places.size(); ++i) {
            json::Object args{{"feature", {std::string("sketch-1")}}, {"shape", {std::string("line")}}, {"points", {json::Array{at(i), at(i + 1)}}}, {"reach", {0.01}},
                              {"automatic", {false}}}; // a taper is nearly upright, and must not become so
            if (i > 0)
                args.emplace("from", end(i));
            params_fixtures::run(*this, command("draw_shape", std::move(args)));
        }
        for (const auto i : sized)
            params_fixtures::run(*this, size(i, 2 * places[i].first));
    }

    /** `add_rule` with a diameter in inches at the end of the line before a place. */
    static std::string size(std::size_t place, double diameter) {
        return command("add_rule", {{"feature", {std::string("sketch-1")}},
                                    {"type", {std::string("turning_diameter")}},
                                    {"items", {json::Array{{json::Object{{"entity", {"line-" + std::to_string(place + 1)}}, {"at", {std::string("end")}}}},
                                                           {json::Object{{"entity", {std::string("line-1")}}}}}}},
                                    {"value", {diameter * INCH}}});
    }

    json::Value view(const std::string &name, const json::Value &args) const {
        EXPECT_EQ(schema::check(args, *schema::definition("query:" + name)).value_or(""), "");
        for (const auto &one : turning::views())
            if (one.name == name) {
                const auto result = one.read(*this, args);
                EXPECT_EQ(schema::check(result, *schema::definition("view:" + name)).value_or(""), "") << json::write(result);
                return result;
            }
        throw std::runtime_error("no view " + name);
    }
    /** What is wrong with the profile, in words. */
    std::vector<std::string> faults(json::Object more = {}) const {
        more.emplace("feature", json::Value{std::string("sketch-1")});
        const auto found = view("turning", {std::move(more)});
        std::vector<std::string> says;
        for (const auto &one : *found.member("faults")->as<json::Array>())
            says.push_back(*one.member("says")->as<std::string>());
        EXPECT_EQ(*found.member("ready")->as<bool>(), says.empty());
        return says;
    }
    json::Value pages(const std::string &paper = "Letter") const { return view("turning_template", {json::Object{{"body", {std::string("stock_cut-1")}}, {"paper", {paper}}}}); }

    kernel::Shape shape() const {
        const auto found = core::shape(*document().snapshot(), "stock_cut-1");
        if (!found || !*found)
            throw std::runtime_error("no shape" + (found ? ": " + found->failure().reason : std::string()));
        return **found;
    }
};

} // namespace turning_work
