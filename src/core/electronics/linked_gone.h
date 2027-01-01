/**
 * @file
 * Names what a file of KiCad no longer has, where something in the project was built on it (R-ELEC-021 C6).
 */
#pragma once

#include "core/model.h"

#include <map>
#include <string>
#include <string_view>

namespace core::electronics {

/** The parts and holes that are gone from the linked boards of a project, by the name that references have for them. */
class GoneItems {
  public:
    explicit GoneItems(const Model &model);
    /**
     * A sentence about those that a text refers to, which is the JSON of a feature or the path of a pick: `J1 is no longer in
     * pocket-arcade.kicad_pcb.` Empty when it refers to none.
     */
    [[nodiscard]] std::string named_in(std::string_view text) const;
    [[nodiscard]] bool empty() const { return items_.empty(); }

  private:
    struct Item {
        std::string name, file;
    };
    std::map<std::string, Item> items_; ///< By `board_component-4`, or `board-1/hole-2` for a hole.
};

} // namespace core::electronics
