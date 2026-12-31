/**
 * @file
 * The filament list and the view `slot_map` (R-PRT-004, R-PRT-005).
 */
#include "core/print/slots.h"

#include "core/attach/body.h"
#include "core/bodies.h"
#include "core/eval/plan.h"
#include "core/kernel/kernel.h"
#include "core/print/process.h"
#include "core/print/slot_store.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace core::print {

namespace {

/** R-PRT-005 gives these as starting values; its sources have none. */
constexpr const char *STARTING_VALUE = "Starting value of R-PRT-005, to be checked against the maker's data sheet";

constexpr std::array MATERIALS{
    Material{.name = "PLA", .density = 1.24, .source = STARTING_VALUE},
    Material{.name = "PETG", .density = 1.27, .source = STARTING_VALUE},
    Material{.name = "ABS", .density = 1.04, .source = STARTING_VALUE},
    Material{.name = "ASA", .density = 1.07, .source = STARTING_VALUE},
    Material{.name = "TPU", .density = 1.21, .source = STARTING_VALUE},
};

/** Walls and top and bottom layers, as a thickness in mm (R-PRT-005 C3); the rest is infill. */
constexpr double SKIN = 1.2, INFILL = 0.15;

/** What a slot holds. */
struct Filament {
    std::string material{DEFAULT_MATERIAL};
    std::string colour{DEFAULT_COLOUR};
};

std::map<int, Filament> filaments_of(const Model &model) {
    std::map<int, Filament> result;
    for (const auto &item : list_of(model, "filaments"))
        if (const auto *entry = item.as<json::Object>())
            result[number_in(*entry, "slot", 0)] = {text_in(*entry, "material", DEFAULT_MATERIAL),
                                                    text_in(*entry, "colour", DEFAULT_COLOUR)};
    return result;
}

json::Value number(double value) { return json::Value{value}; }

/** A body's faces with a slot of their own, sorted by what became of them. */
struct FacesNow {
    json::Array found, guessed;
    int lost = 0;
    std::set<int> slots; ///< Of those found.
};

FacesNow faces_now(const json::Object &entry, const attach::Body *named, const std::map<int, Filament> &filaments) {
    FacesNow result;
    const auto list = entry.find("faces");
    if (list == entry.end() || !list->second.as<json::Array>())
        return result;
    for (const auto &face : *list->second.as<json::Array>()) {
        const auto name = attach::part_name_from(face.member("face"));
        const auto *slot_value = face.member("slot");
        if (!name || !slot_value || !slot_value->as<double>())
            continue;
        const auto outcome = named ? named->find(kernel::Part::face, *name, naming::Takes::several) : naming::Outcome{};
        if (outcome.state == naming::Outcome::State::lost || outcome.numbers.empty()) {
            ++result.lost;
            continue;
        }
        const int slot = static_cast<int>(*slot_value->as<double>());
        json::Array numbers;
        for (const auto number_now : outcome.numbers)
            numbers.push_back(number(number_now));
        const auto filament = filaments.find(slot);
        json::Object one{{"numbers", {std::move(numbers)}},
                         {"slot", number(slot)},
                         {"colour", {filament == filaments.end() ? std::string(DEFAULT_COLOUR) : filament->second.colour}}};
        if (outcome.state == naming::Outcome::State::found) {
            result.found.push_back({std::move(one)});
            result.slots.insert(slot);
        } else { // a guess never moves a colour by itself
            result.guessed.push_back({std::move(one)});
        }
    }
    return result;
}

/** The grams of one of a body, from its shape now; 0 when it has none. */
double grams_of(const Model &model, const std::string &body, double density) {
    const auto made = shape(model, body);
    if (!made || !*made)
        return 0;
    const auto measures = kernel::measure(**made);
    return measures ? grams(measures->volume, measures->surface, density) : 0;
}

double density_of(const std::string &material) {
    const auto *found = find_material(material);
    return found ? found->density : MATERIALS.front().density;
}

json::Array materials_json() {
    json::Array result;
    for (const auto &material : MATERIALS)
        result.push_back({json::Object{
            {"name", {std::string(material.name)}}, {"density", number(material.density)}, {"source", {std::string(material.source)}}}});
    return result;
}

} // namespace

std::span<const Material> materials() { return MATERIALS; }

const Material *find_material(std::string_view name) {
    const auto found = std::ranges::find_if(MATERIALS, [&](const Material &material) { return material.name == name; });
    return found == MATERIALS.end() ? nullptr : &*found;
}

double printed_volume(double volume, double area) {
    const double skin = std::min(volume, area * SKIN);
    return skin + INFILL * (volume - skin);
}

double grams(double volume, double area, double density) { return printed_volume(volume, area) / 1000 * density; }

std::string about_grams(double grams) {
    if (grams < 1)
        return "under 1 g";
    return "about " + std::to_string(static_cast<long long>(std::llround(grams))) + " g";
}

int usual_quantity(const assembly::Placings &placings, const std::string &part) { return std::max(1, static_cast<int>(placings.of(part))); }

int quantity_of(const assembly::Placings &placings, const std::string &part, const json::Object &entry) {
    return number_in(entry, "quantity", usual_quantity(placings, part));
}

json::Value read_slot_map(const Session &session, const json::Value & /*args*/) { return slot_map_of(*session.document().snapshot()); }

std::string filament_of(const Model &model, const std::string &body) {
    const auto filaments = filaments_of(model);
    const auto found = filaments.find(number_in(entry_of(list_of(model, "bodies"), "body", json::Value{body}), "slot", 1));
    return found == filaments.end() ? Filament{}.material : found->second.material;
}

json::Value slot_map_of(const Model &model) {
    const auto filaments = filaments_of(model);
    const auto filament = [&](int slot) {
        const auto found = filaments.find(slot);
        return found == filaments.end() ? Filament{} : found->second;
    };
    const int on_printer = printer_slots(model);
    const auto bodies_list = list_of(model, "bodies");
    const auto named = attach::bodies_of(model);
    const assembly::Placings placings(model);
    std::map<int, double> total;
    std::set<int> used;
    json::Array bodies, notes;
    for (const auto &body : printed_bodies(model)) { // a reference is not printed, nor a body made otherwise (R-TYPE-010)
        const auto entry = entry_of(bodies_list, "body", json::Value{body.id});
        const int slot = number_in(entry, "slot", 1), quantity = quantity_of(placings, body.part, entry);
        const auto held = filament(slot);
        const double one = grams_of(model, body.id, density_of(held.material));
        total[slot] += one * quantity; // faces in other slots count in the body's (R-PRT-005 C4)
        used.insert(slot);
        const auto name = body_name(model, body.id, body.name, body.part);
        const auto with_name = named(body.id);
        auto faces = faces_now(entry, with_name.get(), filaments);
        used.insert(faces.slots.begin(), faces.slots.end());
        json::Object item{{"id", {body.id}},           {"name", {name}},
                          {"part", {body.part}},       {"slot", number(slot)},
                          {"quantity", number(quantity)}, {"colour", {held.colour}},
                          {"grams", number(one)},      {"faces", {std::move(faces.found)}},
                          {"toCheck", {std::move(faces.guessed)}}, {"lostFaces", number(faces.lost)}};
        if (placings.placed())
            item.emplace("placed", number(static_cast<double>(placings.of(body.part))));
        if (slot > on_printer)
            item.emplace("message", json::Value{"slot " + std::to_string(slot) + " is not on this printer"});
        if (faces.lost > 0)
            notes.push_back(json::Value{name + ": a face with a slot of its own is gone, so that slot was dropped."});
        bodies.push_back({std::move(item)});
    }
    std::set<int> listed;
    for (int slot = 1; slot <= std::min(on_printer, MOST_SLOTS); ++slot)
        listed.insert(slot);
    listed.insert(used.begin(), used.end());
    json::Array list;
    for (const int slot : listed) {
        const auto held = filament(slot);
        const double sum = total.contains(slot) ? total.at(slot) : 0.0;
        list.push_back({json::Object{{"slot", number(slot)},
                                     {"material", {held.material}},
                                     {"colour", {held.colour}},
                                     {"grams", number(sum)},
                                     {"about", {about_grams(sum)}},
                                     {"onPrinter", {slot <= on_printer}}}});
    }
    json::Object result{{"slots", number(on_printer)},
                        {"materials", {materials_json()}},
                        {"filaments", {std::move(list)}},
                        {"bodies", {std::move(bodies)}},
                        {"notes", {std::move(notes)}},
                        {"oneColour", {on_printer == 1 && used.size() > 1}}};
    if (model.printer)
        result.emplace("printer", json::Value{json::Object{{"id", {model.printer->id}}, {"name", {model.printer->name}}}});
    return {std::move(result)};
}

} // namespace core::print
