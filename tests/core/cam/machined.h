// A part under the machine for one operation: its path is worked out, cut into a blank of small squares, and what is left is held against the
// part itself (A-CAM-1 K3).
#pragma once

#include "core/cam/toolpath.h"
#include "core/kernel/bores.h"
#include "milled.h"
#include "one_cut.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace cam_work {

/** How a part lies in its blank. */
struct Lies {
    double margin = 10, above = 0, under = 0; ///< How much larger the blank is, in mm; above and under as the model lies.
    std::string flip = "none";                ///< How the blank is turned over in its setup.
    bool zero_on_top = true;
    double right = 0, back = 0;               ///< How much more there is on these sides, so that the part is not in the middle.
};

struct Machined : Mill {
    cam::Job work;
    std::optional<cam::Workpiece> piece;
    cam::PathStore store;
    cam::Limits limits = {};
    bool tapping = false;
    std::size_t at = 0; ///< The setup that add() is for.

    explicit Machined(const std::vector<std::string> &steps, Lies lies = {}) {
        params_fixtures::run(*this, commands::make("set_units", R"({"units":"mm"})"));
        for (const auto &one : steps)
            params_fixtures::run(*this, one);
        lay(lies);
    }

    void lay(Lies lies) {
        work = {.id = "job-1", .name = "Job", .machine = {}, .body = "extrude-1", .blank = {}, .zero = {}, .setups = {{.id = "setup-1", .name = "A", .flip = lies.flip}}, .material = "softwood"};
        work.zero.top = lies.zero_on_top;
        const auto part = cam::place(*document().snapshot(), work.body, work.blank).part.value();
        const cam::Box blank{{part.low.x - lies.margin, part.low.y - lies.margin, part.low.z - lies.under}, {part.high.x + lies.margin, part.high.y + lies.margin, part.high.z + lies.above}};
        piece = cam::workpiece(core::attach::bodies_of(*document().snapshot())(work.body), blank, cam::frame_of(blank, work.zero, lies.flip));
    }

    /** The middle of the blank, seen from above. */
    core::cutting::Point middle() const { return (piece->block.low + piece->block.high) * 0.5; }

    /** The faces for which something is true, as operations name them. */
    json::Array faces(const std::function<bool(std::uint32_t)> &wanted) const {
        json::Array result;
        for (std::uint32_t face = 1; face <= piece->faces.size(); ++face)
            if (wanted(face))
                result.push_back({json::Object{{"face", core::attach::to_json(*piece->body->name_of(kernel::Part::face, face, work.body))}}});
        return result;
    }
    json::Array round(kernel::Form form = kernel::Form::cylinder) const {
        return faces([&](std::uint32_t face) { return piece->faces[face - 1].form == form; });
    }
    /** The flat faces that look up below the top of the part. */
    json::Array floors() const {
        return faces([&](std::uint32_t face) { return piece->facing(face) == 1 && piece->heights(face).first < piece->top - 0.01; });
    }

    cam::Operation &add(const std::string &type, json::Array geometry, const cam::Bit &bit, json::Object settings = cutting(), json::Object need = {}) {
        auto &all = work.setups[at].operations;
        const int number = static_cast<int>(work.tools.size()) + 1;
        auto own = bit;
        own.id = "bit-" + std::to_string(number);
        work.tools.push_back({.number = number, .id = own.id, .bit = own});
        all.push_back({.id = "operation-" + std::to_string(number), .name = type, .type = type, .geometry = std::move(geometry), .tool = own.id, .settings = std::move(settings), .need = std::move(need)});
        return all.back();
    }

    cam::Toolpath path(const cam::Operation &operation) {
        const std::function<bool()> never = [] { return false; };
        const cam::Shop shop{.model = *document().snapshot(), .job = work, .material = {.id = work.material}, .limits = limits, .tapping = tapping, .store = store, .stop = never};
        return cam::toolpath(shop, operation, *piece);
    }
    cam::Toolpath last() { return path(work.setups[at].operations.back()); }
};

/** The end of a bit as it is ground. */
inline milled::End end_of(const cam::Bit &bit) {
    if (bit.type == "drill")
        return milled::End::point(bit.width(), bit.angle.value_or(118));
    if (bit.type == "v_bit" || bit.type == "countersink")
        return milled::End::cone({.angle = *bit.angle, .tip = bit.mm(bit.tip_width.value_or(0)) / 2, .radius = bit.width() / 2});
    return milled::End::flat(bit.width() / 2);
}

/** What a path does to a part. */
struct Harm {
    milled::Seen seen = {};
    milled::Blank left;
    int into = 0; ///< Places more than `off` mm inside the part where something was taken away.
    std::string where = {};
};

/** Sweeps a bit along all of a path. */
inline milled::Seen sweep(milled::Blank &left, const cam::Toolpath &result, const milled::End &end) {
    milled::Seen all;
    for (const auto &one : result.paths) {
        const auto seen = milled::mill(left, *one, end);
        all.rapid = std::max(all.rapid, seen.rapid);
        all.plunged = std::max(all.plunged, seen.plunged);
        all.steepest = std::max(all.steepest, seen.steepest);
        all.lowest = std::min(all.lowest, seen.lowest);
    }
    return all;
}

/** Looks for places where the part itself is missing from what is left; returns how many, and names the first. */
inline int missing_from(const cam::Workpiece &piece, const milled::Blank &left, std::string &where, double off = 0.05) {
    int into = 0;
    std::vector<kernel::Vec3> points;
    /** In the middle of a level floor; there a look at every fourth place in each direction is enough. */
    const auto level = [&](int x, int y) {
        if (x % 4 == 0 && y % 4 == 0)
            return false;
        for (const auto &[dx, dy] : {std::pair{1, 0}, std::pair{-1, 0}, std::pair{0, 1}, std::pair{0, -1}})
            if (x + dx < 0 || y + dy < 0 || x + dx >= left.wide || y + dy >= left.high || std::abs(left.height(x + dx, y + dy) - left.height(x, y)) > 1e-9)
                return false;
        return true;
    };
    for (int y = 0; y < left.high; ++y)
        for (int x = 0; x < left.wide; ++x) {
            const double z = std::max(left.height(x, y), piece.bottom);
            if (z > piece.top - 2 * off || level(x, y))
                continue;
            const auto middle = left.middle(x, y);
            for (const double height : {z + off, (z + piece.top) / 2, piece.top - off})
                for (const auto &[dx, dy] : {std::pair{0.0, 0.0}, std::pair{off, 0.0}, std::pair{-off, 0.0}, std::pair{0.0, off}, std::pair{0.0, -off}})
                    points.push_back(piece.frame.in_model({middle.x + dx, middle.y + dy, height}));
        }
    const auto found = kernel::filled(piece.body->shape(), points);
    EXPECT_TRUE(found);
    for (std::size_t i = 0; found && i + 4 < found->size(); i += 5)
        if (std::all_of(found->begin() + static_cast<std::ptrdiff_t>(i), found->begin() + static_cast<std::ptrdiff_t>(i) + 5, [](bool one) { return one; })) {
            const auto at = piece.frame.in_machine(points[i]);
            if (!into++)
                where = std::to_string(at.x) + ", " + std::to_string(at.y) + ", " + std::to_string(at.z);
        }
    return into;
}

inline Harm harm_of(const cam::Workpiece &piece, const cam::Toolpath &result, const milled::End &end, double off = 0.05) {
    const core::cutting::Point rim{3, 3};
    Harm harm{.left = milled::Blank(piece.block.low - rim, piece.block.high + rim, piece.blank_top)};
    harm.seen = sweep(harm.left, result, end);
    harm.into = missing_from(piece, harm.left, harm.where, off);
    return harm;
}

/** What is said to a member about a path and is no harm. */
struct Said {
    double below = cam::BELOW; ///< How far below the blank the bit may go.
    bool drilled = false;      ///< The holes were drilled before, so a cone may go straight down into them.
    bool deeper = false;       ///< There is a warning that the lines get deeper than the model has them.
};

/** What has to be true of every path that is ready, whatever it cuts and with whichever bit. */
inline void expect_safe(const cam::Workpiece &piece, const cam::Toolpath &result, const cam::Bit &bit, Said said = {}) {
    ASSERT_FALSE(result.paths.empty());
    const auto harm = harm_of(piece, result, end_of(bit));
    EXPECT_LT(harm.seen.rapid, 1e-6) << "a move through the air meets material";
    if (!said.drilled && !bit.centre_cutting && bit.type != "drill" && bit.type != "tap") {
        // The bit is put down every 0.2 mm of its way; between two such places a pointed one leaves a little that is not there in truth.
        const double left = bit.angle ? 0.1 / std::tan(*bit.angle * std::numbers::pi / 360) : 1e-6;
        EXPECT_LT(harm.seen.plunged, left) << "straight down with a bit that cannot";
    }
    EXPECT_GE(harm.seen.lowest, piece.blank_bottom - said.below - 1e-6) << "into the table";
    EXPECT_LE(piece.blank_top - harm.seen.lowest, bit.mm(bit.cutting_length) + 1e-6) << "deeper than the bit cuts";
    EXPECT_TRUE(said.deeper || harm.into == 0) << "into the part at " << harm.where;
}

} // namespace cam_work
