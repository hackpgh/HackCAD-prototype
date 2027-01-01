/**
 * @file
 * Reads a board and the 3D models that it names from the disk (R-ELEC-020 C1, C3, C5).
 *
 * A board comes from anybody, so what it names is opened only in the folder of the board and in KiCad's own folders of 3D models; a
 * model elsewhere is named and not touched.
 */
#pragma once

#include "core/electronics/kicad_read.h"
#include "core/electronics/linked_models.h"
#include "core/kernel/step.h"
#include "core/refusal.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <variant>

namespace core::electronics {

/** The most bytes of one 3D model, and of all that one board names. */
inline constexpr std::size_t MOST_MODEL_BYTES = 50'000'000, MOST_BYTES_OF_MODELS = 300'000'000;

/** The value of a variable of the environment; nothing when it is not set. */
using Variable = std::function<std::optional<std::string>(const std::string &name)>;
/** That of this process. */
std::optional<std::string> environment(const std::string &name);

/** Finds the models that the board at this path names. */
FindModel models_of(const std::string &board_path, const Variable &variable = environment);

/** Reads the board at a path, a `.kicad_pcb` or a STEP file. The reason of a refusal is empty when `watch` stopped it. */
std::variant<BoardRead, Refusal> read_board_file(const std::string &path, const kernel::Watch &watch = {});

} // namespace core::electronics
