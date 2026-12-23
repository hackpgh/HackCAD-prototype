#include "core/print/bed_check.h"

#include "core/bodies.h"
#include "core/eval/model_imports.h"
#include "core/eval/plan.h"
#include "core/print/orient_views.h"
#include "core/print/plates.h"
#include "core/print/process.h"
#include "core/print/slots.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace core::print {
namespace {

/** The numbers are rounded to hundredths of a mm, and that much larger than the bed still counts as a fit (R-PRT-003 C1). */
constexpr double HUNDREDTHS = 100;

/** The axes over, of a body of a size that lies so on the bed. */
std::vector<Excess> excess(const Size &body, const Size &volume) {
    std::vector<Excess> result;
    for (const auto &[axis, size, limit] : std::array{std::tuple('x', body.x, volume.x), std::tuple('y', body.y, volume.y),
                                                      std::tuple('z', body.z, volume.z)})
        if (const auto by = std::round((size - limit) * HUNDREDTHS) / HUNDREDTHS; by > 1 / HUNDREDTHS)
            result.push_back({.axis = axis, .by = by});
    return result;
}

double total(const std::vector<Excess> &over) {
    return std::accumulate(over.begin(), over.end(), 0.0, [](double sum, const Excess &one) { return sum + one.by; });
}

/** Whether a size fits on any of its sides. */
bool fits_somehow(const Size &body, const Size &volume) {
    std::array sides{body.x, body.y, body.z};
    std::sort(sides.begin(), sides.end());
    do {
        if (excess({.x = sides[0], .y = sides[1], .z = sides[2]}, volume).empty())
            return true;
    } while (std::next_permutation(sides.begin(), sides.end()));
    return false;
}

/** A number of the printer's bed, or nothing. */
std::optional<double> side(const json::Value &volume, const char *axis) {
    const auto *member = volume.member(axis);
    const auto *number = member ? member->as<double>() : nullptr;
    return number && *number > 0 ? std::optional(*number) : std::nullopt;
}

json::Value size_json(const Size &size) { return {json::Object{{"x", {size.x}}, {"y", {size.y}}, {"z", {size.z}}}}; }

/** One body and what the check says of it; nothing when it has no shape now. */
std::optional<json::Value> body_json(const Model &model, const eval::Body &body, const Size &bed) {
    const auto made = shape(model, body.id);
    if (!made || !*made)
        return {};
    const auto box = kernel::bounding_box(**made);
    if (!box)
        return {};
    const Size size{.x = box->high.x - box->low.x, .y = box->high.y - box->low.y, .z = box->high.z - box->low.z};
    const auto fit = check_bed(size, bed);
    json::Array over;
    for (const auto &one : fit.over)
        over.push_back({json::Object{{"axis", {std::string(1, one.axis)}}, {"by", {one.by}}}});
    return json::Value{json::Object{{"id", {body.id}},
                                    {"name", {body_name(model, body.id, body.name, body.part)}},
                                    {"part", {body.part}},
                                    {"size", size_json(size)},
                                    {"fits", {fit.fits}},
                                    {"turned", {fit.turned}},
                                    {"over", {std::move(over)}},
                                    {"fitsIfTurned", {fit.fits_if_turned}}}};
}

} // namespace

BedFit check_bed(const Size &body, const Size &volume) {
    const auto lying = excess(body, volume);
    const auto turned = excess({.x = body.y, .y = body.x, .z = body.z}, volume);
    if (lying.empty())
        return {.fits = true, .turned = false, .over = {}, .fits_if_turned = false};
    if (turned.empty())
        return {.fits = true, .turned = true, .over = {}, .fits_if_turned = false};
    const bool better_turned = turned.size() < lying.size() || (turned.size() == lying.size() && total(turned) < total(lying));
    return {.fits = false, .turned = better_turned, .over = better_turned ? turned : lying, .fits_if_turned = fits_somehow(body, volume)};
}

std::optional<Size> bed_of(const Model &model) {
    if (!model.printer)
        return {};
    const auto found = model.printer->unknown.find("buildVolume");
    if (found == model.printer->unknown.end())
        return {};
    const auto x = side(found->second, "x"), y = side(found->second, "y"), z = side(found->second, "z");
    if (!x || !y || !z)
        return {};
    return Size{.x = *x, .y = *y, .z = *z};
}

json::Value read_bed_check(const Session &session, const json::Value & /*args*/) {
    const auto model = session.document().snapshot();
    const auto bed = bed_of(*model);
    if (!bed)
        return {json::Object{{"message", {std::string("Pick a printer to check the bed")}}, {"bodies", {json::Array{}}}}};
    json::Array bodies;
    for (const auto &body : eval::plan_of(*model).bodies)
        if (body.merged_into.empty() && !eval::model_imports::is_left_out(body)) // a reference or a bought part is not printed
            if (auto one = body_json(*model, body, *bed))
                bodies.push_back(*std::move(one));
    return {json::Object{
        {"printer", {json::Object{{"id", {model->printer->id}}, {"name", {model->printer->name}}, {"buildVolume", size_json(*bed)}}}},
        {"bodies", {std::move(bodies)}}}};
}

std::vector<NamedView> views() {
    std::vector<NamedView> all{{"bed_check", &read_bed_check}, {"slot_map", &read_slot_map, true}, {"print_processes", &read_print_processes}};
    for (const auto &more : {orient_views(), plate_views()})
        all.insert(all.end(), more.begin(), more.end());
    return all;
}

std::vector<ApartView> apart_views() {
    auto all = orient_apart_views();
    const auto more = plate_apart_views();
    all.insert(all.end(), more.begin(), more.end());
    return all;
}

} // namespace core::print
