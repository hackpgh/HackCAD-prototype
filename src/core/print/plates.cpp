#include "core/print/plates.h"

#include "core/eval/key.h"
#include "core/print/lying.h"
#include "core/print/pack.h"
#include "core/print/process.h"
#include "core/print/slot_store.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::print {
namespace {

using Outcome = std::variant<Applied, Refusal>;

/** That much overlap of two boxes, in mm, is the rounding of numbers, not an overlap. */
constexpr double TOUCH = 0.01;

/** What a slot holds. */
struct Held {
    std::string material, colour;
};

Held held_in(const Model &model, int slot) {
    const auto entry = entry_of(list_of(model, "filaments"), "slot", json::Value{static_cast<double>(slot)});
    return {text_in(entry, "material", DEFAULT_MATERIAL), text_in(entry, "colour", DEFAULT_COLOUR)};
}

/** The group of a body (C3, C4): the materials of its slots on a printer with several, else the material and colour of its slot. */
Held group_of(const Model &model, const json::Object &entry) {
    const int slot = number_in(entry, "slot", 1);
    const auto own = held_in(model, slot);
    if (printer_slots(model) <= 1)
        return own;
    std::set<std::string> materials{own.material};
    if (const auto found = entry.find("faces"); found != entry.end() && found->second.as<json::Array>())
        for (const auto &face : *found->second.as<json::Array>())
            if (const auto *number = face.member("slot"); number && number->as<double>())
                materials.insert(held_in(model, static_cast<int>(*number->as<double>())).material);
    std::string joined;
    for (const auto &material : materials)
        joined += (joined.empty() ? "" : "+") + material;
    return {joined, ""};
}

std::string group_name(const Held &group) { return group.colour.empty() ? group.material : group.material + " " + group.colour; }

/** What the plates depend on: the printer, and of each printed body its shape, orientation, quantity and group. */
std::string fingerprint(const Model &model, const std::vector<PrintedBody> &bodies) {
    eval::Hasher hash;
    hash.add(model.printer ? model.printer->id : std::string());
    if (const auto bed = bed_of(model))
        hash.add(bed->x).add(bed->y).add(bed->z);
    for (const auto &body : bodies) {
        hash.add(body.id).add(body.key ? eval::text_of(*body.key) : std::string("none"));
        const auto down = chosen_down(body.entry);
        hash.add(down ? json::write(vector_json(*down)) : std::string("auto"));
        hash.add(static_cast<double>(number_in(body.entry, "quantity", 1))).add(group_name(group_of(model, body.entry)));
    }
    return eval::text_of(hash.key());
}

json::Value over_json(const BedFit &fit) {
    json::Array over;
    for (const auto &one : fit.over)
        over.push_back({json::Object{{"axis", {std::string(1, one.axis)}}, {"by", {one.by}}}});
    return {std::move(over)};
}

/** One body as packed: where it lies and its box. */
json::Value placed_json(const PrintedBody &body, const Vec3 &down, const Placed &placed) {
    const auto [placement, size] = lying_at(*body.solid, down, placed.turned, placed.x, placed.y);
    return {json::Object{{"body", {body.id}},
                         {"copy", {static_cast<double>(placed.copy)}},
                         {"x", {placed.x}},
                         {"y", {placed.y}},
                         {"width", {size.x}},
                         {"depth", {size.y}},
                         {"turned", {placed.turned}},
                         {"at", placement_json(placement)}}};
}

const std::string &text(const json::Value &args, const char *name) { return *args.member(name)->as<std::string>(); }

double number(const json::Value &item, const char *name) {
    const auto *member = item.member(name);
    const auto *value = member ? member->as<double>() : nullptr;
    return value ? *value : 0;
}

Outcome set_plates(const Model &before, const json::Value &args) {
    const auto *packing = args.member("packing");
    Applied result{before, "Plates"};
    store_member(result.model, "packing", packing && packing->as<json::Object>() ? packing : nullptr);
    return result;
}

/** Whether two placed bodies overlap. */
bool overlap(double x, double y, double width, double depth, const json::Value &other) {
    return x < number(other, "x") + number(other, "width") - TOUCH && number(other, "x") < x + width - TOUCH &&
           y < number(other, "y") + number(other, "depth") - TOUCH && number(other, "y") < y + depth - TOUCH;
}

Outcome move_on_plate(const Model &before, const json::Value &args) {
    const auto *stored = member_of(before, "packing");
    const auto bed = bed_of(before);
    if (!stored || !stored->as<json::Object>() || !bed)
        return Refusal{std::string("Nothing is packed yet.")};
    auto packing = *stored->as<json::Object>();
    const auto &id = text(args, "body");
    const double copy = std::max(1.0, number(args, "copy")), x = number(args, "x"), y = number(args, "y");
    auto *plates = packing.contains("plates") ? std::get_if<json::Array>(&packing.at("plates").content) : nullptr;
    if (!plates)
        return Refusal{std::string("Nothing is packed yet.")};
    for (auto &plate : *plates) {
        auto *list = std::get_if<json::Object>(&plate.content);
        auto *bodies = list && list->contains("bodies") ? std::get_if<json::Array>(&list->at("bodies").content) : nullptr;
        if (!bodies)
            continue;
        for (auto &item : *bodies) {
            if (!item.member("body") || *item.member("body")->as<std::string>() != id || number(item, "copy") != copy)
                continue;
            const double width = number(item, "width"), depth = number(item, "depth");
            if (x < -TOUCH || y < -TOUCH || x + width > bed->x + TOUCH || y + depth > bed->y + TOUCH)
                return Refusal{std::string("That is off the bed.")};
            for (const auto &other : *bodies)
                if (&other != &item && overlap(x, y, width, depth, other))
                    return Refusal{std::string("Another body lies there.")};
            auto place = placement_from(item.member("at"));
            if (!place)
                return Refusal{std::string("The plates are from a newer HackCAD.")};
            place->shift = place->shift + Vec3{x - number(item, "x"), y - number(item, "y"), 0};
            auto &object = std::get<json::Object>(item.content);
            object.insert_or_assign("x", json::Value{x});
            object.insert_or_assign("y", json::Value{y});
            object.insert_or_assign("at", placement_json(*place));
            Applied result{before, "Plates"};
            const json::Value value{std::move(packing)};
            store_member(result.model, "packing", &value);
            return result;
        }
    }
    return Refusal{"There is no copy " + std::to_string(static_cast<int>(copy)) + " of " + id + " on the plates."};
}

/** The packing stored, with the names of the bodies and whether it is out of date. */
json::Value read_plates(const Session &session, const json::Value & /*args*/) {
    const auto model = session.document().snapshot();
    const auto *stored = member_of(*model, "packing");
    if (!stored || !stored->as<json::Object>())
        return {json::Object{{"packed", {false}}, {"outOfDate", {false}}, {"plates", {json::Array{}}}, {"leftOff", {json::Array{}}}}};
    const auto bodies = printed_now(*model, {}, {}, false);
    std::map<std::string, std::string> names;
    for (const auto &body : bodies ? *bodies : std::vector<PrintedBody>{})
        names.emplace(body.id, body.name);
    const auto *kept = stored->member("fingerprint");
    const bool out_of_date = !bodies || !kept || !kept->as<std::string>() || *kept->as<std::string>() != fingerprint(*model, *bodies);
    const auto named = [&](const json::Value *list) {
        json::Array result;
        for (const auto &item : list && list->as<json::Array>() ? *list->as<json::Array>() : json::Array{}) {
            auto object = item.as<json::Object>() ? *item.as<json::Object>() : json::Object{};
            const auto *id = item.member("body");
            const auto name = id && id->as<std::string>() ? names.find(*id->as<std::string>()) : names.end();
            object.insert_or_assign("name", json::Value{name == names.end() ? (id && id->as<std::string>() ? *id->as<std::string>() : "") : name->second});
            object.insert_or_assign("printed", json::Value{name != names.end()});
            result.push_back({std::move(object)});
        }
        return result;
    };
    json::Array plates;
    for (const auto &plate : stored->member("plates") && stored->member("plates")->as<json::Array>() ? *stored->member("plates")->as<json::Array>()
                                                                                                    : json::Array{}) {
        auto object = plate.as<json::Object>() ? *plate.as<json::Object>() : json::Object{};
        object.insert_or_assign("bodies", json::Value{named(plate.member("bodies"))});
        plates.push_back({std::move(object)});
    }
    return {json::Object{{"packed", {true}},
                         {"outOfDate", {out_of_date}},
                         {"plates", {std::move(plates)}},
                         {"leftOff", {named(stored->member("leftOff"))}}}};
}

json::Value read_pack_now(const Session &session, const json::Value &args) { return read_pack(*session.document().snapshot(), args, {}); }

/** The bodies as they lie, the pieces to pack and their groups; nothing when stopped. */
struct Lying {
    std::map<std::string, std::pair<const PrintedBody *, Vec3>> bodies;
    std::vector<Piece> pieces;
    std::map<std::string, Held> groups;
};

std::optional<Lying> lying_bodies(const Model &model, const std::vector<PrintedBody> &bodies, const std::function<bool()> &stop) {
    Lying result;
    const OrientOptions options{.limit = overhang_limit(model), .bed = bed_of(model), .most = 6};
    for (const auto &body : bodies) {
        if (!body.solid || body.solid->triangles.empty())
            continue;
        auto down = chosen_down(body.entry);
        if (!down) { // C5
            const auto found = orientations(*body.solid, options, stop);
            if (stop && stop())
                return std::nullopt;
            down = found && !found->candidates.empty() ? found->candidates.front().down : Vec3{0, 0, -1};
        }
        const auto size = lying_at(*body.solid, *down, false, 0, 0).second;
        const auto group = group_of(model, body.entry);
        result.groups.emplace(group_name(group), group);
        result.bodies.emplace(body.id, std::pair{&body, *down});
        for (int copy = 1; copy <= number_in(body.entry, "quantity", 1); ++copy)
            result.pieces.push_back({.body = body.id, .copy = copy, .size = size, .group = group_name(group)});
    }
    return result;
}

} // namespace

json::Value read_pack(const Model &model, const json::Value & /*args*/, const std::function<bool()> &stop) {
    const auto bed = bed_of(model);
    if (!bed)
        return {json::Object{{"message", {std::string("Pick a printer to pack its plates.")}}}};
    const auto bodies = printed_now(model, {}, stop);
    if (!bodies)
        return {json::Object{{"message", {std::string("Stopped")}}}};
    if (bodies->empty())
        return {json::Object{{"message", {std::string("Nothing to print yet")}}}};
    const auto lying = lying_bodies(model, *bodies, stop);
    if (!lying)
        return {json::Object{{"message", {std::string("Stopped")}}}};
    const auto packed = pack(lying->pieces, *bed);
    json::Array plates, left;
    for (const auto &plate : packed.plates) {
        json::Array placed;
        for (const auto &one : plate.placed) {
            const auto &[body, down] = lying->bodies.at(one.body);
            placed.push_back(placed_json(*body, down, one));
        }
        const auto &group = lying->groups.at(plate.group);
        json::Object object{{"material", {group.material}}, {"edge", {plate.edge}}, {"bodies", {std::move(placed)}}};
        if (!group.colour.empty())
            object.emplace("colour", json::Value{group.colour});
        plates.push_back({std::move(object)});
    }
    for (const auto &one : packed.left_off)
        left.push_back({json::Object{{"body", {one.body}}, {"over", over_json(one.fit)}, {"fitsIfTurned", {one.fit.fits_if_turned}}}});
    return {json::Object{{"packing", {json::Object{{"fingerprint", {fingerprint(model, *bodies)}},
                                                   {"plates", {std::move(plates)}},
                                                   {"leftOff", {std::move(left)}}}}}}};
}

std::vector<NamedView> plate_views() { return {{"print_pack", &read_pack_now}, {"print_plates", &read_plates}}; }

std::vector<ApartView> plate_apart_views() { return {{"print_pack", &read_pack}}; }

std::vector<Command> plate_commands() { return {{"set_plates", &set_plates}, {"move_on_plate", &move_on_plate}}; }

} // namespace core::print
