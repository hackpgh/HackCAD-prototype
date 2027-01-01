// What the commands `link_board` and `reload_board` take, from a file written by a test.
#pragma once

#include "core/electronics/kicad_read.h"
#include "core/electronics/linked.h"
#include "core/electronics/step_board.h"
#include "core/json.h"
#include "core/schema.h"

#include "kicad_board.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

namespace linked_work {

using core::electronics::BoardRead;

inline const core::electronics::FindModel NO_MODELS = [](const std::string &) { return core::Refusal{"model_missing"}; };

/** What the commands take as `file`. */
inline std::string packed(BoardRead read, const std::string &path) {
    read.link.path = path;
    read.link.file = path.substr(path.rfind('/') + 1);
    read.link.saved = "2026-12-31T14:32:05";
    json::Object geometry;
    for (const auto &[hash, text] : read.shapes)
        geometry.emplace(hash, json::Value{text});
    const json::Value file{json::Object{{"board", core::electronics::to_json(read.link)}, {"geometry", {std::move(geometry)}}}};
    EXPECT_EQ(schema::check(file, *schema::definition("linked_file")).value_or(""), "");
    return json::write(file);
}
inline BoardRead board_in(std::variant<BoardRead, core::Refusal> read) {
    if (const auto *refused = std::get_if<core::Refusal>(&read))
        throw std::runtime_error(refused->reason);
    return std::get<BoardRead>(std::move(read));
}
inline std::string kicad(const kicad_board::Board &board, const std::string &path = "/boards/pocket-arcade.kicad_pcb") {
    return packed(board_in(core::electronics::read_kicad("pocket-arcade.kicad_pcb", board.text(), NO_MODELS)), path);
}
inline std::string step(const std::string &bytes) { return packed(board_in(core::electronics::read_step_board("arcade.step", bytes)), "/boards/arcade.step"); }

} // namespace linked_work
