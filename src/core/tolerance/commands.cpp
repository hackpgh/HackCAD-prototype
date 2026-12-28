#include "core/tolerance/commands.h"

#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/drawing/change_sheet.h"
#include "core/drawing/dimension.h"
#include "core/params/names.h"
#include "core/params/parameters.h"
#include "core/params/sizes.h"
#include "core/project_commands.h"
#include "core/tolerance/iso286.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::tolerance {
namespace {

using Outcome = std::variant<Applied, Refusal>;
using drawing::text_in;

constexpr const char *NOT_ROUND = "Fits are for holes and shafts";

/** The type of a rule of a sketch; empty for another field. */
std::string rule_type(const Feature &feature, const std::string &field) {
    const auto rules = feature.type == "sketch" ? feature.params.find("constraints") : feature.params.end();
    const auto *list = rules == feature.params.end() ? nullptr : rules->second.as<json::Array>();
    for (std::size_t i = 0; list && i < list->size(); ++i)
        if (text_in((*list)[i], "id") == field)
            return text_in((*list)[i], "type");
    return {};
}

/** Whether no tolerance is wanted. */
bool removes(const json::Value &kept) { return kept.content.index() == 0; }

/** A deviation without the noise of a subtraction. */
double tidy(double value) { return std::round(value * 1e9) / 1e9; }

// trace: R-MACH-002.C1 R-MACH-002.C3
Outcome set_tolerance(const Model &before, const json::Value &args) {
    const auto id = text_in(args, "feature"), field = text_in(args, "field");
    const auto size = sized(before, id, field);
    if (const auto *refused = std::get_if<Refusal>(&size))
        return *refused;
    if (text_in(args, "type") == "fit" && is_hole(before, id))
        if (const auto *zone = zone_of(text_in(args, "code")); zone && !zone->hole) // trace: R-MACH-003.C6
            return Refusal{zone->code + " is for shafts. A hole takes a code with a capital letter"};
    auto wanted = asked(before, std::get<Sized>(size), args);
    if (const auto *refused = std::get_if<Refusal>(&wanted))
        return *refused;
    auto &kept = std::get<Asked>(wanted).kept;
    const auto feature = attach::feature_of(before, id);
    if (removes(kept) && !feature->tolerances.contains(field))
        return Refusal{"This size has no tolerance"};
    return project_commands::with_feature(before, id, [&](Applied &, auto &features, std::size_t i) {
        project_commands::replace(features[i], [&](Feature &one) {
            if (removes(kept))
                one.tolerances.erase(field);
            else
                one.tolerances[field] = std::move(kept);
        });
    });
}

// trace: R-MACH-002.C7
Outcome set_sheet_tolerance(const Model &before, const json::Value &args) {
    return drawing::with_sheet(before, args, [&](drawing::Sheet &sheet, Applied &) -> std::optional<Refusal> {
        const auto id = text_in(args, "dimension");
        const auto found = std::find_if(sheet.dimensions.begin(), sheet.dimensions.end(), [&](const auto &one) { return one.id == id; });
        if (found == sheet.dimensions.end())
            return project_commands::unknown("dimension", id);
        if (!found->sources.empty())
            return Refusal{"This dimension comes from the model. Give the size in the model its tolerance"};
        // What it measures now, as the sheet shows it, so that limits count from that and not from what was noted last.
        if (const auto *measured = args.member("measured")) {
            auto now = drawing::measured_of(*measured);
            now.tolerance = found->last.tolerance;
            found->last = std::move(now);
        }
        const auto wanted = asked(before, sized(found->last), args);
        if (const auto *refused = std::get_if<Refusal>(&wanted))
            return *refused;
        const auto &answer = std::get<Asked>(wanted);
        if (removes(answer.kept) && !found->last.tolerance)
            return Refusal{"This size has no tolerance"};
        found->last.tolerance = removes(answer.kept) ? std::nullopt : std::optional(answer.tolerance);
        return std::nullopt;
    });
}

} // namespace

bool is_hole(const Model &model, const std::string &feature) {
    const auto found = attach::feature_of(model, feature);
    return found && found->type == "hole";
}

Sized sized(const drawing::Measured &measured) {
    using Form = drawing::Measured::Form;
    return {.value = drawing::amount_of(measured),
            .angle = measured.form == Form::angle,
            .across = measured.round || (measured.form == Form::diameter && (measured.more.empty() || measured.more.front().kind != "thread")),
            .scope = std::string(params::PROJECT)};
}

std::variant<Sized, Refusal> sized(const Model &model, const std::string &id, const std::string &field) {
    const auto feature = attach::feature_of(model, id);
    if (!feature)
        return project_commands::unknown("feature", id);
    const auto *part = attach::part_of(model, id);
    const auto kind = params::Kinds(*feature).of(field);
    if (kind == params::Kind::number)
        return Refusal{"This is a number, not a size"};
    if (feature->type == "hole" && field == "diameter" && text_in(json::Value{feature->params}, "kind") == "tapped")
        return Refusal{"The size of a thread has no tolerance here"};
    const auto size = params::stated_size(*feature, field);
    if (!size)
        return Refusal{feature->type == "hole" && feature->params.contains("fit") ? "This hole follows the part that goes in, and its fit is set with the hole"
                                                                                  : "This size only measures. A tolerance belongs to a size that is typed"};
    const auto rule = rule_type(*feature, field);
    const auto shape = feature->type == "hole" ? text_in(json::Value{feature->params}, "kind") : std::string();
    const bool bore = feature->type == "hole" && ((field == "diameter" && shape != "slot") || (field == "head" && shape == "counterbore"));
    return Sized{.value = std::abs(*size),
                 .angle = kind == params::Kind::angle,
                 .across = rule == "diameter" || rule == "turning_diameter" || bore,
                 .scope = part ? part->id : std::string(params::PROJECT)};
}

// trace: R-MACH-002.C2 R-MACH-002.C4 R-MACH-002.C5 R-MACH-003.C6 R-MACH-003.C7
std::variant<Asked, Refusal> asked(const Model &model, const Sized &size, const json::Value &args) {
    const auto name = text_in(args, "type"), code = text_in(args, "code");
    if (name == "none")
        return Asked{};
    const auto type = type_named(name);
    if (!type)
        return Refusal{"There is no such tolerance: " + name};
    json::Object kept{{"type", {name}}};
    if (*type == Type::fit) {
        if (!size.across)
            return Refusal{NOT_ROUND};
        const auto found = deviations_of(code, size.value);
        if (const auto *why = std::get_if<std::string>(&found))
            return Refusal{*why};
        kept.emplace("code", json::Value{code});
    } else {
        const params::Names names(model);
        const std::string typed = params::typed_in(model) == Units::mm ? "mm" : "in";
        const auto kind = size.angle ? params::Kind::angle : params::Kind::length;
        for (const char *end : {"upper", "lower"}) {
            if (*type == Type::plus_minus && std::string_view(end) == "lower")
                continue;
            const json::Value formula{json::Object{{"formula", {text_in(args, end)}}, {"typed", {typed}}}};
            const auto result = params::field_value(names, size.scope, formula, kind);
            if (const auto *problem = std::get_if<params::Problem>(&result))
                return Refusal{problem->reason};
            const double value = std::get<params::Quantity>(result).value;
            json::Object amount{{"value", {value}}};
            if (*type == Type::limits) { // kept as deviations, so that the limits move with the size
                amount["value"] = json::Value{tidy(value - size.value)};
            } else {
                amount.emplace("formula", *formula.member("formula"));
                amount.emplace("typed", *formula.member("typed"));
            }
            kept.emplace(end, json::Value{std::move(amount)});
        }
        // The fit whose values the member typed over, for the way back (UXR-MACH-001 C2).
        if (!code.empty() && size.across && *type != Type::plus_minus) {
            if (!zone_of(code))
                return Refusal{std::get<std::string>(deviations_of(code, size.value))};
            kept.emplace("code", json::Value{code});
        }
    }
    json::Value written{std::move(kept)};
    const auto tolerance = read(written, size.value);
    if (const auto problem = problem_of(tolerance, size.value))
        return Refusal{*problem};
    return Asked{std::move(written), tolerance};
}

std::vector<Command> commands() { return {{"set_tolerance", &set_tolerance}, {"set_sheet_tolerance", &set_sheet_tolerance}}; }

} // namespace core::tolerance
