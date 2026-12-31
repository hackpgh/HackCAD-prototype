#include "core/cam/turn_view.h"

#include "core/cam/cam.h"
#include "core/cam/remaining.h"
#include "core/cam/turn.h"
#include "core/json_fields.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {

namespace {

using cutting::Point;

json::Value text(std::string value) { return {std::move(value)}; }

/** A point in the picture, which shows the blank where the model has it but as it lies before the turn. */
json::Value point(const Box &blank, Point on_blank, double z) {
    return {json::Object{{"x", {blank.low.x + on_blank.x}}, {"y", {blank.low.y + on_blank.y}}, {"z", {z}}}};
}

/** An edge of the blank that is marked, on its top as it lies before the turn. */
json::Value mark(const Box &blank, const char *edge, Point from, Point to) {
    return {json::Object{{"edge", {edge}}, {"from", point(blank, from, blank.high.z)}, {"to", point(blank, to, blank.high.z)}}};
}

// trace: R-CAM-018.C1
/** The blank before the turn, the line it is turned around and the edges to watch. */
json::Value picture(const Box &blank, Turn turn) {
    const auto size = blank.size();
    const double middle = (blank.low.z + blank.high.z) / 2;
    json::Array marks{mark(blank, "front", {0, 0}, {size.x, 0})};
    if (turn == Turn::over_y)
        marks.push_back(mark(blank, "left", {0, 0}, {0, size.y}));
    json::Value from = point(blank, {0, size.y / 2}, middle), to = point(blank, {size.x, size.y / 2}, middle);
    if (turn == Turn::over_y) {
        from = point(blank, {size.x / 2, 0}, middle);
        to = point(blank, {size.x / 2, size.y}, middle);
    } else if (turn == Turn::half) {
        from = point(blank, {size.x / 2, size.y / 2}, blank.low.z);
        to = point(blank, {size.x / 2, size.y / 2}, blank.high.z);
    }
    return {json::Object{{"low", point(blank, {}, blank.low.z)}, {"high", point(blank, {size.x, size.y}, blank.high.z)}, {"marks", {std::move(marks)}},
                         {"axis", {json::Object{{"from", std::move(from)}, {"to", std::move(to)}}}}}};
}

json::Array texts(std::vector<std::string> all) {
    json::Array result;
    for (auto &one : all)
        result.push_back(text(std::move(one)));
    return result;
}

} // namespace

// trace: R-CAM-017.C5, R-CAM-018.C5
json::Value turn_json(const Model &model, const Job &job, std::size_t setup, const Placed &placed, const std::function<bool()> &stop) {
    const auto turn = turn_before(job, setup);
    json::Object result{{"kind", {name_of(turn)}}, {"sentence", text(turn_sentence(job, setup))}};
    json::Array pins;
    if (placed.blank) {
        const auto &own = job.setups[setup];
        const auto piece = own.pins.empty() ? std::nullopt : workpiece_in(model, job, own, stop);
        auto check = check_pins(model, job, setup, placed, piece ? &*piece : nullptr);
        const auto blank = footprint_of(*placed.blank, job.zero, own.flip);
        auto along = turn_between(job.setups.front().flip, own.flip);
        if (along == Turn::stays)
            along = turn;
        for (std::size_t i = 0; i < own.pins.size(); ++i) {
            const auto &pin = own.pins[i];
            const Point at{pin.x - blank.low.x, pin.y - blank.low.y};
            const double place = along == Turn::over_y ? at.y : at.x, whole = along == Turn::over_y ? blank.height : blank.width;
            json::Object one{{"x", {pin.x}}, {"y", {pin.y}}, {"diameter", {pin.diameter}}, {"edge", {std::min(place, whole - place)}}, {"at", point(*placed.blank, at, placed.blank->high.z)},
                             {"place", text(pin_place_text(pin, blank, along, model.units))}};
            if (i < check.off.size() && check.off[i] < 1e299)
                one.emplace("off", json::Value{check.off[i]});
            pins.push_back({std::move(one)});
        }
        result.emplace("picture", picture(*placed.blank, turn));
        if (!check.text.empty())
            result.emplace("check", text(std::move(check.text)));
        if (!check.problem.empty())
            result.emplace("problem", text(std::move(check.problem)));
        if (check.margin)
            result.emplace("margin", json::Value{*check.margin});
        result.emplace("notes", json::Value{texts(std::move(check.notes))});
        if (!own.pins.empty())
            result.emplace("pinLength", text(pin_length_text(placed.blank->size().z, model.units)));
    }
    result.emplace("pins", json::Value{std::move(pins)});
    return {std::move(result)};
}

// trace: R-CAM-017.C2, R-CAM-017.C3
json::Value setup_turn(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto id = json_fields::text_of(args, "job");
    const auto found = std::ranges::find_if(model.jobs, [&](const auto &one) { return one->id == id; });
    if (found == model.jobs.end())
        return {json::Object{}};
    Job job = **found;
    auto place_in_job = args.member("setup") ? place_of(job, json_fields::text_of(args, "setup")) : job.setups.size();
    const bool is_new = place_in_job == job.setups.size();
    if (is_new)
        job.setups.push_back({.id = {}, .name = setup_name(place_in_job)});
    auto &setup = job.setups[place_in_job];
    if (args.member("flip"))
        setup.flip = json_fields::text_of(args, "flip");
    const auto number = [&](const char *name) {
        const auto *value = args.member(name);
        const auto *is = value ? value->as<double>() : nullptr;
        return is ? std::optional(*is) : std::nullopt;
    };
    if (const auto margin = number("margin"); margin && job.blank.kind == "margin")
        job.blank.margin = *margin;
    std::string refused;
    std::optional<double> needed;
    const auto placed = place(model, job.body, job.blank);
    if (const auto diameter = number("diameter")) {
        std::vector<double> edges;
        if (const auto *given = args.member("edges"))
            for (const auto &one : *given->as<json::Array>())
                edges.push_back(*one.as<double>());
        setup.pins.clear();
        if (turn_before(job, place_in_job) != Turn::stays) {
            auto pins = new_pins(model, job, place_in_job, *diameter, edges);
            setup.pins = std::move(pins.pins);
            refused = std::move(pins.problem);
            needed = pins.margin;
        }
        if (refused.empty())
            refused = typed_pins_problem(model, job, place_in_job, placed);
    }
    auto result = turn_json(model, job, place_in_job, placed, stop);
    if (stop())
        return {json::Object{{"stopped", {true}}}};
    auto &fields = std::get<json::Object>(result.content);
    fields.emplace("name", text(setup.name));
    if (!refused.empty()) {
        fields.insert_or_assign("refused", text(std::move(refused)));
        fields.erase("check");
        fields.erase("problem");
    }
    if (needed)
        fields.insert_or_assign("margin", json::Value{*needed});
    return result;
}

} // namespace core::cam
