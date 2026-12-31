#include "core/cam/side_export.h"

#include "core/cam/bit.h"
#include "core/cam/depth.h"
#include "core/cam/hole_place.h"
#include "core/cam/remaining.h"
#include "core/cam/toolpath.h"
#include "core/cam/turn.h"
#include "core/cam/v_cut.h"
#include "core/cam/work_parts.h"
#include "core/cutting/contours.h"
#include "core/cutting/writers.h"
#include "core/json_fields.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::cam {

namespace {

using cutting::Piece;
using cutting::Point;

constexpr const char *PINS = "PINS";
constexpr const char *CUT_THROUGH = "OUTLINE-THROUGH";

/** What a layer calls an operation. */
std::string layer_word(const std::string &type) {
    if (type == "v_carve")
        return "V-CARVE";
    std::string word = type == "peck_drill" ? "drill" : type;
    for (char &c : word)
        c = c == '_' ? '-' : c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
    return word;
}

// trace: R-CAM-019.C2
std::string layer_name(const std::string &type, double depth) { return layer_word(type) + "-" + cutting::decimal(std::round(depth * 1000) / 1000) + "MM"; }

/** Colours that tell layers apart: what is cut through is red, pins are green. */
std::string colour_of(const std::string &layer) { return layer == PINS ? "#008000" : layer.ends_with("-THROUGH") ? "#FF0000" : "#0000FF"; }

std::vector<Piece> all_of(const std::vector<Ring> &rings) {
    std::vector<Piece> result;
    for (const auto &ring : rings)
        result.insert(result.end(), ring.begin(), ring.end());
    return result;
}

/** A way round one place, all of it. */
Piece circle(Point at, double radius) { return cutting::arc(at, radius, 0, 2 * std::numbers::pi); }

/** Draws the operations of one setup, one after the other, and stops at the first that it cannot draw. */
class Drawer {
  public:
    Drawer(const Model &model, const Job &job, const Workpiece &piece) : model_(model), job_(job), piece_(piece) {}

    std::string add(const Operation &operation) {
        if (!has_toolpath(operation.type)) {
            drawing_.notes.push_back(operation.name + " is not in the file: a drawing cannot show it.");
            return {};
        }
        const auto target = target_of(*piece_.body, operation.geometry);
        if (operation.geometry.empty() && operation.type != "face")
            return operation.name + ": nothing is chosen to cut.";
        if (!target.problem.empty())
            return operation.name + ": " + target.problem;
        if (operation.type == "countersink")
            return holes(operation, HoleReader(piece_).cones(target.chosen.faces));
        if (is_hole_work(operation.type))
            return holes(operation, HoleReader(piece_).round(target.chosen.faces));
        return rooms(operation, target.chosen);
    }

    std::string pins(std::size_t setup, const Box &blank) {
        std::vector<Piece> pieces;
        for (const auto &hole : holes_in(job_, setup, blank))
            pieces.push_back(circle(hole.at, hole.diameter / 2));
        return pieces.empty() ? std::string() : add_outlines(drawing_.laid, "Pin holes", PINS, std::move(pieces), model_.units);
    }

    SideDrawing take() && { return std::move(drawing_); }

  private:
    std::optional<double> typed_depth(const Operation &operation) const {
        const auto *tool = tool_in(job_, operation.tool);
        return operation.settings.contains("depth") || operation.type == "engrave" ? shown_depth(model_, piece_, operation, tool && tool->bit ? &*tool->bit : nullptr) : std::nullopt;
    }

    /** The shapes that an operation leaves, each on the layer of its depth. */
    std::string rooms(const Operation &operation, Chosen chosen) {
        const bool face = operation.type == "face";
        if (face && chosen.faces.empty())
            chosen.faces = top_faces(piece_);
        const auto room = room_of(operation, piece_, chosen, 0);
        if (!room.problem.empty())
            return operation.name + ": " + room.problem;
        for (const auto &floor : room.floors) {
            std::vector<Ring> rings;
            if (face) // the whole blank is made lower
                rings = {{cutting::line(piece_.block.low, {piece_.block.high.x, piece_.block.low.y}), cutting::line({piece_.block.high.x, piece_.block.low.y}, piece_.block.high),
                          cutting::line(piece_.block.high, {piece_.block.low.x, piece_.block.high.y}), cutting::line({piece_.block.low.x, piece_.block.high.y}, piece_.block.low)}};
            else if (floor.along.empty())
                rings = floor.room.rings();
            else
                for (const auto &[ring, side] : floor.along)
                    rings.push_back(floor.room.rings()[ring]);
            const double depth = operation.type == "engrave" ? typed_depth(operation).value_or(piece_.blank_top - floor.z) : piece_.blank_top - floor.z;
            if (auto problem = add_outlines(drawing_.laid, operation.name, floor.through ? CUT_THROUGH : layer_name(operation.type, depth), all_of(rings), model_.units); !problem.empty())
                return problem;
        }
        return {};
    }

    template <class Hole> std::string holes(const Operation &operation, HolesFound<Hole> found) {
        if (!found.problem.empty())
            return operation.name + ": " + found.problem;
        for (const auto &hole : found.holes) {
            double z = 0;
            bool through = false;
            if constexpr (requires { hole.apex; }) {
                z = hole.bottom;
                through = hole.through && hole.bottom <= piece_.blank_bottom + 1e-6 && operation.type != "spot";
            } else {
                z = hole.surface - (hole.radius - hole.under) / Cone{.angle = hole.angle}.slope();
            }
            const auto typed = typed_depth(operation);
            const double depth = typed.value_or(piece_.blank_top - z);
            through = through && depth >= piece_.blank_top - piece_.blank_bottom - 1e-6;
            const auto layer = through ? layer_word(operation.type) + "-THROUGH" : layer_name(operation.type, depth);
            if (auto problem = add_outlines(drawing_.laid, operation.name, layer, {circle(hole.at, hole.radius)}, model_.units); !problem.empty())
                return problem;
        }
        return {};
    }

    const Model &model_;
    const Job &job_;
    const Workpiece &piece_;
    SideDrawing drawing_;
};

} // namespace

std::string add_outlines(cutting::Laid &laid, const std::string &operation, const std::string &layer, std::vector<Piece> pieces, Units units) {
    const auto flat = cutting::arrange(std::move(pieces));
    const auto length = [&](double mm) { return stock::length_text(std::round(mm * 1000) / 1000, units == Units::mm ? units : Units::inch_decimals); };
    const auto place_text = [&](Point at) { return length(at.x) + " to the right and " + length(at.y) + " to the back of the zero"; };
    for (const auto &contour : flat.contours) {
        if (contour.closed)
            continue;
        const auto gap = std::ranges::find_if(flat.gaps, [&](const cutting::Gap &one) { return one.size > cutting::JOINED; });
        const Point at = gap == flat.gaps.end() ? contour.pieces.front().from : gap->from;
        const double size = gap == flat.gaps.end() ? std::hypot(contour.pieces.back().to.x - at.x, contour.pieces.back().to.y - at.y) : gap->size;
        return operation + ": its outline is open by " + length(size) + " at " + place_text(at) + ". Close it in the sketch first.";
    }
    for (const auto &contour : flat.contours) {
        laid.contours.push_back(contour);
        laid.operations.push_back(cutting::Operation::cut);
        laid.own.push_back({.name = layer, .colour = colour_of(layer), .width = 0.1});
    }
    return {};
}

// trace: R-CAM-019.C1, R-CAM-019.C3
SideDrawing side_drawing(const Model &model, const Job &job, const Setup &setup, const Workpiece &piece) {
    Drawer side(model, job, piece);
    const auto placed = place(model, job.body, job.blank);
    if (!placed.problem.empty())
        return {.problem = placed.problem};
    if (auto problem = side.pins(place_of(job, setup.id), *placed.blank); !problem.empty())
        return {.problem = std::move(problem)};
    for (const auto &operation : setup.operations)
        if (operation.on && operation.type != "pin_holes")
            if (auto problem = side.add(operation); !problem.empty())
                return {.problem = std::move(problem)};
    auto result = std::move(side).take();
    if (result.laid.contours.empty())
        return {.problem = "Setup " + setup.name + " cuts nothing yet. Add an operation first."};
    cutting::Box box;
    for (const auto &contour : result.laid.contours)
        for (const auto &one : contour.pieces) {
            const auto around = cutting::box_of(one);
            box.add(around.low);
            box.add(around.high);
        }
    result.laid.low = box.low;
    result.laid.width = box.width();
    result.laid.height = box.height();
    return result;
}

json::Value side_export(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto refused = [](std::string why) { return json::Value{json::Object{{"refused", {std::move(why)}}}}; };
    const auto wanted = json_fields::text_of(args, "job");
    const auto found = std::ranges::find_if(model.jobs, [&](const auto &one) { return one->id == wanted; });
    const auto place_in_job = found == model.jobs.end() ? 0 : place_of(**found, json_fields::text_of(args, "setup"));
    if (found == model.jobs.end() || place_in_job == (*found)->setups.size())
        return refused("This setup is not there any more.");
    const auto &job = **found;
    const auto &setup = job.setups[place_in_job];
    const auto placed = place(model, job.body, job.blank);
    const auto piece = placed.problem.empty() ? workpiece_in(model, job, setup, stop) : std::nullopt;
    if (stop())
        return {json::Object{{"stopped", {true}}}};
    if (!piece)
        return refused(placed.problem.empty() ? "The body of this job cannot be built now. Repair it first." : placed.problem);
    auto drawing = side_drawing(model, job, setup, *piece);
    if (!drawing.problem.empty())
        return refused(std::move(drawing.problem));
    const bool svg = json_fields::text_of(args, "format") == "svg";
    json::Array layers, notes;
    std::vector<std::string> names;
    for (const auto &layer : drawing.laid.own)
        if (std::ranges::find(names, layer.name) == names.end()) {
            names.push_back(layer.name);
            layers.push_back({layer.name});
        }
    for (auto &note : drawing.notes)
        notes.push_back({std::move(note)});
    auto file = svg ? cutting::svg_text(drawing.laid, {}) : cutting::dxf_text(drawing.laid, {}, cutting::DxfVersion::r2000, true);
    return {json::Object{{"text", {std::move(file)}}, {"layers", {std::move(layers)}}, {"notes", {std::move(notes)}}}};
}

} // namespace core::cam
