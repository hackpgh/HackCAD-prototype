#include "core/cam/board_commands.h"

#include "core/cam/board_job.h"
#include "core/cam/board_layers.h"
#include "core/cam/board_lines.h"
#include "core/cam/board_update.h"
#include "core/drawing/change_sheet.h"
#include "core/eval/key.h"
#include "core/eval/model_steps.h"
#include "core/stock/cut.h"

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {
namespace {

using Outcome = std::variant<Applied, Refusal>;
using drawing::field_in;

/** What a note says, with the name of its layer in front. */
std::string sentence(const LayerNote &note) {
    if (note.layer.empty())
        return note.text;
    return std::string(note.layer == "top" ? "Top copper" : note.layer == "bottom" ? "Bottom copper" : note.layer == "holes" ? "Holes" : "Outline") + ": " + note.text;
}

// trace: R-CAM-035.C1, R-CAM-036.C1
Outcome import_board(const Model &before, const json::Value &args) {
    auto layers = layers_in(args);
    recall_lines(before, layers);
    auto imported = cam::import_board(layers, before.units);
    if (const auto *note = std::get_if<LayerNote>(&imported))
        return Refusal{sentence(*note)};
    const auto &board = std::get<ImportedBoard>(imported).board;
    json::Object named;
    if (auto name = field_in<std::string>(args, "name"))
        named.emplace("name", json::Value{*std::move(name)});
    auto made = stock::add_part(before, json::Value{std::move(named)}, {.type = MILLED_BOARD, .step = "Board", .part = "Board"}, nullptr, [&](Model &model, Feature &feature) -> std::optional<Refusal> {
        auto text = text_of(board);
        const auto hash = eval::text_of(eval::sha256(text));
        model.geometry.insert_or_assign(hash, std::make_shared<const std::string>(std::move(text)));
        feature.params.insert_or_assign("data", json::Value{hash});
        if (auto lines = kept_lines(std::get<ImportedBoard>(imported)))
            feature.params.insert_or_assign("lines", *std::move(lines));
        const auto free = stock::free_place(before);
        const auto corner = eval::model_steps::numbers_of(&free, 2);
        feature.params.insert_or_assign("at", eval::model_steps::numbers({1, 0, 0, 0, 1, 0, 0, 0, 1, corner.at(0) + board.form.shape.width / 2, corner.at(1) + board.form.shape.height / 2, 0}));
        return {};
    });
    auto *applied = std::get_if<Applied>(&made);
    const auto *wanted = args.member("job");
    if (!applied || !wanted)
        return made;
    auto job = *wanted->as<json::Object>();
    job.insert_or_assign("body", json::Value{applied->model.parts.back()->features.front()->id});
    const auto name = applied->name;
    auto done = add_board_job(std::move(*applied), json::Value{std::move(job)});
    if (auto *both = std::get_if<Applied>(&done))
        both->name = name;
    return done;
}

Outcome add_board_job_command(const Model &before, const json::Value &args) { return add_board_job({before, {}}, args); }

} // namespace

BoardLayers layers_in(const json::Value &args) {
    BoardLayers layers;
    const auto file = [&](const char *name) -> std::optional<LayerFile> {
        const auto *given = args.member(name);
        if (!given)
            return {};
        return LayerFile{.name = drawing::text_in(*given, "name"), .text = drawing::text_in(*given, "text"), .unit = drawing::text_in(*given, "unit"), .lines = drawing::text_in(*given, "lines")};
    };
    layers.top = file("top");
    layers.bottom = file("bottom");
    layers.holes = file("holes");
    layers.outline = file("outline");
    layers.thickness = field_in<double>(args, "thickness").value_or(layers.thickness);
    layers.copper = field_in<double>(args, "copper").value_or(layers.copper);
    layers.bottom_from_below = field_in<bool>(args, "bottomFromBelow").value_or(false);
    return layers;
}

std::vector<Command> board_commands() {
    return {{"import_board", &import_board, &always_needs_bodies}, {"add_board_job", &add_board_job_command, &always_needs_bodies}, {"mill_board", &mill_board, &always_needs_bodies}, {"update_board_job", &update_board_job, &always_needs_bodies}};
}

} // namespace core::cam
