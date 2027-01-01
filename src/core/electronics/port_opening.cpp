#include "core/electronics/port_opening.h"

#include "core/eval/model_steps.h"

#include <array>
#include <cmath>
#include <string>
#include <utility>

namespace core::electronics {

using features::joint::Piece;

CasePort::State state_of(const CarrierPort &port, double gap) {
    using State = CasePort::State;
    return gap > PORT_REACH + 1e-6 ? State::away : port.up ? State::opening : State::unknown;
}

Piece port_piece(const CarrierPort &port, double from, double to, double width, double height) {
    return {.part = "port-" + port.id,
            .from = {port.at.x + port.out.x * from, port.at.y + port.out.y * from, *port.up},
            .to = {port.at.x + port.out.x * to, port.at.y + port.out.y * to, *port.up},
            .u = {-port.out.y, port.out.x, 0},
            .v = {0, 0, 1},
            .wide = width,
            .high = height};
}

Piece port_piece(const CarrierPort &port, double from, double to) { return port_piece(port, from, to, port.width + 2 * PORT_ROOM, port.height + 2 * PORT_ROOM); }

Piece notch_piece(const CarrierPort &port, double from, double to) {
    auto disc = port_piece(port, from, to, 2 * NOTCH, NOTCH);
    disc.part = "notch-" + port.id;
    disc.round = true;
    if (*port.up < 0) { // below the board
        disc.u = {port.out.y, -port.out.x, 0};
        disc.v = {0, 0, -1};
    }
    return disc;
}

kernel::Result<features::Named> notch_of(const Piece &piece, const std::string &step) {
    const double r = piece.wide / 2, length = std::hypot(piece.to.x - piece.from.x, piece.to.y - piece.from.y, piece.to.z - piece.from.z);
    features::Region region;
    region.name = piece.part;
    region.profile.outer = {kernel::Line{{-r, 0}, {r, 0}}, kernel::Arc{{r, 0}, {0, r}, {-r, 0}}};
    region.profile.plane = {.origin = piece.from, .x_axis = piece.u, .normal = {(piece.to.x - piece.from.x) / length, (piece.to.y - piece.from.y) / length, (piece.to.z - piece.from.z) / length}};
    region.pieces = {{piece.part + "-flat", piece.part}};
    return features::extrude({region}, {.distance = length}, step);
}

json::Value port_json(const CarrierPort &port, const CasePort &made, const kernel::Motion &at, double out) {
    using State = CasePort::State;
    const std::string state = made.state == State::opening ? "opening" : made.state == State::away ? "far" : made.state == State::unknown ? "unknown" : "none";
    json::Object row{{"id", {port.id}}, {"name", {port.name}}, {"on", {made.on}}, {"notch", {made.notch}}, {"card", {port.card}}, {"state", {state}}};
    if (made.state != State::none)
        row.emplace("gap", json::Value{made.facing.gap});
    if (made.state == State::opening) {
        const double wide = port.width + 2 * PORT_ROOM, high = port.height + 2 * PORT_ROOM;
        row.emplace("width", json::Value{wide});
        row.emplace("height", json::Value{high});
        json::Array corners;
        for (const auto &[a, b] : {std::array{1, 1}, {-1, 1}, {-1, -1}, {1, -1}}) {
            const double along = a * wide / 2;
            const auto there = kernel::applied(at, {port.at.x + port.out.x * out - port.out.y * along, port.at.y + port.out.y * out + port.out.x * along, *port.up + b * high / 2});
            corners.push_back(eval::model_steps::numbers({there.x, there.y, there.z}));
        }
        row.emplace("corners", json::Value{std::move(corners)});
    }
    return {std::move(row)};
}

} // namespace core::electronics
