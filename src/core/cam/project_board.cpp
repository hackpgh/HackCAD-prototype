#include "core/cam/project_board.h"

#include "core/artwork/outlines.h"
#include "core/attach/part_name.h"
#include "core/cam/isolate.h"
#include "core/cam/placement.h"
#include "core/cam/remaining.h"
#include "core/cam/workpiece.h"
#include "core/electronics/board_form.h"
#include "core/electronics/boards.h"
#include "core/electronics/copper.h"
#include "core/electronics/placed.h"
#include "core/electronics/rules.h"
#include "core/eval/key.h"
#include "core/eval/plan.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {
namespace {

using electronics::Flat;

/** The step that is the body of a board of the project; null for every other body, and for one that is switched off. */
const Feature *board_step(const Model &model, std::string_view body) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->id == body)
                return feature->type == PROJECT_BOARD && !feature->suppressed ? feature.get() : nullptr;
    return nullptr;
}

std::string layout_in(const Feature &feature) {
    const auto found = feature.params.find("layout");
    const auto *id = found == feature.params.end() ? nullptr : found->second.as<std::string>();
    return id ? *id : std::string();
}

CopperShape shape_of(const Flat &flat, const std::string &net) {
    CopperShape shape{.lines = {{}}, .radius = flat.radius, .area = flat.core.size() > 2, .net = net};
    for (const auto &point : flat.core)
        shape.lines.front().push_back({point.x, point.y});
    return shape;
}

/** Collects numbers and names for a key. Lengths are rounded, so that two computers and a saved file agree about them. */
class Revision {
  public:
    void add(double length) { hash_.add(static_cast<std::uint64_t>(std::llround(length * 1e5))); }
    void add(std::string_view name) { hash_.add(name); }
    void add(std::size_t count) { hash_.add(static_cast<std::uint64_t>(count)); }
    void add(const std::vector<kernel::Point2> &points) {
        add(points.size());
        for (const auto &point : points) {
            add(point.x);
            add(point.y);
        }
    }
    void add(const Flat &flat) {
        add(flat.core);
        add(flat.radius);
    }
    void add(const electronics::Rim &rim) {
        add(rim.corners);
        for (const auto &name : rim.names)
            add(std::string_view(name));
    }
    [[nodiscard]] std::string text() const { return eval::text_of(hash_.key()); }

  private:
    eval::Hasher hash_;
};

/** The names of the faces that the operations of a job cut that are switched on; of an edge the names of both its faces. */
std::vector<std::string> cut_paths(const Job &job) {
    std::vector<std::string> paths;
    for (const auto &setup : job.setups)
        for (const auto &operation : setup.operations)
            for (const auto &one : operation.on && operation.type != "spot" ? operation.geometry : json::Array{})
                for (const char *kind : {"face", "edge"})
                    if (const auto name = attach::part_name_from(one.member(kind)))
                        paths.push_back(name->path);
    return paths;
}

} // namespace

const electronics::Layout *layout_of_body(const Model &model, std::string_view body) {
    const auto *step = board_step(model, body);
    return step ? electronics::layout_named(model, layout_in(*step)) : nullptr;
}

std::string body_of_layout(const Model &model, std::string_view layout) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->type == PROJECT_BOARD && !feature->suppressed && layout_in(*feature) == layout)
                return feature->id;
    return {};
}

// trace: R-ELEC-016.C1, R-ELEC-016.C2, R-CAM-035.C1
std::variant<std::shared_ptr<const MilledBoard>, Refusal> milled_board_of(const Model &model, const electronics::Layout &layout) {
    auto form = electronics::form_of(model, layout);
    if (auto *refused = std::get_if<Refusal>(&form))
        return std::move(*refused);
    MilledBoard board{.form = std::get<electronics::BoardForm>(std::move(form))};
    board.form.bodies.clear();
    board.form.shape.outer.corners = artwork::points_of(board.form.shape.outer.line, 128); // finer than for drawing: distances are measured to them
    for (auto &rim : board.form.shape.cut_outs)
        rim.corners = artwork::points_of(rim.line, 128);
    for (const auto &piece : electronics::copper_of(layout, electronics::placed_parts(model, layout)))
        for (const auto &flat : piece.shapes) {
            if (flat.core.empty())
                continue;
            if (piece.top)
                board.top.push_back(shape_of(flat, piece.net));
            if (piece.bottom)
                board.bottom.push_back(shape_of(flat, piece.net));
        }
    return std::make_shared<const MilledBoard>(std::move(board));
}

std::optional<BoardCopper> project_copper(const Model &model, const std::string &body) {
    const auto *layout = layout_of_body(model, body);
    if (!layout)
        return {};
    auto made = milled_board_of(model, *layout);
    if (std::holds_alternative<Refusal>(made))
        return {};
    BoardCopper result{.board = std::get<std::shared_ptr<const MilledBoard>>(std::move(made)), .at = {}};
    result.problem = linked_problem(*layout);
    if (!result.problem.empty())
        return result;
    const auto plan = eval::plan_of(model);
    if (const auto *built = eval::body_in(plan, body); built && built->steps.size() > 1)
        result.problem = "The body of this board was changed or moved in Model, so nobody knows where its copper is. Change the outline and the holes on the board itself.";
    return result;
}

// trace: R-ELEC-016.C1, R-ELEC-016.C8
std::string board_revision(const Model &model, const std::string &body) {
    const auto *layout = layout_of_body(model, body);
    if (!layout)
        return {};
    Revision hash;
    const auto form = electronics::form_of(model, *layout);
    if (const auto *refused = std::get_if<Refusal>(&form)) {
        hash.add(std::string_view(refused->reason));
        return hash.text();
    }
    const auto &made = std::get<electronics::BoardForm>(form);
    hash.add(made.shape.outer);
    hash.add(made.shape.cut_outs.size());
    for (const auto &rim : made.shape.cut_outs)
        hash.add(rim);
    hash.add(made.thickness);
    hash.add(made.holes.size());
    for (const auto &hole : made.holes) {
        hash.add(std::string_view(hole.name));
        hash.add(hole.shape);
    }
    for (const auto &piece : electronics::copper_of(*layout, electronics::placed_parts(model, *layout))) {
        hash.add(std::string_view(piece.net));
        hash.add(static_cast<std::size_t>((piece.top ? 1 : 0) + (piece.bottom ? 2 : 0)));
        hash.add(piece.shapes.size());
        for (const auto &flat : piece.shapes)
            hash.add(flat);
    }
    const auto rules = electronics::rules_of(layout->board);
    for (const double length : {rules.cut, rules.width, rules.clearance})
        hash.add(length);
    if (const auto &bit = layout->board.bit) {
        hash.add(static_cast<std::size_t>(bit->pointed ? 1 : 2));
        for (const double length : {bit->angle, bit->tip, bit->diameter, bit->depth})
            hash.add(length);
    }
    return hash.text();
}

// trace: R-ELEC-016.C10
std::string linked_problem(const electronics::Layout &layout) {
    if (!layout.board.link)
        return {};
    return "This board is linked from a file, and HackCAD does not know its copper. To mill it, export its copper, holes and outline as SVG or DXF, then choose Import copper layers.";
}

// trace: R-ELEC-016.C8, R-CAM-038.C6
BoardState board_state(const Model &model, const Job &job) {
    if (const auto *layout = layout_of_body(model, job.body); layout && layout->board.link)
        return BoardState::none; // an ordinary job of its body; post_rules.cpp says why it gives no file
    if (const auto now = board_revision(model, job.body); !now.empty())
        return now == job.board_revision ? BoardState::current : BoardState::out_of_date;
    return job.board_revision.empty() ? BoardState::none : BoardState::gone;
}

std::string board_state_text(BoardState state) {
    switch (state) {
    case BoardState::out_of_date:
        return "The milling job is older than the board. Update the job first.";
    case BoardState::gone:
        return "The board of this job was deleted. Choose another board.";
    default:
        return {};
    }
}

std::vector<LeftOut> unknown_copper(const Model &model, const electronics::Layout &layout) {
    std::vector<LeftOut> result;
    for (const auto &one : layout.placements)
        if (one.spot && !electronics::placed_part(model, one))
            result.push_back({.text = one.part + " has no footprint, so its pads and holes are not milled.", .at = cutting::Point{one.spot->at.x, one.spot->at.y}});
    for (const auto &trace : layout.board.traces)
        if (trace.points.size() == 1)
            result.push_back({.text = "A trace has only one point and is not milled.", .at = cutting::Point{trace.points.front().x, trace.points.front().y}});
    return result;
}

std::vector<LeftOut> not_made(const Model &model, const Job &job, const BoardCopper &source) {
    std::vector<LeftOut> result;
    const auto &board = *source.board;
    const auto paths = cut_paths(job);
    const auto is_cut = [&](const std::string &name) {
        const auto path = job.body + "/" + name + "/side";
        return std::ranges::any_of(paths, [&](const std::string &one) { return one.find(path) != std::string::npos; });
    };
    const auto rim_is_cut = [&](const electronics::Rim &rim) { return std::ranges::any_of(rim.names, is_cut); };
    for (const auto &hole : board.form.holes) {
        const auto &core = hole.shape.core;
        const bool round = core.size() == 1;
        if (core.empty() || (round ? is_cut(hole.name) : std::ranges::any_of(std::vector{1, 2, 3, 4}, [&](int side) { return is_cut(hole.name + "-" + std::to_string(side)); })))
            continue;
        cutting::Point middle;
        for (const auto &point : core)
            middle = middle + cutting::Point{point.x, point.y} * (1.0 / static_cast<double>(core.size()));
        result.push_back({.text = (round ? "No operation drills the hole of " + fine_length(hole.shape.radius * 2, model.units) : "No operation cuts the slot " + fine_length(hole.shape.radius * 2, model.units) + " wide") + " (" + hole.name + ").", .at = middle});
    }
    const auto first = [](const electronics::Rim &rim) { return rim.corners.empty() ? std::optional<cutting::Point>() : cutting::Point{rim.corners.front().x, rim.corners.front().y}; };
    for (const auto &rim : board.form.shape.cut_outs)
        if (!rim_is_cut(rim))
            result.push_back({.text = "No operation cuts this cut-out.", .at = first(rim)});
    if (!rim_is_cut(board.form.shape.outer))
        result.push_back({.text = "No operation cuts the outline of the board.", .at = first(board.form.shape.outer)});
    bool top = false, bottom = false;
    for (const auto &setup : job.setups)
        if (std::ranges::any_of(setup.operations, [](const Operation &one) { return one.on && one.type == ISOLATE; }))
            if (const auto piece = workpiece_in(model, job, setup))
                (copper_side(source, *piece).top ? top : bottom) = true;
    const auto side = [&](const Copper &copper, bool isolated, const char *name) {
        if (!copper.empty() && !isolated)
            result.push_back({.text = std::string("No operation isolates the copper on the ") + name + ".", .at = copper.front().lines.front().front()});
    };
    side(board.top, top, "top");
    side(board.bottom, bottom, "bottom");
    return result;
}

} // namespace core::cam
