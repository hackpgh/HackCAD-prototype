/**
 * @file
 * A file that is brought in (R-XCH-006, R-XCH-008): read into one JSON object, `import_file` in hc_schema.json, which another process
 * can make and hand over, and the command `import` made from it. Bringing it in as a part or a reference, and the units of a mesh, are
 * chosen after the reading.
 */
#pragma once

#include "core/json.h"
#include "core/kernel/step.h"
#include "core/refusal.h"

#include <optional>
#include <string>
#include <string_view>
#include <variant>

namespace core::exchange {

/** The most bytes a file may have. */
inline constexpr std::size_t MOST_BYTES = std::size_t{1} << 30;

/**
 * Reads a file by its ending: STEP, STL, OBJ or 3MF. Everything that is later done with its shapes is done here once, so that a file
 * that the kernel cannot take is found now.
 * @param name of the file, without folders
 * @return the import, or why there is none; the reason is empty when `watch` stopped it
 */
std::variant<json::Value, Refusal> read_import_file(const std::string &name, std::string_view bytes, const kernel::Watch &watch = {});

/** What the sheet shows of an import: `import_report` in hc_schema.json. */
json::Value report_of(const json::Value &import);

/** The triangles to draw; of a mesh with the scale that was chosen. */
std::variant<kernel::Mesh, Refusal> preview_of(const json::Value &import, double scale);

/** The arguments of the command `import`. */
json::Value command_of(const json::Value &import, const std::string &as, double scale);

} // namespace core::exchange
