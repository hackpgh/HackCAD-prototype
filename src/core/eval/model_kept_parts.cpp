#include "core/eval/model_kept_parts.h"

#include "core/eval/model_footprints.h"
#include "core/eval/model_library.h"
#include "core/eval/model_steps.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_kept_parts {
namespace {

using model_steps::reference;

constexpr std::string_view SETTING = "set.";
/** The texts of a library part that its copy has as well. */
constexpr const char *TEXTS[] = {"part", "size", "as", "process"};
/** What is so or not: `yes` in a reference, a switch in what is kept. */
constexpr const char *SWITCHES[] = {"bought", "cuts", "mount"};

/** The copies in a list of `{"at", "label"}`; nothing when one cannot be read, or there is none. */
std::optional<std::vector<Copy>> copies_from(const json::Value *value, const std::string &by) {
    const auto *list = value ? value->as<json::Array>() : nullptr;
    if (!list || list->empty())
        return std::nullopt;
    std::vector<Copy> found;
    for (const auto &entry : *list) {
        Copy copy{{}, by, {}};
        const auto numbers = model_steps::numbers_of(entry.member("at"), copy.at.turn.size() + 3);
        if (numbers.empty())
            return std::nullopt;
        std::copy_n(numbers.begin(), copy.at.turn.size(), copy.at.turn.begin());
        copy.at.shift = {numbers[9], numbers[10], numbers[11]};
        if (const auto *label = entry.member("label"); label && label->as<std::string>())
            copy.label = *label->as<std::string>();
        found.push_back(std::move(copy));
    }
    return found;
}

} // namespace

json::Value kept(const Plan &plan, const Body &body, const Solid &solid) {
    const auto *origin = model_footprints::origin_of(plan, body);
    if (!origin || !solid.copies)
        return json::Value{json::Object{}};
    auto from = origin->steps.front();
    json::Array hosts, copies;
    for (const char *name : {"cuts", "mount"})
        from.references.erase(name);
    if (const auto cutter = model_footprints::cutter_of(plan, *origin); cutter && !cutter->like.suppressed) {
        from.references["cuts"] = "yes";
        if (reference(cutter->like, "mount") == "yes")
            from.references["mount"] = "yes";
        for (const auto &id : cutter->chosen)
            hosts.push_back({id});
    }
    for (const auto &copy : *solid.copies) {
        json::Array at;
        for (const double number : copy.at.turn)
            at.push_back({number});
        for (const double number : {copy.at.shift.x, copy.at.shift.y, copy.at.shift.z})
            at.push_back({number});
        copies.push_back({json::Object{{"at", {std::move(at)}}, {"label", {copy.label}}}});
    }
    json::Object result{{"hosts", {std::move(hosts)}}, {"copies", {std::move(copies)}}};
    for (const char *name : TEXTS)
        result.emplace(name, json::Value{reference(from, name)});
    for (const char *name : SWITCHES)
        result.emplace(name, json::Value{reference(from, name) == "yes"});
    json::Object settings;
    for (const auto &[name, text] : model_library::settings_of(from))
        settings.emplace(name, json::Value{text});
    result.emplace("settings", json::Value{std::move(settings)});
    return json::Value{std::move(result)};
}

void read(Step &step, const core::Feature &feature, const core::Model &model, std::string_view part) {
    const auto found = feature.params.find("frozenPart");
    const auto *kept = found == feature.params.end() ? nullptr : found->second.as<json::Object>();
    if (!kept || kept->empty())
        return;
    const auto *of = model_steps::text_of(*kept, "part");
    const auto copies = copies_from(found->second.member("copies"), step.id);
    if (!of || !copies)
        return model_steps::refuse(step, kernel::Error::bad_input, "What the project keeps of the mirrored part cannot be read.");
    for (const char *name : TEXTS)
        if (const auto *text = model_steps::text_of(*kept, name); text && !text->empty())
            step.references[name] = *text;
    for (const char *name : SWITCHES)
        if (const auto *value = found->second.member(name); value && value->as<bool>() && *value->as<bool>())
            step.references[name] = "yes";
    if (const auto *settings = found->second.member("settings"); settings && settings->as<json::Object>())
        for (const auto &[name, value] : *settings->as<json::Object>())
            if (const auto *text = value.as<std::string>())
                step.references[std::string(SETTING) + name] = *text;
    if (const auto *hosts = found->second.member("hosts"); hosts && hosts->as<json::Array>())
        for (const auto &host : *hosts->as<json::Array>())
            if (const auto *id = host.as<std::string>())
                step.references["hosts"] += *id + " ";
    step.references["of"] = step.id;
    step.references["copies"] = json::write(*found->second.member("copies"));
    step.values["copies"] = static_cast<double>(copies->size());
    if (reference(step, "cuts") != "yes")
        return;
    model_library::take_file(step, model);
    model_footprints::take_gaps(step, model, part);
}

std::shared_ptr<const std::vector<Copy>> copies(const Step &step) {
    const auto list = json::parse(reference(step, "copies"));
    auto found = copies_from(list ? &*list : nullptr, step.id);
    return found ? std::make_shared<const std::vector<Copy>>(std::move(*found)) : nullptr;
}

} // namespace eval::model_kept_parts
