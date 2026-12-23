#include "core/print/slot_store.h"

#include <cmath>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace core::print {

json::Array list_of(const Model &model, std::string_view name) {
    if (!model.print)
        return {};
    const auto found = model.print->find(name);
    const auto *list = found == model.print->end() ? nullptr : found->second.as<json::Array>();
    return list ? *list : json::Array{};
}

json::Object entry_of(const json::Array &list, std::string_view key, const json::Value &value) {
    for (const auto &item : list)
        if (const auto *object = item.as<json::Object>(); object && item.member(key) && json::write(*item.member(key)) == json::write(value))
            return *object;
    return {};
}

int number_in(const json::Object &entry, std::string_view name, int otherwise) {
    const auto found = entry.find(name);
    const auto *number = found == entry.end() ? nullptr : found->second.as<double>();
    return number ? static_cast<int>(std::lround(*number)) : otherwise;
}

std::string text_in(const json::Object &entry, std::string_view name, std::string_view otherwise) {
    const auto found = entry.find(name);
    const auto *text = found == entry.end() ? nullptr : found->second.as<std::string>();
    return text ? *text : std::string(otherwise);
}

void store_entry(Model &model, std::string_view name, std::string_view key, json::Object entry) {
    const auto value = entry.at(std::string(key));
    auto list = list_of(model, name);
    json::Array changed;
    bool placed = false;
    const bool empty = entry.size() == 1;
    for (auto &item : list) {
        const auto *member = item.member(key);
        if (member && json::write(*member) == json::write(value)) {
            if (!empty && !placed)
                changed.push_back({entry});
            placed = true;
        } else {
            changed.push_back(std::move(item));
        }
    }
    if (!placed && !empty)
        changed.push_back({std::move(entry)});
    auto print = model.print ? *model.print : json::Object{};
    if (changed.empty())
        print.erase(std::string(name));
    else
        print.insert_or_assign(std::string(name), json::Value{std::move(changed)});
    model.print = print.empty() ? nullptr : std::make_shared<const json::Object>(std::move(print));
}

void store_member(Model &model, std::string_view name, const json::Value *value) {
    auto print = model.print ? *model.print : json::Object{};
    if (value)
        print.insert_or_assign(std::string(name), *value);
    else
        print.erase(std::string(name));
    model.print = print.empty() ? nullptr : std::make_shared<const json::Object>(std::move(print));
}

const json::Value *member_of(const Model &model, std::string_view name) {
    if (!model.print)
        return nullptr;
    const auto found = model.print->find(name);
    return found == model.print->end() ? nullptr : &found->second;
}

int printer_slots(const Model &model) {
    if (!model.printer)
        return 1;
    const auto found = model.printer->unknown.find("slots");
    const auto *number = found == model.printer->unknown.end() ? nullptr : found->second.as<double>();
    return number && *number >= 1 ? static_cast<int>(*number) : 1;
}

} // namespace core::print
