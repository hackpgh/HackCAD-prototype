/**
 * @file
 * A bit of the tool library (M-CAM-3, R-CAM-005): what it is, its sizes as they were typed, where it hangs, and how it cuts each
 * material. Sizes stay in the unit they were entered in; mm() converts them without rounding. A job keeps a copy of each bit it
 * uses, so that a project knows its bits without the library.
 */
#pragma once

#include "core/json.h"
#include "core/units.h"

#include <array>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::cam {

/** How a bit cuts one material. */
struct Cutting {
    std::optional<double> chip_load = {};      ///< How much each cutting edge takes off per turn, in the unit of the bit.
    std::optional<double> depth_per_pass = {}; ///< In the unit of the bit.
    std::optional<double> speed = {};          ///< In rpm.
    std::string note = {};                     ///< Where the numbers come from, or what to know before relying on them.
    json::Object unknown = {};                 ///< Fields that this HackCAD does not know, as they were read.
};

/** Whose word counts for a bit. */
enum class BitOwner { built_in, space, member };

/** A bit. All lengths are in its `unit`. */
struct Bit {
    std::string id;
    std::string name;         ///< What the shop calls it.
    std::string type;         ///< One of BIT_TYPES.
    std::string flute = {};   ///< `upcut`, `downcut`, `compression` or `straight`; empty when nobody said.
    std::string unit = "mm";  ///< `in` or `mm`: as it was entered (C3).
    double diameter = 0;
    std::optional<double> angle = {};         ///< Of the whole tip, in degrees: V-bit, countersink, tapered ball and drill.
    std::optional<double> tip_width = {};     ///< Of the flat end of a V-bit; nothing when nobody said, 0 when it is sharp.
    std::optional<double> pitch = {};         ///< Of the thread that a tap cuts: how far it goes in with every turn.
    std::optional<double> corner_radius = {}; ///< Of a bull nose, a ball and the tip of a tapered ball.
    double cutting_length = 0;
    double reach = 0;         ///< How far it goes in before the holder touches.
    double shank = 0;
    int flutes = 0;
    bool centre_cutting = false; ///< Whether somebody marked it as one that cuts straight down (R-CAM-010 C5); most say nothing, and then it goes down in a slope.
    std::string drawer = {};
    bool in_drawer = true;    ///< False when the space knows the bit and does not have it (C5).
    std::map<std::string, Cutting, std::less<>> cutting = {}; ///< By one of MATERIALS.
    json::Object unknown = {}; ///< Fields that this HackCAD does not know, among them the sources of a built-in bit.
    BitOwner owner = BitOwner::built_in;
    std::string file = {};    ///< Its name without the folder; empty for a built-in one.

    /** A length of the bit in mm, exactly (C4). */
    double mm(double length) const { return unit == "in" ? length * 25.4 : length; }
    /** The diameter in mm. */
    double width() const { return mm(diameter); }
    /** Whether the space or the member has it (C5). */
    bool owned() const { return owner != BitOwner::built_in && in_drawer; }
};

/** Something with an ID in files and the word that people read. */
struct Word {
    std::string_view id;
    std::string_view name;
};
inline constexpr std::array<Word, 9> BIT_TYPES{{{"flat", "flat"}, {"ball", "ball"}, {"bull_nose", "bull nose"}, {"v_bit", "V-bit"}, {"tapered_ball", "tapered ball"},
                                                {"drill", "drill"}, {"countersink", "countersink"}, {"surfacing", "surfacing"}, {"tap", "tap"}}};
inline constexpr std::array<Word, 11> MATERIALS{{{"softwood", "softwood"}, {"hardwood", "hardwood"}, {"plywood", "plywood"}, {"mdf", "MDF"}, {"acrylic", "acrylic"},
                                                 {"hdpe", "HDPE"}, {"polycarbonate", "polycarbonate"}, {"aluminium", "aluminium"}, {"brass", "brass"}, {"steel", "steel"},
                                                 {"circuit_board", "circuit board"}}};

/** The word for an ID, or the ID itself when it is not listed. */
template <std::size_t Count> std::string word_for(const std::array<Word, Count> &words, std::string_view id) {
    for (const auto &one : words)
        if (one.id == id)
            return std::string(one.name);
    return std::string(id);
}

/** Why a bit cannot be used, naming the field (C2); nothing when it can. */
std::optional<std::string> problem_of(const Bit &bit);

/** `bit` in the schema: what a file of the library and a job keep, without `owner` and `file`. */
json::Value to_json(const Bit &bit);

/** Reads what the schema has checked already. */
Bit bit_of(const json::Value &value);
/** The bits of the library that came along in `bits`. */
std::vector<Bit> library_in(const json::Value &args);

/** Reads a bit of a file; the reason when it cannot be used. */
std::variant<Bit, std::string> read_bit(const json::Value &value);

/** A length of a bit as it was entered, such as `1/4 in` or `6 mm`. */
std::string size_text(const Bit &bit, double length);

/** A drill as people ask for it, in the words of the Hole tool: `#7 (0.201 in)`, or its diameter in mm when the tables have no name for it. */
std::string drill_text(double diameter, Units units);

/** What a bit is, such as `1/4 in flat upcut` or `60° V-bit, 1/2 in`. */
std::string kind_text(const Bit &bit);

} // namespace core::cam
