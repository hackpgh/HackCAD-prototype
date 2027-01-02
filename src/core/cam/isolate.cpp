#include "core/cam/isolate.h"

#include "core/cam/surface_map.h"
#include "core/cam/work_parts.h"
#include "core/electronics/rules.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <list>
#include <memory>
#include <mutex>
#include <numbers>
#include <optional>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

/** The least distance of copper to the edge of the board, in mm (R-CAM-036 C6). */
constexpr double EDGE = 0.2;
/** The gaps that are named one by one in the reasons against a job; the panel lists all. */
constexpr std::size_t NAMED = 3;

std::string length(double mm, Units units) { return fine_length(mm, units); }
std::string place_text(cutting::Point at, Units units) { return length(at.x, units) + ", " + length(at.y, units); }

electronics::Bit as_board_bit(const Bit &bit, double depth) {
    const bool pointed = bit.type == "v_bit";
    return {.pointed = pointed, .angle = bit.angle.value_or(0), .tip = pointed ? bit.mm(bit.tip_width.value_or(0)) : 0, .diameter = bit.width(), .depth = depth};
}

/** The results that were worked out last. The panel, the picture and the paths ask for the same one. */
std::shared_ptr<const Isolating> kept(const Copper &copper, double width, int passes, double overlap) {
    constexpr std::size_t MOST = 16;
    static std::mutex mutex;
    static std::list<std::pair<eval::Key, std::shared_ptr<const Isolating>>> all;
    eval::Hasher hash;
    for (const auto &shape : copper) {
        hash.add(shape.radius).add(shape.area ? 1.0 : 0.0).add(static_cast<double>(shape.lines.size()));
        for (const auto &line : shape.lines) {
            hash.add(static_cast<double>(line.size()));
            for (const auto &point : line)
                hash.add(rounded(point.x)).add(rounded(point.y));
        }
    }
    const auto key = hash.add(width).add(static_cast<double>(passes)).add(overlap).key();
    {
        const std::scoped_lock lock(mutex);
        const auto found = std::ranges::find(all, key, [](const auto &one) { return one.first; });
        if (found != all.end()) {
            all.splice(all.begin(), all, found);
            return found->second;
        }
    }
    auto made = std::make_shared<const Isolating>(isolating(copper, width, passes, overlap));
    const std::scoped_lock lock(mutex);
    all.emplace_front(key, made);
    if (all.size() > MOST)
        all.pop_back();
    return made;
}

// trace: R-CAM-037.C9, R-CAM-037.C10
/** Finds the surface that the isolation follows. It is cut flat, and nothing may be written, when its ways leave the grid: what is beside it nobody measured. */
void level(const Shop &shop, const Operation &operation, const Workpiece &piece, const std::vector<std::shared_ptr<const Path>> &paths, Toolpath &result) {
    const auto setup = std::ranges::find_if(shop.job.setups, [&](const Setup &one) { return std::ranges::find(one.operations, operation.id, &Operation::id) != one.operations.end(); });
    if (setup == shop.job.setups.end())
        return;
    auto found = levelling_of(shop.job, *setup, piece, shop.model.units);
    result.unlevelled = std::move(found.problem);
    if (!found.surface)
        return;
    for (const auto &path : paths) {
        const auto around = cut_box(*path);
        for (const auto corner : {around.low, around.high})
            if (!around.empty() && !found.surface->holds(corner)) {
                result.unlevelled = "It goes beyond the grid of the height map, to " + place_text(corner, shop.model.units) + ", and nobody measured the copper there. Measure all points again: the grid is then laid around all copper that is cut free.";
                return;
            }
    }
    result.level = std::make_shared<const Surface>(*std::move(found.surface));
}

/** Whether the height map of the setup of an operation is on. */
bool follows_heights(const Job &job, const std::string &operation) {
    return std::ranges::any_of(job.setups, [&](const Setup &setup) { return setup.height_map.on && std::ranges::find(setup.operations, operation, &Operation::id) != setup.operations.end(); });
}

} // namespace

Isolation isolation_in(const json::Object &settings) {
    Isolation result;
    result.depth = number_in(settings, "depth").value_or(result.depth);
    result.passes = static_cast<int>(std::clamp(std::round(number_in(settings, "passes").value_or(result.passes)), 0.0, 1000.0));
    result.overlap = number_in(settings, "overlap").value_or(result.overlap);
    return result;
}

std::string fine_length(double mm, Units units) {
    constexpr double FINE = 2.54; // below a tenth of an inch
    if (units == Units::mm || std::abs(mm) >= FINE || mm == 0)
        return stock::length_text(std::round(mm * 1000) / 1000, units);
    std::array<char, 32> number{};
    std::snprintf(number.data(), number.size(), "%.4f", mm / 25.4);
    std::string text = number.data();
    text.erase(text.find_last_not_of('0') + 1);
    return (text.back() == '.' ? text + "0" : text) + " in";
}

// trace: R-CAM-035.C10
std::string isolation_problem(const Isolation &isolation, double copper, bool levelled, Units units) {
    if (levelled && !(isolation.depth >= copper + LEVEL_GIVES - 1e-9))
        return "The copper is " + length(copper, units) + " thick, and a cut that follows the height map can be up to " + length(LEVEL_GIVES, units) + " too shallow. Go at least " + length(copper + LEVEL_GIVES, units) + " deep, not " + length(isolation.depth, units) + ", so that no copper is left.";
    if (!(isolation.depth >= copper - 1e-9))
        return "The copper is " + length(copper, units) + " thick, and " + length(isolation.depth, units) + " would not cut through it. Go at least that deep.";
    if (isolation.depth > DEEPEST_ISOLATION + 1e-9)
        return "An isolation goes at most " + length(DEEPEST_ISOLATION, units) + " deep, and " + length(isolation.depth, units) + " would only cut a wider groove into the board.";
    if (isolation.passes < 1 || isolation.passes > 20)
        return "Go around the copper between 1 and 20 times.";
    if (!(isolation.overlap >= 0 && isolation.overlap <= 90))
        return "The passes can overlap by 0 to 90 %.";
    return {};
}

// trace: R-CAM-035.C3
CutWidth isolation_width(const Bit &bit, double depth, Units units) {
    if (bit.type != "v_bit" && bit.type != "flat")
        return {.problem = "Copper is cut free with a V-bit or a small flat end mill. " + bit.name + " is neither."};
    if (bit.type == "v_bit") {
        if (!bit.angle || *bit.angle <= 0 || *bit.angle >= 180)
            return {.problem = "Nobody said what angle this bit has, so nobody knows how wide it cuts. Type it in the tool library."};
        if (!bit.tip_width)
            return {.problem = "Nobody said how wide the tip of this bit is, so nobody knows how wide it cuts. Measure it and type it in the tool library, 0 for a sharp one."};
    }
    if (const double most = bit.mm(bit.cutting_length); most > 0 && depth > most + 1e-9)
        return {.problem = "This bit cuts only " + length(most, units) + " deep."};
    const double width = electronics::cut_width(as_board_bit(bit, depth));
    if (width <= 0.001)
        return {.problem = "At this depth this bit has no width. Go deeper."};
    if (bit.type == "v_bit" && width > bit.width() + 1e-9)
        return {.problem = "At this depth this bit is in the copper with its shank. Go less deep."};
    return {.width = width};
}

std::optional<double> depth_for_width(const Bit &bit, double width) {
    if (bit.type != "v_bit" || !bit.angle || !bit.tip_width)
        return {};
    // How wide it cuts grows evenly with the depth.
    const double tip = electronics::cut_width(as_board_bit(bit, 0)), wider = electronics::cut_width(as_board_bit(bit, 1)) - tip;
    if (width < tip || wider <= 0)
        return {};
    return (width - tip) / wider;
}

double cleared(double width, int passes, double overlap) { return width + (passes - 1) * width * (1 - overlap / 100); }

std::vector<std::string> gap_blocks(const std::vector<CopperGap> &gaps, double width, Units units) {
    std::vector<std::string> said;
    for (const auto &gap : gaps | std::views::take(NAMED))
        said.push_back("A gap of " + length(gap.width, units) + " between two nets at " + place_text(gap.at, units) + " is narrower than the cut, " + length(width, units) + ". It is not cut, and the two nets stay joined");
    if (gaps.size() > NAMED)
        said.push_back(std::to_string(gaps.size() - NAMED) + " more gaps are narrower than the cut. The panel of the isolation lists them all");
    return said;
}

Isolating isolating(const Copper &copper, double width, int passes, double overlap) {
    Isolating result;
    double first = width / 2;
    // A gap as wide as the cut is cut, although numbers in files are rounded.
    for (const auto &gap : narrow_gaps(copper, width))
        if (gap.width >= width - GAP_GIVES)
            first = std::min(first, gap.width / 2 - 1e-5);
    for (int pass = 0; pass < passes; ++pass) {
        auto ways = around(copper, pass == 0 ? first : width / 2 + pass * width * (1 - overlap / 100));
        if (!ways) {
            result.problem = "No safe way around this copper was found.";
            return result;
        }
        if (pass > 0 && ways->rings.empty())
            break;
        result.passes.push_back(*std::move(ways));
    }
    result.gaps = narrow_gaps(copper, 2 * result.passes.front().distance);
    return result;
}

void cut_isolation(const Shop &shop, const Operation &operation, const Workpiece &piece, const Bit &bit, Toolpath &result) {
    const auto units = shop.model.units;
    const auto fail = [&](std::string problem) { result.problem = std::move(problem); };
    const auto source = board_copper(shop.model, shop.job.body);
    if (!source)
        return fail("This part is no board with copper on it. Import the copper layers of a board first.");
    const auto side = copper_side(*source, piece);
    if (!side.problem.empty())
        return fail(side.problem);
    if (side.copper.empty())
        return fail(std::string("The board has no copper on the side that looks up here, its ") + (side.top ? "top." : "bottom."));
    if (std::abs(piece.blank_top - piece.top) > 0.01)
        return fail("The copper is the surface of the board, so the blank must not be higher than the board. Choose a blank as thick as the board.");
    const auto isolation = isolation_in(operation.settings);
    if (auto problem = isolation_problem(isolation, source->board->copper, follows_heights(shop.job, operation.id), units); !problem.empty())
        return fail(std::move(problem));
    const auto cut = isolation_width(bit, isolation.depth, units);
    if (!cut.problem.empty())
        return fail(cut.problem);
    result.numbers = numbers_of(shop, operation, bit);
    if (!result.numbers.depth)
        result.numbers.depth = isolation.depth; // it is thinner than any pass
    if (auto problem = depth_problem(shop, bit, result.numbers); !problem.empty())
        return fail(std::move(problem));
    if (shop.stop()) {
        result.stopped = true;
        return;
    }
    const auto found = kept(side.copper, cut.width, isolation.passes, isolation.overlap);
    if (!found->problem.empty())
        return fail(found->problem);

    const Cutter cutter{.radius = cut.width / 2, .centre_cutting = true, .across = 0};
    const Depths depths{.top = piece.blank_top, .floor = piece.blank_top - isolation.depth, .per_pass = *result.numbers.depth};
    Isolated isolated{.width = cut.width, .cleared = cleared(cut.width, isolation.passes, isolation.overlap), .top = side.top, .gaps = {}};
    const auto copper = std::make_shared<const Copper>(side.copper);
    std::vector<std::shared_ptr<const Path>> paths; // flat ones
    for (const auto &pass : found->passes) {
        if (pass.rings.empty())
            continue;
        eval::Hasher hash;
        add(hash.add(operation.type), pass.rings);
        add(hash, cutter, depths);
        const auto path = shop.store.get(hash.key(), [&] { return follow(pass.rings, std::vector<Tabs>(pass.rings.size()), cutter, depths); });
        if (!path->problem.empty())
            return fail("No safe path. " + path->problem);
        paths.push_back(path);
    }
    level(shop, operation, piece, paths, result);
    std::size_t next = 0;
    for (const auto &pass : found->passes) {
        if (pass.rings.empty())
            continue;
        auto path = paths[next++];
        if (result.level)
            path = std::make_shared<const Path>(levelled(*path, *result.level, piece.blank_top + CLEARANCE));
        if (!take_path(result, shop, path))
            return;
        result.floors.push_back(depths.floor + (result.level ? result.level->lowest() : 0));
        result.wanted.push_back({.kind = Wanted::Kind::strip, .z = depths.floor, .rings = pass.rings, .radius = cut.width / 2, .surface = piece.blank_top, .copper = copper});
    }
    // trace: R-CAM-035.C14
    if (std::abs(piece.blank_top) > 0.005)
        warn(result, "Z is zeroed " + length(std::abs(piece.blank_top), units) + (piece.blank_top > 0 ? " below" : " above") + " the copper. Measure how thick this blank really is and enter that: where it is " + fine_length(isolation.depth, units) +
                         " thinner than entered, the copper is not cut at all, and where it is as much thicker, the cut is twice as deep and too wide. Zero on the top of the blank is safer.");
    result.layers = 1; // the passes lie side by side, all at one depth
    result.depth = isolation.depth;
    // trace: R-CAM-035.C6, R-CAM-035.C8
    for (const auto &gap : found->gaps)
        isolated.gaps.push_back({.at = gap.at, .width = gap.width});
    for (auto &one : gap_blocks(found->gaps, cut.width, units))
        result.blocks.push_back(std::move(one));
    result.isolated = std::move(isolated);
}

namespace {

// trace: R-CAM-036.C7, R-CAM-036.C14
/** Says when a hole, an opening or the outline of a board does not go through it. */
void say_what_stays(const MilledBoard &board, const Workpiece &piece, Toolpath &result, Units units) {
    std::size_t holes = 0;
    const Wanted *first = nullptr;
    for (const auto &one : result.wanted) {
        if (one.z <= piece.bottom + 0.01 || (one.kind != Wanted::Kind::hole && one.kind != Wanted::Kind::contour && one.kind != Wanted::Kind::room))
            continue;
        if (!first)
            first = &one;
        holes += one.kind == Wanted::Kind::hole ? 1 : 0;
    }
    if (!first)
        return;
    const auto deep = length(piece.top - first->z, units) + " deep, and the board is " + length(board.form.thickness, units) + " thick. ";
    if (holes == 0)
        return warn(result, "The cut goes only " + deep + "It does not go through.");
    warn(result, "The hole at " + place_text(first->at, units) + " is only " + deep + "It does not go through." + (holes > 1 ? " The same goes for " + std::to_string(holes - 1) + " more." : ""));
}

} // namespace

// trace: R-CAM-036.C6, R-CAM-036.C9, R-CAM-036.C15
void check_board(const Shop &shop, const Operation &operation, const Workpiece &piece, const Bit &bit, Toolpath &result) {
    const auto source = board_copper(shop.model, shop.job.body);
    if (!source)
        return;
    const auto units = shop.model.units;
    if (operation.type != "spot" && operation.type != "countersink")
        say_what_stays(*source->board, piece, result, units);
    const auto side = copper_side(*source, piece);
    if (!side.problem.empty()) {
        if (!source->board->top.empty() || !source->board->bottom.empty())
            result.blocks.push_back("Nobody knows whether this cuts into copper. " + side.problem.substr(0, side.problem.find_last_not_of('.') + 1));
        return;
    }
    if (operation.type == "contour") {
        if (const auto edge = near_edge(*source->board, EDGE); !edge.empty()) {
            const auto &one = edge.front();
            const auto at = piece.frame.in_machine(kernel::applied(source->at, {one.at.x, one.at.y, 0}));
            std::string text = "Copper on the " + std::string(one.top ? "top" : "bottom") + " of the board is " + length(one.width, units) + " from the edge at " + place_text({at.x, at.y}, units) + ". The outline should keep " + length(EDGE, units) + " from copper.";
            if (edge.size() > 1)
                text += " " + std::to_string(edge.size() - 1) + (edge.size() == 2 ? " more piece of copper is" : " more pieces of copper are") + " too near.";
            warn(result, std::move(text));
        }
        return;
    }
    for (const bool above : {true, false}) {
        const auto &copper = above ? side.copper : side.below;
        std::vector<std::size_t> nets;
        for (const auto &hole : result.wanted) {
            if (hole.kind != Wanted::Kind::hole)
                continue;
            const double radius = std::max(hole.radius, bit.width() / 2);
            std::vector<std::size_t> cut;
            std::optional<std::size_t> own;
            for (std::size_t i = 0; i < copper.size(); ++i)
                if (const double away = distance_to(copper[i], hole.at); away < radius - 0.02) {
                    cut.push_back(i);
                    if (away <= 0 && !own)
                        own = i;
                }
            if (cut.empty())
                continue;
            if (nets.empty())
                nets = nets_of(copper);
            for (const auto i : cut)
                if (!own || nets[i] != nets[*own]) {
                    result.blocks.push_back("The hole of " + length(2 * radius, units) + " at " + place_text(hole.at, units) + " cuts into copper on the " + (side.top == above ? "top" : "bottom") + " that is not its own pad");
                    break;
                }
        }
    }
}

} // namespace core::cam
