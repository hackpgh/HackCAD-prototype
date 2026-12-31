/**
 * The view `bit_choice`: what the panel of a cut shows (SCR-CAM-02). Which bit suits, why, what others change, and the numbers of
 * the three presets with the bit that is chosen. It changes nothing: a bit only counts once a command gives it to the operation.
 */
#include "core/cam/bit_library.h"
#include "core/cam/cam.h"
#include "core/cam/choice.h"
#include "core/cam/depth.h"
#include "core/cam/feeds.h"
#include "core/cam/machine.h"
#include "core/cam/material.h"
#include "core/cam/remaining.h"
#include "core/cam/toolpath.h"
#include "core/cam/work_parts.h"
#include "core/eval/plan.h"
#include "core/json_fields.h"
#include "core/stock/library.h"

#include <cmath>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using json_fields::text_of;

json::Value text(std::string value) { return {std::move(value)}; }

json::Object object_in(const json::Value &args, const char *name) {
    const auto *found = args.member(name);
    const auto *object = found ? found->as<json::Object>() : nullptr;
    return object ? *object : json::Object{};
}

std::vector<Bit> bits_in(const json::Value &args) {
    std::vector<Bit> result;
    if (const auto *given = args.member("bits"))
        for (const auto &one : *given->as<json::Array>())
            result.push_back(bit_of(one));
    return result;
}

/** A chip load is far thinner than what length_text() rounds to. */
std::string chip_text(double chip_load, Units units) {
    char written[48];
    std::snprintf(written, sizeof written, units == Units::mm ? "%.3f mm" : "%.4f in", units == Units::mm ? chip_load : chip_load / 25.4);
    return written;
}

// trace: R-CAM-007.C5, R-CAM-007.C15
json::Value numbers_json(const Numbers &numbers, std::optional<double> depth, Units units) {
    json::Object said{{"speed", text(stock::decimals(std::round(numbers.speed)) + " rpm")}};
    json::Object result{{"speed", {numbers.speed}},
                        {"speedLimited", {numbers.speed_limited}},
                        {"feedLimited", {numbers.feed_limited}},
                        {"plungeLimited", {numbers.plunge_limited}},
                        {"usualSpeed", {numbers.usual_speed}}};
    const auto put = [&](const char *name, const std::optional<double> &value, std::string (*show)(double, Units)) {
        if (!value)
            return;
        result.emplace(name, json::Value{*value});
        said.emplace(name, text(show(*value, units)));
    };
    put("feed", numbers.feed, &feed_text);
    put("plunge", numbers.plunge, &feed_text);
    put("plainFeed", numbers.plain_feed, &feed_text);
    result.emplace("over", json::Value{static_cast<double>(numbers.over)});
    put("chipLoad", numbers.chip_load, &chip_text);
    put("depth", numbers.depth, &stock::length_text);
    if (numbers.depth && depth)
        result.emplace("passes", json::Value{std::ceil(*depth / *numbers.depth - 1e-6)});
    result.emplace("texts", json::Value{std::move(said)});
    return {std::move(result)};
}

/** The question that stands in for a feed (R-CAM-007 C8). */
std::string question(const Bit &bit, const Material &material) {
    if (material.id.empty())
        return "Choose the material. How fast a bit may go depends on it.";
    return bit.name + " has no chip load for " + word_for(MATERIALS, material.id) + ". Look up what its maker says each cutting edge may take off, and enter it with the bit.";
}

/** The numbers as this cut uses them. */
Numbers used_by(const Need &need, Numbers now, const Bit &bit, const Typed &typed, const Limits &limits) {
    if (need.type == "tap" && bit.pitch && !now.usual_speed)
        return of_tap(now, bit.mm(*bit.pitch), limits);
    if (need.type == "tap")
        now.feed = now.plunge = now.chip_load = now.plain_feed = std::nullopt;
    if (is_drilling(need) && bit.type == "drill")
        return of_drill(now, bit, typed, limits);
    if (need.type == "tap" || need.type == "spot" || need.type == "countersink")
        now.depth = std::nullopt; // in one go
    return now;
}

json::Array words_json(const auto &words) {
    json::Array result;
    for (const auto &one : words)
        result.push_back({json::Object{{"id", text(std::string(one.id))}, {"name", text(std::string(one.name))}}});
    return result;
}

/** The numbers of a bit in a material, the three presets and where they come from. */
void put_numbers(json::Object &result, const Bit &bit, const Material &material, const json::Object &settings, const Need &need, const Limits &limits, Units units) {
    const auto chosen = text_of(json::Value{settings}, "preset");
    json::Array presets;
    for (const auto &preset : PRESETS)
        presets.push_back({json::Object{{"id", text(std::string(preset.id))}, {"name", text(std::string(preset.name))}, {"numbers", numbers_json(used_by(need, numbers(bit, material.id, preset.id, {}, limits), bit, {}, limits), need.depth, units)}}});
    result.emplace("presets", json::Value{std::move(presets)});
    const auto typed = typed_in(settings);
    const auto now = used_by(need, numbers(bit, material.id, chosen, typed, limits), bit, typed, limits);
    if (need.type == "tap") {
        result.emplace("numbers", numbers_json(now, {}, units));
        if (now.usual_speed)
            result.emplace("ask", text("Nobody published how fast this tap turns in this material. Type the spindle speed."));
        else if (!bit.pitch)
            result.emplace("ask", text("Type the pitch of this tap in the tool library. Its feed comes from it."));
        return;
    }
    result.emplace("numbers", numbers_json(now, need.depth, units));
    if (!now.chip_load)
        result.emplace("ask", text(question(bit, material)));
    const auto cutting = bit.cutting.find(material.id);
    if (cutting == bit.cutting.end() || cutting->second.note.empty())
        return; // somebody typed these numbers, so the sources of the bit do not speak for them
    result.emplace("note", text(cutting->second.note));
    if (const auto sources = bit.unknown.find("sources"); sources != bit.unknown.end())
        result.emplace("sources", sources->second);
}

/** Adds to `need` what the shape asks of a bit, and gives all that the panel shows of the shape (SCR-CAM-02 E2, E7). */
json::Object measured_json(Need &need, const Model &model, const Operation &operation, const Workpiece &piece) {
    auto problem = ask_of_body(need, model, piece, operation);
    json::Object result{{"problem", text(std::move(problem))}};
    const auto put = [&](const char *name, const std::optional<double> &value) {
        if (value)
            result.emplace(name, json::Value{*value});
    };
    put("narrowest", need.narrowest);
    put("corner", need.corner);
    put("hole", need.hole);
    put("head", need.head);
    put("angle", need.angle);
    put("line", need.line);
    if (auto side = side_for(operation, piece); !side.empty()) {
        result.emplace("side", text(std::move(side)));
        const auto tabs = tabs_in(operation.settings, piece.blank_top - piece.blank_bottom);
        result.emplace("tabs", json::Value{json::Object{{"count", {static_cast<double>(tabs.count)}}, {"width", {tabs.width}}, {"height", {tabs.height}}}});
    }
    return result;
}

/** The depth from the top of the blank, and what a member has to know to measure it (SCR-CAM-02 E2). */
// trace: R-CAM-040.C1, R-CAM-040.C2
json::Object depth_json(const Workpiece &piece, const Operation &operation, const std::optional<double> &shown) {
    json::Object result{{"partBelow", {part_below(piece)}}};
    const auto kept = number_in(operation.settings, "depth");
    if (kept && operation.type != "engrave" && operation.type != "countersink") // whose depth follows from their width
        result.emplace("kept", json::Value{*kept});
    if (!shown)
        return result;
    result.emplace("shown", json::Value{*shown});
    if (const double under = *shown - (piece.blank_top - piece.blank_bottom); under > 1e-6)
        result.emplace("under", json::Value{under});
    return result;
}

} // namespace

json::Value bit_choice(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto bits = bits_in(args);
    const auto *given = args.member("machine");
    const auto limits = given ? limits_of(machine_of(*given)) : Limits{};
    const auto plan = eval::plan_of(model);

    // An operation that is there says what it needs; what the panel sends counts over it.
    const Job *job = nullptr;
    const Setup *setup = nullptr;
    const Operation *operation = nullptr;
    const auto job_id = text_of(args, "job"), operation_id = text_of(args, "operation"), setup_id = text_of(args, "setup");
    for (const auto &one : model.jobs) {
        if (one->id == job_id)
            job = one.get();
        for (const auto &side : one->setups) {
            if (!setup_id.empty() && side.id == setup_id) {
                job = one.get();
                setup = &side;
            }
            for (const auto &found : side.operations)
                if (!operation_id.empty() && found.id == operation_id) {
                    job = one.get();
                    setup = &side;
                    operation = &found;
                }
        }
    }
    auto material = job ? material_of(model, plan, *job) : Material{};
    if (const auto chosen = text_of(args, "material"); !chosen.empty())
        material = {.id = chosen, .sheet = material.sheet || chosen == "plywood" || chosen == "mdf"};
    auto type = text_of(args, "type");
    if (type.empty() && operation)
        type = operation->type;
    const auto wanted = args.member("need") || !operation ? object_in(args, "need") : operation->need;
    auto settings = args.member("settings") || !operation ? object_in(args, "settings") : operation->settings;
    auto need = need_of(type, wanted, settings, material.id, material.sheet);
    const auto typed = need;
    auto asked = operation ? *operation : Operation{};
    asked.type = type;
    asked.settings = settings;
    asked.need = wanted;
    if (const auto *geometry = args.member("geometry"))
        asked.geometry = *geometry->as<json::Array>();
    auto tool = text_of(args, "tool");
    if (!args.member("tool") && operation)
        tool = operation->tool;
    const Bit *bit = tool.empty() ? nullptr : find(bits, tool);
    if (const auto *kept = !bit && job && !tool.empty() ? tool_in(*job, tool) : nullptr; kept && kept->bit)
        bit = &*kept->bit;
    std::optional<json::Object> measured;
    const auto piece = setup ? workpiece_in(model, *job, *setup, stop) : std::nullopt;
    const auto from_blank = number_in(*args.as<json::Object>(), "depthFromBlank");
    std::string wrong;
    if (piece) {
        if (from_blank)
            wrong = settle_depth(model, *piece, asked, *from_blank, bit);
        settings = asked.settings;
        // A V-carve is as deep as its shape is wide; only a depth that somebody typed asks for a longer bit.
        need.depth = type == "v_carve" && !asked.settings.contains("depth") ? std::nullopt : shown_depth(model, *piece, asked, bit);
        if ((!asked.geometry.empty() || type == "face") && has_toolpath(type)) {
            measured = measured_json(need, model, asked, *piece);
            if (!wrong.empty())
                measured->insert_or_assign("problem", text(wrong));
        }
    } else if (setup || from_blank)
        need.depth = from_blank; // a depth that is kept counts from the part, which cannot be built now
    // A bit that is too wide for a corner or a neck leaves material there, which the toolpath says; only what somebody typed forbids it.
    auto forbidden = typed;
    forbidden.depth = need.depth;

    json::Object result{{"material", {json::Object{{"id", text(material.id)}, {"name", text(word_for(MATERIALS, material.id))}, {"stock", text(material.stock)}, {"sheet", {material.sheet}}}}},
                        {"materials", {words_json(MATERIALS)}},
                        {"needed", text(std::string())}};
    std::vector<std::string> used;
    if (job)
        for (const auto &tool : job->tools)
            used.push_back(tool.id);
    // trace: R-CAM-006.C5, R-CAM-006.C6, R-CAM-008.C1
    const auto best = best_bit(bits, need, used, true, model.units);
    if (stop())
        return {json::Object{{"stopped", {true}}}};
    json::Array others;
    if (best) {
        result.emplace("recommended", json::Value{json::Object{{"bit", library_json(*best->bit)}, {"reason", text(best->reason)}}});
    } else {
        result.insert_or_assign("needed", text(needed_text(need, model.units)));
        if (const auto suggested = best_bit(bits, need, used, false, model.units))
            result.emplace("suggested", library_json(*suggested->bit));
        for (const auto &one : substitutes(bits, need, model.units))
            others.push_back({json::Object{{"bit", library_json(*one.bit)}, {"effect", {one.effect}}, {"text", text(one.text)}, {"safe", {others.empty()}}}});
    }
    result.emplace("substitutes", json::Value{std::move(others)});

    // The numbers are those of the bit that is chosen, which the job knows even without the library, or else of the one that is named.
    if (tool.empty() && best)
        bit = best->bit;
    if (piece) {
        const auto shown = shown_depth(model, *piece, asked, bit); // a point goes as deep as it is long
        if (shown && (type != "v_carve" || asked.settings.contains("depth")))
            forbidden.depth = need.depth = shown;
        if (measured && shown)
            measured->emplace("depth", json::Value{*shown});
        auto depth = depth_json(*piece, asked, shown);
        if (auto first = cut_first(remaining(model, *job, *place(model, job->body, job->blank).blank, *setup, stop), model.units); !first.empty())
            depth.emplace("first", text(std::move(first)));
        result.emplace("depth", json::Value{std::move(depth)});
    }
    if (measured)
        result.emplace("measured", json::Value{*std::move(measured)});
    if (bit) {
        result.emplace("bit", library_json(*bit));
        result.emplace("problem", text(harm_of(*bit, forbidden, model.units).value_or(std::string())));
        // trace: R-CAM-013.C7, R-CAM-013.C8
        if (is_drilling(need) && bit->type == "drill" && need.hole && !need.narrowest && std::abs(difference_of(*bit, *need.hole)) > DRILL_DIFFERENCE)
            result.emplace("difference", json::Value{json::Object{{"value", {difference_of(*bit, *need.hole)}}, {"text", text(difference_text(*bit, *need.hole, model.units))}}});
        put_numbers(result, *bit, material, settings, need, limits, model.units);
    }
    return {std::move(result)};
}

} // namespace core::cam
