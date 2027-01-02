/**
 * The views `board_import`, what the files of the layers hold before a board is made from them, and `board_milling`, what the
 * isolations of a job do to its copper: how much they clear, which gaps are too narrow and what would get into them.
 */
#include "core/cam/board_commands.h"
#include "core/cam/board_job.h"
#include "core/cam/board_layers.h"
#include "core/cam/board_lines.h"
#include "core/cam/choice.h"
#include "core/cam/copper.h"
#include "core/cam/milled_board.h"
#include "core/cam/places_json.h"
#include "core/cam/project_board.h"
#include "core/cam/remaining.h"
#include "core/cutting/pieces.h"
#include "core/document.h"
#include "core/json_fields.h"
#include "core/session.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {
namespace {

using Stop = std::function<bool()>;

json::Value text(std::string value) { return {std::move(value)}; }

json::Value note_json(const LayerNote &note) {
    json::Object result{{"layer", text(note.layer)}, {"text", text(note.text)}, {"needsUnit", {note.needs_unit}}};
    if (note.at)
        result.emplace("at", json::Value{json::Object{{"x", {note.at->x}}, {"y", {note.at->y}}}});
    if (note.needs_lines)
        result.emplace("needsLines", json::Value{true});
    if (!note.lines.empty())
        result.emplace("lines", text(note.lines));
    return {std::move(result)};
}

std::string counted(std::size_t count, const char *one, const char *many) { return std::to_string(count) + " " + (count == 1 ? one : many); }

/** What copper there is, such as `21 nets on the top`. */
std::string copper_text(const MilledBoard &board) {
    const auto nets = [](const Copper &copper) {
        const auto all = nets_of(copper);
        return all.empty() ? 0 : *std::ranges::max_element(all) + 1;
    };
    std::string result;
    if (!board.top.empty())
        result = counted(nets(board.top), "piece of copper on the top", "pieces of copper on the top");
    if (!board.bottom.empty())
        result += (result.empty() ? "" : ", ") + counted(nets(board.bottom), "on the bottom", "on the bottom");
    if (board.top.empty())
        result = counted(nets(board.bottom), "piece of copper on the bottom", "pieces of copper on the bottom");
    return result;
}

/** One side of a board as lines for a picture, seen from above: the edge, the holes and around the copper. */
// trace: R-CAM-035.C13
json::Array picture_of(const MilledBoard &board, const Copper &copper) {
    json::Array lines;
    const auto add = [&](const auto &points, double x, double y) {
        json::Array line;
        for (const auto &point : points)
            line.push_back({json::Array{{point.x + x}, {point.y + y}}});
        if (!line.empty())
            line.push_back(line.front());
        lines.push_back({json::Object{{"open", {false}}, {"points", {std::move(line)}}}});
    };
    add(board.form.shape.outer.corners, 0, 0);
    for (const auto &rim : board.form.shape.cut_outs)
        add(rim.corners, 0, 0);
    for (const auto &hole : board.form.holes) {
        constexpr int CORNERS = 24;
        std::vector<cutting::Point> circle;
        for (int i = 0; i < CORNERS; ++i)
            circle.push_back(cutting::Point{std::cos(i * 2 * std::numbers::pi / CORNERS), std::sin(i * 2 * std::numbers::pi / CORNERS)} * hole.shape.radius);
        for (const auto &at : hole.shape.core)
            add(circle, at.x, at.y);
    }
    if (const auto ways = around(copper, 0.01))
        for (const auto &ring : ways->rings)
            add(cutting::trace(ring, 0.05), 0, 0);
    return lines;
}

json::Value board_import(const Model &model, const json::Value &args, const Stop & /*stop*/) {
    auto layers = layers_in(*args.member("args"));
    recall_lines(model, layers);
    const auto read = import_board(layers, model.units);
    if (const auto *problem = std::get_if<LayerNote>(&read))
        return {json::Object{{"problem", note_json(*problem)}}};
    const auto &[board, notes, chosen] = std::get<ImportedBoard>(read);
    json::Array said, holes;
    for (const auto &note : notes)
        said.push_back(note_json(note));
    for (const auto &[diameter, count] : hole_sizes(board))
        holes.push_back({json::Object{{"diameter", {diameter}}, {"count", {static_cast<double>(count)}}, {"text", text(std::to_string(count) + " × " + fine_length(diameter, model.units))}}});
    const auto &shape = board.form.shape;
    return {json::Object{{"width", {shape.width}},
                         {"height", {shape.height}},
                         {"size", text(stock::length_text(shape.width, model.units) + " × " + stock::length_text(shape.height, model.units))},
                         {"copper", text(copper_text(board))},
                         {"holes", {std::move(holes)}},
                         {"notes", {std::move(said)}},
                         {"side", text(board.bottom.empty() ? "top" : "bottom")},
                         {"lines", {picture_of(board, board.bottom.empty() ? board.top : board.bottom)}}}};
}

// trace: R-CAM-035.C9
json::Value offer_json(const FinerCut &finer, Units units) {
    json::Object result{{"width", {finer.width}}};
    const auto wide = fine_length(finer.width, units);
    if (finer.bit) {
        result.emplace("bit", to_json(*finer.bit));
        result.emplace("text", text("Use " + finer.bit->name + ": it cuts " + wide + " wide"));
    } else {
        result.emplace("depth", json::Value{*finer.depth});
        result.emplace("text", text("Go only " + fine_length(*finer.depth, units) + " deep: the bit then cuts " + wide + " wide"));
    }
    return {std::move(result)};
}

// trace: R-CAM-035.C6
json::Value isolation_json(const Model &model, const Job &job, const Setup &setup, const Operation &operation, const BoardCopper &source, const std::vector<Bit> &bits) {
    const auto units = model.units;
    const auto isolation = isolation_in(operation.settings);
    json::Object result{{"operation", text(operation.id)}, {"setup", text(setup.id)}, {"depth", {isolation.depth}}, {"passes", {static_cast<double>(isolation.passes)}}, {"overlap", {isolation.overlap}}};
    const auto with = [&](std::string problem) {
        result.insert_or_assign("problem", text(std::move(problem)));
        return json::Value{std::move(result)};
    };
    const auto piece = workpiece_in(model, job, setup);
    if (!piece)
        return with("The board cannot be built or placed in its blank now. Repair it first.");
    const auto side = copper_side(source, *piece);
    result.emplace("side", text(side.top ? "top" : "bottom"));
    if (!side.problem.empty())
        return with(side.problem);
    if (auto problem = isolation_problem(isolation, source.board->copper, setup.height_map.on, units); !problem.empty())
        return with(std::move(problem));
    const auto *tool = tool_in(job, operation.tool);
    if (!tool || !tool->bit)
        return with("Choose a V-bit for the copper.");
    const auto cut = isolation_width(*tool->bit, isolation.depth, units);
    if (!cut.problem.empty())
        return with(cut.problem);
    const auto wide = fine_length(cut.width, units);
    result.emplace("width", json::Value{cut.width});
    result.emplace("widthText", text(wide));
    const double clears = cleared(cut.width, isolation.passes, isolation.overlap);
    result.emplace("clears", json::Value{clears});
    result.emplace("summary", text(counted(static_cast<std::size_t>(isolation.passes), "pass", "passes") + " · clears " + fine_length(clears, units)));
    const auto found = isolating(side.copper, cut.width, 1, isolation.overlap);
    if (!found.problem.empty())
        return with(found.problem);
    json::Array gaps;
    for (const auto &gap : found.gaps)
        gaps.push_back({json::Object{{"at", vector_json(piece->frame.in_model({gap.at.x, gap.at.y, piece->top}))},
                                     {"width", {gap.width}},
                                     {"text", text(fine_length(gap.width, units) + " wide, the bit cuts " + wide)}}});
    if (!gaps.empty()) {
        json::Array said;
        for (const auto &one : gap_blocks(found.gaps, cut.width, units))
            said.push_back(text(one + "."));
        result.emplace("gapWarnings", json::Value{std::move(said)});
        result.emplace("gapsText", text(gaps.size() == 1 ? "1 gap is narrower than the bit's " + wide + " cut" : std::to_string(gaps.size()) + " gaps are narrower than the bit's " + wide + " cut"));
        if (const auto finer = finer_cut(bits, &*tool->bit, isolation.depth, found.gaps.front().width, source.board->copper, units))
            result.emplace("offer", offer_json(*finer, units));
    }
    result.emplace("gaps", json::Value{std::move(gaps)});
    return {std::move(result)};
}

// trace: R-CAM-036.C4
/** What a drilling without a bit needs: the size of its holes, and the nearest drill that there is. */
std::string missing_drill(const Operation &operation, const std::vector<Bit> &bits, Units units) {
    const auto *given = json::Value{operation.need}.member("hole") ? &operation.need.at("hole") : nullptr;
    const auto *hole = given ? given->as<double>() : nullptr;
    if (operation.type != "drill" || !operation.tool.empty() || !hole)
        return {};
    const auto *nearest = nearest_drill(bits, *hole);
    const auto size = fine_length(*hole, units);
    return "The holes of " + size + " need a bit. " + (nearest ? "The nearest drill in the library is " + fine_length(nearest->width(), units) + ", " + nearest->name + "." : "There is no drill in the library.");
}

json::Value board_milling(const Model &model, const json::Value &args, const Stop &stop) {
    const auto id = json_fields::text_of(args, "job");
    const auto found = std::ranges::find_if(model.jobs, [&](const auto &one) { return one->id == id; });
    const auto source = found == model.jobs.end() ? std::nullopt : board_copper(model, (*found)->body);
    const auto state = found == model.jobs.end() ? BoardState::none : board_state(model, **found);
    json::Object result{{"board", {source.has_value()}}};
    if (state != BoardState::none) {
        result.emplace("state", text(state == BoardState::current ? "current" : state == BoardState::gone ? "gone" : "out_of_date"));
        result.emplace("stateText", text(board_state_text(state)));
        if (const auto *layout = layout_of_body(model, (*found)->body))
            result.emplace("layout", text(layout->id));
    }
    if (!source || !source->board) {
        result.insert_or_assign("board", json::Value{state != BoardState::none});
        if (source)
            result.emplace("problem", text(source->problem));
        return {std::move(result)};
    }
    const auto &job = **found;
    const auto bits = library_in(args);
    json::Array isolations, drills;
    for (const auto &setup : job.setups)
        for (const auto &operation : setup.operations) {
            if (stop())
                return {json::Object{{"stopped", {true}}}};
            if (operation.type == ISOLATE)
                isolations.push_back(isolation_json(model, job, setup, operation, *source, bits));
            else if (auto missing = missing_drill(operation, bits, model.units); !missing.empty())
                drills.push_back({json::Object{{"operation", text(operation.id)}, {"text", text(std::move(missing))}}});
        }
    result.emplace("copper", text(copper_text(*source->board)));
    result.emplace("thickness", json::Value{source->board->copper});
    result.emplace("isolations", json::Value{std::move(isolations)});
    result.emplace("drills", json::Value{std::move(drills)});
    if (auto left = left_json(model, job, *source, true); !left.empty())
        result.emplace("left", json::Value{std::move(left)});
    return {std::move(result)};
}

template <json::Value (*read)(const Model &, const json::Value &, const Stop &)> json::Value beside(const Session &session, const json::Value &args) {
    return read(*session.document().snapshot(), args, [] { return false; });
}

} // namespace

std::vector<NamedView> board_views() { return {{"board_import", &beside<&board_import>}, {"board_milling", &beside<&board_milling>, true}, {"mill_board", &beside<&mill_board_view>, true}}; }

std::vector<ApartView> board_apart_views() { return {{"board_import", &board_import}, {"board_milling", &board_milling}, {"mill_board", &mill_board_view}}; }

} // namespace core::cam
