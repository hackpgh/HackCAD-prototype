#include "core/electronics/schematic_kept.h"

#include "core/json_fields.h"

#include <optional>
#include <string>
#include <utility>

namespace core::electronics {

using schematic::STEP;

std::optional<schematic::At> symbol_place(const json::Value &value) {
    const auto &at = *value.as<json::Array>();
    if (at.size() != 2)
        return std::nullopt;
    return schematic::At{int(*at[0].as<double>()) * STEP, int(*at[1].as<double>()) * STEP};
}

KeptSchematic kept_schematic_of(const json::Value &value) {
    KeptSchematic kept{.iec = json_fields::text_of(value, "style") == "iec", .places = {}, .unknown = json_fields::others(value, {"style", "places"})};
    if (const auto *places = value.member("places"))
        for (const auto &[part, place] : *places->as<json::Object>())
            if (const auto at = symbol_place(*place.member("at"))) // a symbol without a place gets one from HackCAD
                kept.places.emplace(part, schematic::Kept{.at = *at, .turn = int(json_fields::number_of(place, "turn", 0))});
    return kept;
}

json::Value to_json(const KeptSchematic &kept) {
    json::Object known{{"style", {std::string(kept.iec ? "iec" : "ansi")}}};
    if (!kept.places.empty()) {
        json::Object places;
        for (const auto &[part, place] : kept.places) {
            json::Object one{{"at", {json::Array{{double(place.at.x / STEP)}, {double(place.at.y / STEP)}}}}};
            if (place.turn != 0)
                one.emplace("turn", json::Value{double(place.turn)});
            places.emplace(part, json::Value{std::move(one)});
        }
        known.emplace("places", json::Value{std::move(places)});
    }
    return json_fields::joined(kept.unknown, std::move(known));
}

} // namespace core::electronics
