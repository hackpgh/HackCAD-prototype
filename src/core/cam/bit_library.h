/**
 * @file
 * The tool library (R-CAM-005, A-PROF-1): the bits of the starter set in `data/bits`, then those that a space keeps in `bits` of
 * its shared folder, then those of the member. A bit with the ID of an earlier one takes its place. The starter set is what makers
 * sell and publish numbers for, never a claim about what hangs in a drawer: only a bit of the space or the member is owned.
 */
#pragma once

#include "core/cam/bit.h"
#include "core/library/space_layer.h"
#include "core/profiles.h"
#include "core/refusal.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::cam {

/** The bits, and what was wrong with the files. */
struct Bits {
    std::vector<Bit> bits;
    std::vector<FaultyFile> faulty;
    std::string state = "none"; ///< As in library::SpaceLayer, and so `refused` and `copied`.
    std::string refused = {};
    std::string copied = {};
};

/** The starter set alone, made once. */
const Bits &starter_bits();

/** The real reader of the bits of a space. */
std::optional<library::SpaceFiles> read_space_bits(const std::string &space_folder);

/** The starter set with the bits of the space, or of its local copy while it is away (C6), and those of the member. */
Bits load_bits(const library::LayerReading &reading, const library::ReadSpaceFiles &read = &read_space_bits);

/** The bit with an ID, or null. */
const Bit *find(const std::vector<Bit> &bits, std::string_view id);

/**
 * Writes a bit as `bits/<id>.json` into a folder, over the file that has it already (C1). A bit without an ID is a new one, whose ID
 * is made of its name. One that cannot be right is refused with its field named (C2).
 */
std::optional<Refusal> save_bit(const std::string &folder, Bit bit, std::string *id = nullptr);

/** Takes a bit out of a folder; one of the starter set shows again as not owned. */
std::optional<Refusal> remove_bit(const std::string &folder, std::string_view id);

/** Why the bits of a space cannot be changed here; nothing when they can. */
std::optional<Refusal> refuse_space_bits(const std::string &space_folder);

/** The widths of the flat bits of the starter set, in mm, the widest first and each once: what an inlay can be cut with. */
const std::vector<double> &flat_widths();

/** A bit with what lists show of it: `library_bit` in the schema. */
json::Value library_json(const Bit &bit);

/** As `bit_library` in the schema says: the owned bits first, by their drawers (C7). */
json::Value to_json(const Bits &bits);

} // namespace core::cam
