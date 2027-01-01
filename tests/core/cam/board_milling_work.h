// A board that is imported and milled, for the tests of its toolpaths (R-CAM-035, R-CAM-036).
#pragma once

#include "bit_work.h"
#include "board_files.h"
#include "cam_work.h"
#include "core/cam/board_commands.h"
#include "core/cam/cam.h"
#include "core/cam/isolate.h"
#include "core/cam/program.h"
#include "post_work.h"
#include "random_copper.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace board_milling_work {

using namespace cam_work;
using board_files::Layers;
using board_files::Spot;
using core::cam::Copper;

/** Numbers of a test, not of a shop. */
inline std::map<std::string, cam::Cutting, std::less<>> in_board() { return {{"circuit_board", {.chip_load = 0.01, .depth_per_pass = 0.5, .speed = 10000}}}; }
/** A pointed bit in mm that somebody has. */
inline cam::Bit tipped(const std::string &id, double angle, double tip) {
    return {.id = id, .name = id, .type = "v_bit", .diameter = 3.175, .angle = angle, .tip_width = tip, .cutting_length = 6, .reach = 12, .shank = 3.175, .flutes = 2, .drawer = "P1", .cutting = in_board(), .owner = cam::BitOwner::space};
}
inline cam::Bit drill(double diameter) {
    return {.id = "drill-" + board_files::digits(diameter), .name = "Drill", .type = "drill", .diameter = diameter, .cutting_length = 12, .reach = 20, .shank = 3.175, .flutes = 2, .drawer = "P2", .cutting = in_board(), .owner = cam::BitOwner::space};
}
inline cam::Bit mill(double diameter) {
    return {.id = "mill-" + board_files::digits(diameter), .name = "End mill", .type = "flat", .diameter = diameter, .cutting_length = std::max(6.0, 3 * diameter), .reach = std::max(12.0, 4 * diameter), .shank = 3.175, .flutes = 2, .drawer = "P3", .cutting = in_board(), .owner = cam::BitOwner::space};
}
inline std::vector<cam::Bit> board_bits() { return {tipped("v30", 30, 0.1), drill(0.9), drill(1), drill(6.35), mill(1.5875)}; }

/** A bench on which a board is imported together with its job. */
struct BoardMill : Mill {
    std::vector<cam::Bit> bits = board_bits();
    cam::PathStore store;

    explicit BoardMill(const std::string &units = "mm") { good("set_units", {{"units", text(units)}}); }

    static json::Object with_job(json::Object args, const std::vector<cam::Bit> &bits, json::Object more = {}) {
        const auto machine = known_machine();
        more.merge(json::Object{{"machine", ref(machine.id, machine.name)}, {"bits", {json_of(bits)}}, {"travel", xy(*machine.travel[0], *machine.travel[1])}});
        args.insert_or_assign("job", json::Value{std::move(more)});
        return args;
    }
    /** Imports a board with its job; empty when it went well. */
    std::string import(json::Object args, json::Object more = {}) { return refused("import_board", with_job(std::move(args), bits, std::move(more))); }

    /** A view of the core, checked against the schema. */
    json::Value view(const std::string &name, const json::Value &args) const {
        EXPECT_EQ(schema::check(args, *schema::definition("query:" + name)).value_or(""), "");
        auto views = cam::board_views();
        std::ranges::copy(cam::views(), std::back_inserter(views));
        for (const auto &one : views)
            if (one.name == name) {
                auto result = one.read(*this, args);
                EXPECT_EQ(schema::check(result, *schema::definition("view:" + name)).value_or(""), "") << json::write(result);
                return result;
            }
        throw std::runtime_error("no view " + name);
    }
    json::Value milling() const { return view("board_milling", {json::Object{{"job", text(job().id)}, {"bits", {json_of(bits)}}}}); }

    cam::Program program() {
        const auto machine = known_machine();
        auto planned = cam::program_of(*document().snapshot(), job(), &machine, store);
        EXPECT_EQ(planned.problem, "");
        EXPECT_TRUE(planned.program);
        return planned.program ? *std::move(planned.program) : cam::Program{};
    }
    void change(const std::string &operation, json::Object settings) {
        good("change_operation", {{"operation", text(operation)}, {"settings", {std::move(settings)}}});
    }
    const cam::Operation &operation(const std::string &name) const {
        for (const auto &setup : job().setups)
            for (const auto &one : setup.operations)
                if (one.name.find(name) != std::string::npos)
                    return one;
        throw std::runtime_error("no operation " + name);
    }
    /** The names of the operations, setup by setup. */
    std::vector<std::vector<std::string>> order() const {
        std::vector<std::vector<std::string>> result;
        for (const auto &setup : job().setups) {
            auto &names = result.emplace_back();
            for (const auto &one : setup.operations)
                names.push_back(one.name);
        }
        return result;
    }
    /** What a file for the machine would be refused for. */
    cam::Posting post(cam::Proof *given = nullptr) {
        auto work = job();
        const auto machine = known_machine();
        const auto model = document().snapshot();
        const auto left = cam::blanks_of(*model, work, cam::place(*model, work.body, work.blank), &cam::never_stop);
        for (std::size_t i = 0; i < left.size(); ++i) // none when the body is gone
            work.setups[i].holding.confirmed = cam::grip_of(*model, work, i, left[i]).key;
        auto proof = given ? *given : prove(*model, work, machine);
        return cam::post(*model, work, {machine}, &proof, {.written = {.project = "Board", .date = "2026-12-31", .version = "0.1"}}, &cam::never_stop);
    }
};

/** Points along a cut, close enough to follow an arc; `reach` gets how wide the bit is there. */
template <class Take> void along_cuts(const cam::Planned &operation, double step, const Take &take) {
    for (const auto &path : operation.path.paths) {
        std::optional<cam::Move> last;
        for (const auto &move : path->moves) {
            if (last && move.motion != cam::Motion::rapid && move.z < 0) {
                const double radius = std::hypot(last->to.x - move.centre.x, last->to.y - move.centre.y);
                const double length = move.sweep == 0 ? std::hypot(move.to.x - last->to.x, move.to.y - last->to.y) : std::abs(move.sweep) * radius;
                const int count = std::max(1, static_cast<int>(std::ceil(length / step)));
                for (int i = 0; i <= count; ++i) {
                    const double part = static_cast<double>(i) / count;
                    Spot at{last->to.x + (move.to.x - last->to.x) * part, last->to.y + (move.to.y - last->to.y) * part};
                    if (move.sweep != 0) {
                        const double angle = std::atan2(last->to.y - move.centre.y, last->to.x - move.centre.x) + move.sweep * part;
                        at = {move.centre.x + radius * std::cos(angle), move.centre.y + radius * std::sin(angle)};
                    }
                    take(at, std::max(last->z, move.z));
                }
            }
            last = move;
        }
    }
}

/** Copper of a board from 0,0 as a setup sees it: `to` moves a point of the board, as seen from above, there. */
template <class To> Copper moved(Copper copper, const To &to) {
    for (auto &shape : copper)
        for (auto &line : shape.lines)
            for (auto &p : line)
                p = to(p);
    return copper;
}

/** What an isolation does to copper, found with a picture of small squares. */
struct Judged {
    double deepest = 0;                  ///< How far the bit goes into copper, in mm.
    std::set<std::pair<std::size_t, std::size_t>> joined; ///< Shapes of different nets, by number, that still hang together.
};
/**
 * @param width of the cut
 * @param net of each shape, worked out by the caller
 */
inline Judged judge(const cam::Planned &operation, const Copper &copper, const std::vector<std::size_t> &net, double width, double cell) {
    Judged result;
    double low = 1e300, high = -1e300;
    for (const auto &shape : copper)
        for (const auto &line : shape.lines)
            for (const auto p : line) {
                low = std::min({low, p.x, p.y});
                high = std::max({high, p.x, p.y});
            }
    random_copper::Picture picture(low - 2, high - low + 4, cell);
    // Cells that are just a little cut count as cut: a groove is judged by where its middle runs, not by the size of a cell.
    along_cuts(operation, cell, [&](Spot at, double) {
        result.deepest = std::max(result.deepest, width / 2 - random_copper::off(copper, at));
        picture.cut(at, width / 2);
    });
    for (const auto &island : picture.islands(copper))
        for (const auto one : island)
            for (const auto other : island)
                if (net[one] < net[other])
                    result.joined.emplace(net[one], net[other]);
    return result;
}

} // namespace board_milling_work
