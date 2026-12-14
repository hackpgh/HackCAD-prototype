#include "core/model.h"

#include "core/schema.h"

#include <algorithm>
#include <set>

namespace core {
namespace {

/** An entity and the part or feature it stands for. */
struct Item {
    Entity entity;
    const Part *part = nullptr;
    const Feature *feature = nullptr;
};

/** All parts and features, each part before its features. */
std::vector<Item> items(const Model &model) {
    std::vector<Item> result;
    for (const auto &part : model.parts) {
        result.push_back({{"part", part->id}, part.get(), nullptr});
        for (const auto &feature : part->features)
            result.push_back({{"feature", feature->id}, nullptr, feature.get()});
    }
    return result;
}

/** The text in a member that the schema has already checked. */
const std::string &text(const json::Value &value, std::string_view name) {
    return *value.member(name)->as<std::string>();
}

/** Whether an ID is the sort of thing with a number that was given out. */
bool was_given(const std::string &id, const std::string &sort, const Model &model) {
    const auto last = model.last_numbers.find(sort);
    const auto number = id.starts_with(sort + "-") ? id.substr(sort.size() + 1) : "";
    if (last == model.last_numbers.end() || number.empty() || number.size() > 10 || number.front() == '0' ||
        number.find_first_not_of("0123456789") != std::string::npos)
        return false;
    return std::stoull(number) <= last->second;
}

} // namespace

Changes compare(const Model &before, const Model &after) {
    std::map<std::string, Item, std::less<>> old;
    for (auto &item : items(before))
        old.emplace(item.entity.id, item);
    Changes result;
    for (const auto &item : items(after)) {
        const auto found = old.find(item.entity.id);
        if (found == old.end()) {
            result.added.push_back(item.entity);
            continue;
        }
        if (item.part ? item.part->name != found->second.part->name : item.feature != found->second.feature)
            result.changed.push_back(item.entity);
        old.erase(found);
    }
    for (const auto &item : items(before))
        if (old.contains(item.entity.id))
            result.removed.push_back(item.entity);
    return result;
}

std::string write(const Model &model) {
    json::Object last_numbers;
    for (const auto &[sort, number] : model.last_numbers)
        last_numbers.emplace(sort, json::Value{static_cast<double>(number)});
    json::Array parts;
    for (const auto &part : model.parts) {
        json::Array features;
        for (const auto &feature : part->features)
            features.push_back({json::Object{{"id", {feature->id}},
                                             {"type", {feature->type}},
                                             {"name", {feature->name}},
                                             {"params", {feature->params}}}});
        parts.push_back(
            {json::Object{{"id", {part->id}}, {"name", {part->name}}, {"features", {std::move(features)}}}});
    }
    return json::write({json::Object{
        {"formatVersion", {0.0}}, {"lastNumbers", {std::move(last_numbers)}}, {"parts", {std::move(parts)}}}});
}

std::variant<Model, Refusal> read(std::string_view source) {
    const auto document = json::parse(source);
    if (!document)
        return Refusal{"The text is not JSON."};
    if (auto problem = schema::check(*document, *schema::definition("document")))
        return Refusal{*problem};

    Model model;
    for (const auto &[sort, number] : *document->member("lastNumbers")->as<json::Object>())
        model.last_numbers.emplace(sort, static_cast<std::uint64_t>(*number.as<double>()));
    std::set<std::string> seen;
    for (const auto &part_value : *document->member("parts")->as<json::Array>()) {
        Part part{text(part_value, "id"), text(part_value, "name"), {}};
        if (!was_given(part.id, "part", model) || !seen.insert(part.id).second)
            return Refusal{"`id` of a part is used twice or does not fit `lastNumbers`: " + part.id};
        for (const auto &value : *part_value.member("features")->as<json::Array>()) {
            Feature feature{text(value, "id"), text(value, "type"), text(value, "name"),
                            *value.member("params")->as<json::Object>()};
            if (!was_given(feature.id, feature.type, model) || !seen.insert(feature.id).second)
                return Refusal{"`id` of a feature is used twice or does not fit `lastNumbers`: " + feature.id};
            part.features.push_back(std::make_shared<const Feature>(std::move(feature)));
        }
        model.parts.push_back(std::make_shared<const Part>(std::move(part)));
    }
    return model;
}

} // namespace core
