/**
 * @file
 * The document, so far a list of extruded blocks: just enough for the C interface to reach the geometry. The document
 * store with its command log, undo and events (A-DOC-1) takes its place.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core {

/** Why a command was refused, in plain words, with the name of the field. */
struct Refusal {
    std::string reason;
};

/** A document that changes only through commands. */
class Document {
  public:
    /** Runs one command written as JSON and returns the new revision; a refused command changes nothing. */
    std::variant<std::uint64_t, Refusal> execute(std::string_view command);

    /** Computes the shape of a body, such as `extrude-1`; nothing when there is no such body. */
    std::optional<kernel::Result<kernel::Shape>> shape(std::string_view body) const;

  private:
    /** The settings of one `add_extrude`, in mm. */
    struct Block {
        double width = 0, depth = 0, distance = 0;
    };

    std::vector<Block> blocks_;
};

} // namespace core
