#include "core/exchange/three_mf_plan.h"

#include "core/messages.h"
#include "core/print/bed_check.h"
#include "core/print/lying.h"
#include "core/print/plates.h"
#include "core/print/slot_store.h"
#include "core/print/slots.h"
#include "core/title.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::exchange {
namespace {

/** The room between bodies laid side by side, in mm. */
constexpr double APART = 10;

const json::Array &array_of(const json::Value &value, const char *name) {
    static const json::Array none;
    const auto *member = value.member(name);
    const auto *array = member ? member->as<json::Array>() : nullptr;
    return array ? *array : none;
}

int whole(const json::Value &value, const char *name, int otherwise) {
    const auto *member = value.member(name);
    const auto *number = member ? member->as<double>() : nullptr;
    return number ? static_cast<int>(*number) : otherwise;
}

std::string text(const json::Value &value, const char *name) {
    const auto *member = value.member(name);
    const auto *string = member ? member->as<std::string>() : nullptr;
    return string ? *string : std::string();
}

/** What the slot map says of a body: its slot, its copies and the slots of its faces. */
struct Marked {
    int slot = 1, quantity = 1;
    std::map<std::uint32_t, int> faces;
};

std::map<std::string, Marked> marked_bodies(const json::Value &slots) {
    std::map<std::string, Marked> result;
    for (const auto &body : array_of(slots, "bodies")) {
        Marked one{.slot = whole(body, "slot", 1), .quantity = std::max(1, whole(body, "quantity", 1)), .faces = {}};
        for (const auto &face : array_of(body, "faces"))
            for (const auto &number : array_of(face, "numbers"))
                if (const auto *value = number.as<double>())
                    one.faces[static_cast<std::uint32_t>(*value)] = whole(face, "slot", one.slot);
        result.emplace(text(body, "id"), std::move(one));
    }
    return result;
}

/** A placement of the Print tab as 3MF writes it: the transpose of the turn, then the shift. */
Transform transform_of(const print::Placement &placement) {
    Transform result{};
    for (std::size_t row = 0; row < 3; ++row) {
        const auto &turn = placement.turn[row];
        const std::array along{turn.x, turn.y, turn.z};
        for (std::size_t column = 0; column < 3; ++column)
            result[3 * column + row] = along[column];
    }
    result[9] = placement.shift.x;
    result[10] = placement.shift.y;
    result[11] = placement.shift.z;
    return result;
}

/** Where a body's copies lie side by side, the first at `x`, each on the bed; gives where the next one starts. */
double side_by_side(const Facets &facets, std::size_t body, int copies, double x, std::vector<ItemIn3mf> &items) {
    std::array<double, 3> low{}, high{};
    low.fill(std::numeric_limits<double>::max());
    high.fill(std::numeric_limits<double>::lowest());
    for (const auto &point : facets.points)
        for (std::size_t axis = 0; axis < 3; ++axis) {
            low[axis] = std::min(low[axis], static_cast<double>(point[axis]));
            high[axis] = std::max(high[axis], static_cast<double>(point[axis]));
        }
    if (facets.points.empty())
        return x;
    for (int copy = 0; copy < copies; ++copy) {
        items.push_back({.body = body, .at = {1, 0, 0, 0, 1, 0, 0, 0, 1, x - low[0], -low[1], -low[2]}, .plate = 1});
        x += high[0] - low[0] + APART;
    }
    return x;
}

/** One file with these items: the bodies that they place, each once, in the order of the export. */
ThreeMfFile file_of(const std::vector<const Ready *> &bodies, const std::vector<std::pair<std::size_t, ItemIn3mf>> &items,
                    const std::map<std::string, Marked> &marks) {
    ThreeMfFile result;
    std::map<std::size_t, std::size_t> number; // by the body of the export, in the file
    for (std::size_t body = 0; body < bodies.size(); ++body)
        if (std::any_of(items.begin(), items.end(), [&](const auto &item) { return item.first == body; })) {
            number[body] = result.bodies.size();
            result.bodies.push_back(bodies[body]);
            const auto marked = marks.find(bodies[body]->id);
            const auto mark = marked == marks.end() ? Marked{} : marked->second;
            result.content.bodies.push_back(
                {.name = bodies[body]->name, .facets = &bodies[body]->checked.facets, .slot = mark.slot, .face_slots = mark.faces});
        }
    for (auto [body, item] : items) {
        item.body = number.at(body);
        result.content.items.push_back(item);
    }
    return result;
}

json::Value note(const char *id, json::Object values) { return messages::make(id, std::move(values)); }

/** A note that names bodies: "Pin", "Shell and Pin" or "Shell, Wing and Pin", with their count for its form. */
void note_names(json::Array &notes, const char *id, const std::vector<std::string> &names, json::Object values = {}) {
    if (names.empty())
        return;
    std::string list;
    for (std::size_t i = 0; i < names.size(); ++i)
        list += (i == 0 ? "" : i + 1 == names.size() ? " and " : ", ") + names[i];
    values["names"] = {list};
    values["count"] = {static_cast<double>(names.size())};
    notes.push_back(note(id, std::move(values)));
}

} // namespace

PrintMarks print_marks(const Model &model) {
    PrintMarks result{.slots = print::slot_map_of(model), .plates = print::plates_of(model), .chosen = {}, .bed_x = 0, .bed_y = 0};
    for (const auto &entry : print::list_of(model, "bodies"))
        if (entry.member("slot") && entry.member("body") && entry.member("body")->as<std::string>())
            result.chosen.push_back(*entry.member("body")->as<std::string>());
    if (const auto bed = print::bed_of(model)) {
        result.bed_x = bed->x;
        result.bed_y = bed->y;
    }
    return result;
}

ThreeMfPlan plan_3mf(const PrintMarks &marks, const std::vector<const Ready *> &bodies, Slicer slicer, const std::string &project) {
    ThreeMfPlan result;
    const auto marked = marked_bodies(marks.slots);
    std::map<std::string, std::size_t> index;
    std::vector<std::string> unchosen, over_16;
    int highest_over = 0;
    bool several = false; // slots: a body without one is only worth a word when others have one
    for (std::size_t body = 0; body < bodies.size(); ++body) {
        index.emplace(bodies[body]->id, body);
        const auto mark = marked.find(bodies[body]->id);
        if (std::find(marks.chosen.begin(), marks.chosen.end(), bodies[body]->id) == marks.chosen.end())
            unchosen.push_back(bodies[body]->name);
        int highest = mark == marked.end() ? 1 : mark->second.slot;
        for (const auto &[face, slot] : mark == marked.end() ? std::map<std::uint32_t, int>{} : mark->second.faces)
            highest = std::max(highest, slot);
        several = several || highest > 1;
        if (highest > MOST_PAINTED) {
            over_16.push_back(bodies[body]->name);
            highest_over = std::max(highest_over, highest);
        }
    }
    note_names(result.notes, "3mf slot over 16", over_16, {{"slot", {static_cast<double>(highest_over)}}});

    if (several) // UC-EXPORT-03 X2
        note_names(result.notes, "3mf slot 1", unchosen);

    // Copies by plate, from 1; only what the export has.
    std::map<int, std::vector<std::pair<std::size_t, ItemIn3mf>>> plates;
    const auto *packed = marks.plates.member("packed");
    const auto *out_of_date = marks.plates.member("outOfDate");
    const bool on_plates = packed && packed->as<bool>() && *packed->as<bool>() && !(out_of_date && *out_of_date->as<bool>());
    if (packed && packed->as<bool>() && *packed->as<bool>() && !on_plates)
        result.notes.push_back(note("3mf plates out of date", {{"count", {static_cast<double>(bodies.size())}}}));
    std::vector<bool> placed(bodies.size());
    int plate_number = 0;
    for (const auto &plate : on_plates ? array_of(marks.plates, "plates") : json::Array{}) {
        ++plate_number;
        for (const auto &one : array_of(plate, "bodies")) {
            const auto found = index.find(text(one, "body"));
            const auto at = print::placement_from(one.member("at"));
            if (found == index.end() || !at)
                continue;
            placed[found->second] = true;
            plates[plate_number].push_back({found->second, {.body = 0, .at = transform_of(*at), .plate = plate_number}});
        }
    }
    if (on_plates) {
        std::vector<std::string> left_out;
        for (std::size_t body = 0; body < bodies.size(); ++body)
            if (!placed[body])
                left_out.push_back(bodies[body]->name);
        note_names(result.notes, "3mf on no plate", left_out);
    } else {
        double x = 0;
        std::vector<ItemIn3mf> items;
        for (std::size_t body = 0; body < bodies.size(); ++body) {
            const auto mark = marked.find(bodies[body]->id);
            x = side_by_side(bodies[body]->checked.facets, body, mark == marked.end() ? 1 : mark->second.quantity, x, items);
        }
        for (const auto &item : items)
            plates[1].push_back({item.body, item});
    }

    const auto finish = [&](ThreeMfFile file, std::string name) {
        file.name = std::move(name);
        file.content.slicer = slicer;
        file.content.title = project;
        file.content.application = title() + " " + version();
        file.content.bed_x = marks.bed_x;
        file.content.bed_y = marks.bed_y;
        for (const auto &filament : array_of(marks.slots, "filaments"))
            file.content.slots[whole(filament, "slot", 1)] = {.material = text(filament, "material"), .colour = text(filament, "colour")};
        result.files.push_back(std::move(file));
    };
    if (plates.empty())
        return result;
    if (slicer == Slicer::bambu || !on_plates) { // one file with every plate (C2)
        std::vector<std::pair<std::size_t, ItemIn3mf>> all;
        for (const auto &[number, items] : plates)
            all.insert(all.end(), items.begin(), items.end());
        finish(file_of(bodies, all, marked), project);
    } else {
        for (const auto &[number, items] : plates) {
            auto file = file_of(bodies, items, marked);
            for (auto &item : file.content.items)
                item.plate = 1;
            finish(std::move(file), project + "-plate-" + std::to_string(number));
        }
    }
    return result;
}

} // namespace core::exchange
