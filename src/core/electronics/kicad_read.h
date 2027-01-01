/**
 * @file
 * Reads a board file of KiCad, `.kicad_pcb` (R-ELEC-020 C1 to C4, C8). Written after the public description of the format at
 * https://dev-docs.kicad.org/en/file-formats/sexpr-pcb/ and https://dev-docs.kicad.org/en/file-formats/sexpr-intro/ (for KiCad from 6.0,
 * last changed 2025-02-22, checked 2026-12-31). What is not read is named in Linked::left_out.
 */
#pragma once

#include "core/electronics/linked.h"
#include "core/electronics/linked_models.h"
#include "core/kernel/step.h"
#include "core/refusal.h"

#include <cstdint>
#include <map>
#include <string>
#include <variant>

namespace core::electronics {

/** The versions of KiCad whose files are read: the current one and the one before (R-ELEC-020 C2). */
inline constexpr int OLDEST_KICAD = 9, NEWEST_KICAD = 10;

/** The version of KiCad that writes a file with this number; 0 for one after NEWEST_KICAD, 6 for that one and all before it. */
int kicad_of(std::int64_t format);

/** A board as it was read, without IDs, and the texts of the shapes of its parts by their hash. */
struct BoardRead {
    Linked link;
    std::map<std::string, std::string> shapes;
};

/**
 * Reads the text of a file. Refused with `kicad_version_not_supported: ` and the version, or with the line of the first problem; the
 * reason is empty when `watch` stopped it.
 */
std::variant<BoardRead, Refusal> read_kicad(const std::string &name, std::string text, const FindModel &find, const kernel::Watch &watch = {});

} // namespace core::electronics
