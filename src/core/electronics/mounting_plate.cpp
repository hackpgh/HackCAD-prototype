#include "core/electronics/mounting_plate.h"

#include "core/electronics/standoffs.h"
#include "core/eval/model_steps.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using eval::model_steps::numbers;
using eval::model_steps::numbers_of;
using features::joint::Piece;
using kernel::Vec3;

constexpr double NEARLY = 1e-6;
constexpr double LEAST_STANDOFF = 1;
constexpr double FLOOR = 1; ///< What stays under a hole that goes on into the plate, in mm.

std::optional<double> number(const json::Object &from, std::string_view name) {
    const auto found = from.find(name);
    const auto *value = found == from.end() ? nullptr : found->second.as<double>();
    return value ? std::optional(*value) : std::nullopt;
}

Vec3 on(const Module &module, const kernel::Point2 &at, double z) {
    const auto placed = kernel::applied(module.at, {at.x, at.y, 0});
    return {placed.x, placed.y, z};
}

/** The height of the lower face of a module at its standoffs. */
double seat_of(const Module &module) { return module.at.shift.z + module.seat(); }

Piece round_piece(std::string part, const Vec3 &from, double z, double size) {
    return {.part = std::move(part), .from = from, .to = {from.x, from.y, z}, .u = {1, 0, 0}, .v = {0, 1, 0}, .wide = size, .high = size, .round = true};
}

/** A block along the sides of a module. */
Piece block(std::string part, const Module &module, const Vec3 &from, double z, double wide, double high) {
    return {.part = std::move(part),
            .from = from,
            .to = {from.x, from.y, z},
            .u = kernel::turned_by(module.at, {1, 0, 0}),
            .v = kernel::turned_by(module.at, {0, 1, 0}),
            .wide = wide,
            .high = high};
}

bool on_corners(const Module &module) { return module.holes.empty(); }

} // namespace

std::size_t stands_of(const Module &module) { return on_corners(module) ? 4 : module.holes.size(); }

Box MountingPlate::smallest() const {
    std::vector<Box> boxes;
    for (const auto &module : modules)
        boxes.push_back(covered(module));
    auto all = around(boxes);
    all.low = {all.low.x - PLATE_MARGIN, all.low.y - PLATE_MARGIN};
    all.high = {all.high.x + PLATE_MARGIN, all.high.y + PLATE_MARGIN};
    return all;
}

Box MountingPlate::box() const {
    auto all = smallest();
    const auto grown = [](double &low, double &high, const std::optional<double> &size) {
        if (!size)
            return;
        const double middle = (low + high) / 2;
        low = middle - *size / 2;
        high = middle + *size / 2;
    };
    grown(all.low.x, all.high.x, length);
    grown(all.low.y, all.high.y, width);
    return all;
}

double MountingPlate::rise(const Module &module) const { return top() + standoff - seat_of(module); }

std::variant<MountingPlate, Refusal> read_plate(const Model &model, const Feature &feature) {
    MountingPlate plate;
    plate.feature = feature.id;
    plate.name = feature.name;
    plate.thickness = number(feature.params, "thickness").value_or(PLATE_THICKNESS);
    plate.standoff = number(feature.params, "standoff").value_or(STANDOFF);
    plate.spacing = number(feature.params, "spacing").value_or(PLATE_SPACING);
    plate.z = number(feature.params, "z").value_or(0);
    plate.length = number(feature.params, "length");
    plate.width = number(feature.params, "width");
    if (const auto *fixing = eval::model_steps::text_of(feature.params, "fixing"))
        plate.inserts = *fixing != "screw";
    const auto listed = feature.params.find("modules");
    const auto *ids = listed == feature.params.end() ? nullptr : listed->second.as<json::Array>();
    if (!ids || ids->empty())
        return Refusal{NO_MODULES};
    for (const auto &id : *ids) {
        const auto *name = id.as<std::string>();
        const auto *step = name ? step_named(model, *name) : nullptr;
        auto module = step && !step->suppressed ? module_of(model, *step) : std::nullopt;
        if (!module)
            return Refusal{"A module that this plate holds is not in the project any longer. Edit the plate and choose its modules again."};
        if (std::ranges::any_of(plate.modules, [&](const auto &one) { return one.feature == module->feature; }))
            continue;
        if (module->joined)
            return Refusal{module->name + " sits on another body already. Insert it as Part, beside that body, to put it on a plate."};
        if (!module->upright())
            return Refusal{module->name + " does not lie flat with its parts upward, so a plate cannot carry it."};
        plate.modules.push_back(std::move(*module));
    }
    return plate;
}

std::optional<Refusal> refused(const MountingPlate &plate, Units units) {
    if (!(plate.thickness > 0) || plate.standoff < LEAST_STANDOFF || plate.spacing < 0)
        return Refusal{"The thickness of a plate is more than 0, its standoffs are at least 1 mm high, and the spacing is 0 or more."};
    const auto least = plate.smallest();
    if ((plate.length && *plate.length < least.length() - NEARLY) || (plate.width && *plate.width < least.width() - NEARLY)) {
        auto length = stock::length_text(least.length(), units);
        if (const auto end = length.rfind(" mm"); end != std::string::npos)
            length.resize(end); // the unit stands once, at the end
        return Refusal{"The modules need at least " + length + " \xC3\x97 " + stock::length_text(least.width(), units) + "."};
    }
    for (const auto &module : plate.modules) {
        const double room = seat_of(module) - plate.top();
        if (room < LEAST_STANDOFF - NEARLY)
            return Refusal{module.name + " is not at least 1 mm above the plate. Edit the plate to put it back on its standoffs."};
        if (room < module.below - NEARLY)
            return Refusal{"The parts under " + module.name + " reach " + stock::length_text(module.below, units) + " down. Its standoffs have to be at least as high."};
    }
    return std::nullopt;
}

std::optional<MountingPlate> plate_of(const Model &model, const Feature &feature) {
    if (feature.type != MOUNTING_PLATE)
        return std::nullopt;
    auto read = read_plate(model, feature);
    auto *plate = std::get_if<MountingPlate>(&read);
    if (!plate || refused(*plate, model.units))
        return std::nullopt;
    return std::move(*plate);
}

PlatePieces pieces_of(const MountingPlate &plate) {
    PlatePieces pieces;
    const double floor = plate.top();
    const bool corners = std::ranges::any_of(plate.modules, on_corners);
    for (const auto &module : plate.modules) {
        const double seat = seat_of(module), rim = module.at.shift.z + module.underside + module.thickness;
        const auto called = [&](std::string_view what, std::size_t i) { return std::string(what) + "-" + module.feature + "-" + std::to_string(i + 1); };
        for (std::size_t i = 0; i < module.holes.size(); ++i) {
            const auto &[at, size] = module.holes[i];
            const auto fixing = fixing_for(size);
            pieces.add.push_back(round_piece(called("stand", i), on(module, at, floor), seat, fixing ? fixing->outside : size + 2));
            if (!fixing)
                continue;
            const double high = seat - floor;
            const double deep = plate.inserts ? std::max(high, std::min(fixing->insert_length, high + plate.thickness - FLOOR)) : high;
            pieces.cut.push_back(round_piece(called("bore", i), on(module, at, seat - deep), seat, plate.inserts ? fixing->insert : fixing->pilot));
        }
        if (on_corners(module))
            for (std::size_t i = 0; i < module.outline.size(); ++i)
                pieces.add.push_back(block(called("stand", i), module, on(module, module.outline[i], floor), rim, SUPPORT, SUPPORT));
        if (corners) { // a support may not reach into its own board, nor into the one beside it
            const auto &low = module.outline[0], &high = module.outline[2];
            pieces.cut.push_back(block(called("room", 0), module, on(module, {(low.x + high.x) / 2, (low.y + high.y) / 2}, seat), rim + 1,
                                       high.x - low.x + 2 * SUPPORT_GAP, high.y - low.y + 2 * SUPPORT_GAP));
        }
    }
    return pieces;
}

std::string pieces_text(const std::vector<Piece> &pieces) {
    json::Array all;
    for (const auto &[part, first, adds, from, to, u, v, wide, high, round] : pieces)
        all.push_back({json::Object{{"part", json::Value{part}},
                                    {"numbers", numbers({from.x, from.y, from.z, to.x, to.y, to.z, u.x, u.y, u.z, v.x, v.y, v.z, wide, high, round ? 1.0 : 0.0})}}});
    return json::write({std::move(all)});
}

std::vector<Piece> pieces_from(const std::string &text) {
    std::vector<Piece> pieces;
    const auto read = json::parse(text);
    const auto *all = read ? read->as<json::Array>() : nullptr;
    for (std::size_t i = 0; all && i < all->size(); ++i) {
        const auto *part = (*all)[i].member("part") ? (*all)[i].member("part")->as<std::string>() : nullptr;
        const auto n = numbers_of((*all)[i].member("numbers"), 15);
        if (part && n.size() == 15)
            pieces.push_back({.part = *part, .from = {n[0], n[1], n[2]}, .to = {n[3], n[4], n[5]}, .u = {n[6], n[7], n[8]}, .v = {n[9], n[10], n[11]},
                              .wide = n[12], .high = n[13], .round = n[14] > 0});
    }
    return pieces;
}

std::variant<BoardForm, Refusal> form_of(const MountingPlate &plate) {
    const auto box = plate.box();
    const kernel::Point2 middle{(box.low.x + box.high.x) / 2, (box.low.y + box.high.y) / 2};
    auto made = typed_form(box.length(), box.width(), 0, plate.thickness, {});
    auto *form = std::get_if<BoardForm>(&made);
    if (!form)
        return made;
    for (const auto &module : plate.modules) {
        FormBody body{.part = module.feature, .name = module.name, .outline = {}, .at = {}, .height = module.at.shift.z + module.height - plate.top(), .ports = {}, .warm = module.warm};
        const auto moved = [&](const kernel::Point2 &at) {
            const auto there = on(module, at, 0);
            return kernel::Point2{there.x - middle.x, there.y - middle.y};
        };
        for (const auto &corner : module.outline)
            body.outline.push_back(moved(corner));
        body.at = moved({0, 0});
        body.rotation = std::atan2(module.at.turn[3], module.at.turn[0]) * 180 / std::acos(-1.0);
        for (const auto &port : module.ports) {
            const auto out = kernel::turned_by(module.at, {port.direction.x, port.direction.y, 0});
            const auto up = port.up ? std::optional(module.at.shift.z + *port.up - plate.z) : std::nullopt;
            body.ports.push_back({port.name, moved(port.at), {out.x, out.y}, port.width, port.height, up, port.card});
        }
        form->bodies.push_back(std::move(body));
    }
    return made;
}

json::Object plate_row(const MountingPlate &plate) {
    const auto box = plate.box();
    double holes = 0, height = 0;
    bool warm = false;
    json::Array ids;
    for (const auto &module : plate.modules) {
        holes += static_cast<double>(module.holes.size());
        height = std::max(height, module.at.shift.z + module.height - plate.z);
        warm = warm || module.warm;
        ids.push_back({module.feature});
    }
    return {{"feature", json::Value{plate.feature}}, {"name", json::Value{plate.name}},    {"kind", json::Value{std::string("plate")}},
            {"part", json::Value{std::string()}},    {"version", json::Value{std::string()}}, {"holes", json::Value{holes}},
            {"length", json::Value{box.length()}},   {"width", json::Value{box.width()}},  {"height", json::Value{height}},
            {"warm", json::Value{warm}},             {"free", json::Value{false}},         {"modules", json::Value{std::move(ids)}}};
}

} // namespace core::electronics
