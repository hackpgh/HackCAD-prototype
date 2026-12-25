#include "core/drawing/hole_table.h"

#include "core/drawing/holes.h"
#include "core/drawing/sheet.h"
#include "core/json_fields.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

using json_fields::joined;
using json_fields::number_of;
using json_fields::others;
using json_fields::text_of;
using json_fields::yes;

/** Holes this near to each other are at the same place (mm). */
constexpr double SAME_PLACE = 1e-3;

/** What made a hole, without which of its places it is: that number changes when a place before it is removed. */
std::string maker(const std::string &key) { return key.substr(0, key.rfind("/point-")); }

} // namespace

std::string letter_at(std::size_t number) {
    constexpr std::string_view LETTERS = "ABCDEFGHJKLMNPRSTUVWXYZ";
    const auto first = number / LETTERS.size();
    return (first ? std::string(1, LETTERS[(first - 1) % LETTERS.size()]) : std::string()) + LETTERS[number % LETTERS.size()];
}

std::vector<HoleTag> tagged(const std::vector<HoleTag> &before, const std::vector<FacingHole> &holes) {
    std::map<std::string, int> balance; // by maker, how many more holes it has than tags
    for (const auto &tag : before)
        balance[maker(tag.key)] -= tag.gone ? 0 : 1;
    for (const auto &hole : holes)
        ++balance[maker(hole.key)];
    std::vector<std::optional<HoleTag>> given(holes.size());
    std::vector<bool> used(before.size());
    const auto give = [&](const std::function<bool(const HoleTag &, const FacingHole &)> &fits) {
        for (std::size_t i = 0; i < holes.size(); ++i)
            for (std::size_t j = 0; j < before.size() && !given[i]; ++j)
                if (!used[j] && before[j].kind == holes[i].kind && fits(before[j], holes[i])) {
                    given[i] = before[j];
                    used[j] = true;
                }
    };
    const auto same_place = [](const HoleTag &tag, const FacingHole &hole) {
        return std::hypot(tag.at.x - hole.at.x, tag.at.y - hole.at.y) < SAME_PLACE;
    };
    give([&](const HoleTag &tag, const FacingHole &hole) { return !tag.gone && tag.key == hole.key && same_place(tag, hole); });
    give([&](const HoleTag &tag, const FacingHole &hole) { return !tag.gone && balance[maker(hole.key)] != 0 && same_place(tag, hole); });
    give([](const HoleTag &tag, const FacingHole &hole) { return !tag.gone && tag.key == hole.key; });
    give(same_place);

    std::map<std::string, std::pair<std::string, int>> letters; // by kind, with the highest number so far
    for (const auto &tag : before) {
        auto &letter = letters[tag.kind];
        letter = {tag.letter, std::max(letter.second, tag.number)};
    }
    std::vector<HoleTag> all;
    for (std::size_t i = 0; i < holes.size(); ++i) {
        auto &tag = given[i];
        if (!tag) {
            const auto [letter, fresh] = letters.try_emplace(holes[i].kind);
            for (std::size_t next = 0; fresh && letter->second.first.empty(); ++next)
                if (const auto one = letter_at(next); std::none_of(letters.begin(), letters.end(), [&](const auto &other) { return other.second.first == one; }))
                    letter->second.first = one;
            tag = HoleTag{.key = {}, .kind = holes[i].kind, .at = {}, .letter = letter->second.first, .number = ++letter->second.second};
        }
        tag->key = holes[i].key;
        tag->at = holes[i].at;
        tag->gone = false;
        all.push_back(*tag);
    }
    for (std::size_t j = 0; j < before.size(); ++j)
        if (!used[j]) {
            all.push_back(before[j]);
            all.back().gone = true;
        }
    return all;
}

json::Value to_json(const HoleTable &table) {
    json::Array tags;
    for (const auto &tag : table.tags) {
        json::Object one{{"hole", {tag.key}}, {"kind", {tag.kind}}, {"at", point_json(tag.at)}, {"letter", {tag.letter}}, {"number", {static_cast<double>(tag.number)}}};
        if (tag.gone)
            one.emplace("gone", json::Value{true});
        tags.push_back({std::move(one)});
    }
    json::Object known{{"id", {table.id}}, {"view", {table.view}}, {"x", {table.x}}, {"y", {table.y}}, {"tags", {std::move(tags)}}};
    if (table.origin) {
        known.emplace("origin", to_json(*table.origin));
        known.emplace("originAt", point_json(table.origin_at));
    }
    return joined(table.unknown, std::move(known));
}

HoleTable hole_table_of(const json::Value &value) {
    HoleTable table{.id = text_of(value, "id"), .view = text_of(value, "view"), .x = number_of(value, "x", 0), .y = number_of(value, "y", 0), .tags = {}};
    if (const auto *origin = value.member("origin"))
        table.origin = anchor_of(*origin);
    table.origin_at = point_of(value, "originAt");
    if (const auto *tags = value.member("tags"); tags && tags->as<json::Array>())
        for (const auto &one : *tags->as<json::Array>())
            table.tags.push_back({.key = text_of(one, "hole"),
                                  .kind = text_of(one, "kind"),
                                  .at = point_of(one, "at"),
                                  .letter = text_of(one, "letter"),
                                  .number = static_cast<int>(number_of(one, "number", 1)),
                                  .gone = yes(one, "gone", false)});
    table.unknown = others(value, {"id", "view", "x", "y", "origin", "originAt", "tags"});
    return table;
}

} // namespace core::drawing
