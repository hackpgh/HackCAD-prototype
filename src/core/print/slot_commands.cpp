/**
 * @file
 * The commands of the slot map: `set_slot`, `set_filament` and `set_quantity` (R-PRT-004 C1, C2, C6; R-PRT-005 C1, C4).
 */
#include "core/attach/body.h"
#include "core/bodies.h"
#include "core/eval/plan.h"
#include "core/print/orient_views.h"
#include "core/print/plates.h"
#include "core/print/process.h"
#include "core/print/slot_store.h"
#include "core/print/slots.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::print {

namespace {

using Outcome = std::variant<Applied, Refusal>;

int whole(const json::Value &args, std::string_view name) { return static_cast<int>(std::lround(*args.member(name)->as<double>())); }

const std::string &text(const json::Value &args, std::string_view name) { return *args.member(name)->as<std::string>(); }

/** A body that is printed, as the view lists it; nothing when there is none. */
std::optional<eval::Body> printed_body(const Model &model, const std::string &id) {
    for (auto &body : printed_bodies(model))
        if (body.id == id)
            return body;
    return std::nullopt;
}

json::Value body_key(const std::string &id) { return json::Value{id}; }

/** The faces of an entry, without the one that is the same face as `number` of the body now. */
json::Array other_faces(const json::Object &entry, const attach::Body *named, std::uint32_t number) {
    json::Array kept;
    const auto found = entry.find("faces");
    const auto *faces = found == entry.end() ? nullptr : found->second.as<json::Array>();
    if (!faces)
        return kept;
    for (const auto &face : *faces) {
        const auto name = attach::part_name_from(face.member("face"));
        if (name && named) {
            const auto now = named->find(kernel::Part::face, *name, naming::Takes::several);
            if (now.state != naming::Outcome::State::lost && std::ranges::find(now.numbers, number) != now.numbers.end())
                continue;
        }
        kept.push_back(face);
    }
    return kept;
}

/** Leaves out what has the default: slot 1, no faces of its own. */
void tidy(json::Object &entry) {
    if (number_in(entry, "slot", 1) == 1)
        entry.erase("slot");
    if (const auto found = entry.find("faces"); found != entry.end() && found->second.as<json::Array>() && found->second.as<json::Array>()->empty())
        entry.erase(found);
}

Outcome slot_of_face(const Model &before, const eval::Body &body, double number, int slot) {
    const auto clicked = attach::clicked_face(before, body.id, number);
    if (const auto *why = std::get_if<std::string>(&clicked))
        return Refusal{*why};
    const auto &picked = std::get<attach::ClickedFace>(clicked);
    const auto named = attach::bodies_of(before)(body.id);
    auto name = picked.name;
    if (!name.seen && named) // what it looks like, so that it is found again after a change (A-NAME-1)
        name.seen = named->looks(kernel::Part::face, {picked.face}, name.path);
    auto entry = entry_of(list_of(before, "bodies"), "body", body_key(body.id));
    entry.insert_or_assign("body", body_key(body.id));
    auto faces = other_faces(entry, named.get(), picked.face);
    if (slot > 0)
        faces.push_back({json::Object{{"face", attach::to_json(name)}, {"slot", {static_cast<double>(slot)}}}});
    entry.insert_or_assign("faces", json::Value{std::move(faces)});
    tidy(entry);
    Applied result{before, body_name(before, body.id, body.name, body.part)};
    store_entry(result.model, "bodies", "body", std::move(entry));
    return result;
}

/** Sets the slot of a body, or of one face of it (R-PRT-004 C1, C2, C6). */
Outcome set_slot(const Model &before, const json::Value &args) {
    const auto body = printed_body(before, text(args, "body"));
    if (!body)
        return Refusal{"There is no body " + text(args, "body") + "."};
    const int slot = whole(args, "slot");
    if (const auto *face = args.member("face"))
        return slot_of_face(before, *body, *face->as<double>(), slot);
    if (slot < 1)
        return Refusal{"A body needs a slot from 1 to " + std::to_string(MOST_SLOTS) + "."};
    auto entry = entry_of(list_of(before, "bodies"), "body", body_key(body->id));
    entry.insert_or_assign("body", body_key(body->id));
    entry.insert_or_assign("slot", json::Value{static_cast<double>(slot)});
    tidy(entry);
    Applied result{before, body_name(before, body->id, body->name, body->part)};
    store_entry(result.model, "bodies", "body", std::move(entry));
    return result;
}

bool is_colour(const std::string &colour) {
    return colour.size() == 7 && colour.front() == '#' &&
           std::all_of(colour.begin() + 1, colour.end(), [](unsigned char c) { return std::isxdigit(c) != 0; });
}

/** Sets what a slot holds (R-PRT-005 C1). */
Outcome set_filament(const Model &before, const json::Value &args) {
    const json::Value key{static_cast<double>(whole(args, "slot"))};
    auto entry = entry_of(list_of(before, "filaments"), "slot", key);
    entry.insert_or_assign("slot", key);
    if (const auto *material = args.member("material"))
        entry.insert_or_assign("material", *material);
    if (const auto *colour = args.member("colour")) {
        auto upper = *colour->as<std::string>();
        if (!is_colour(upper))
            return Refusal{"A colour is written #RRGGBB, such as #FFFFFF for white."};
        std::ranges::transform(upper, upper.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        entry.insert_or_assign("colour", json::Value{upper});
    }
    Applied result{before, "Slot " + std::to_string(whole(args, "slot"))};
    store_entry(result.model, "filaments", "slot", std::move(entry));
    return result;
}

/** Sets how many of a body are printed (R-PRT-005 C4). */
Outcome set_quantity(const Model &before, const json::Value &args) {
    const auto body = printed_body(before, text(args, "body"));
    if (!body)
        return Refusal{"There is no body " + text(args, "body") + "."};
    const int quantity = whole(args, "quantity");
    if (quantity < 1)
        return Refusal{std::string("A body is printed at least once. To leave it out, change its process.")};
    auto entry = entry_of(list_of(before, "bodies"), "body", body_key(body->id));
    entry.insert_or_assign("body", body_key(body->id));
    if (quantity == usual_quantity(assembly::Placings(before), body->part))
        entry.erase("quantity"); // it follows the assembly again
    else
        entry.insert_or_assign("quantity", json::Value{static_cast<double>(quantity)});
    tidy(entry);
    Applied result{before, body_name(before, body->id, body->name, body->part)};
    store_entry(result.model, "bodies", "body", std::move(entry));
    return result;
}

bool slot_needs_bodies(const json::Value &args) { return args.member("face") != nullptr; }

} // namespace

std::vector<Command> commands() {
    std::vector<Command> all{{"set_slot", &set_slot, &slot_needs_bodies}, {"set_filament", &set_filament}, {"set_quantity", &set_quantity}};
    for (const auto &more : {process_commands(), orient_commands(), plate_commands()})
        all.insert(all.end(), more.begin(), more.end());
    return all;
}

} // namespace core::print
