/**
 * @file
 * Import through the C interface (R-XCH-006, R-XCH-008): reading a file, handing the result to another process, and the command for it.
 */
#include "hackcad/hc_api.h"

#include "core/disk.h"
#include "core/electronics/linked.h"
#include "core/electronics/linked_files.h"
#include "core/exchange/import_file.h"
#include "core/hc_support.h"
#include "core/json.h"
#include "core/schema.h"

#include <cmath>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <variant>

using hc_support::fail;
using hc_support::OwnedMesh;
using hc_support::run;

namespace exchange = core::exchange;

/** What was read from a file. */
struct hc_import {
    json::Value file;                  ///< `import_file` in hc_schema.json.
    std::string report, text, command; ///< The texts that were given last.
    bool is_board = false;             ///< Then `file` is `linked_file`.
};

namespace {

/** Whether a unit is one that a length can have. */
bool is_scale(double scale) { return std::isfinite(scale) && scale > 0 && scale <= 1e6; }

} // namespace

hc_status hc_read_import(const char *path, hc_import_progress progress, void *user, hc_import **import) {
    if (import)
        *import = nullptr;
    if (!path || !import)
        return fail(HC_BAD_ARGUMENT, "hc_read_import needs a file and a place for the answer.");
    return run([&] {
        const auto file = disk::native(path);
        std::error_code problem;
        if (!std::filesystem::is_regular_file(file, problem))
            return fail(HC_BAD_FILE, "It is not a file.");
        if (std::filesystem::file_size(file, problem) > exchange::MOST_BYTES)
            return fail(HC_BAD_FILE, "It is larger than 1 GB.");
        auto bytes = disk::read(path);
        if (const auto *refusal = std::get_if<core::Refusal>(&bytes))
            return fail(HC_BAD_FILE, refusal->reason.c_str());
        auto read = exchange::read_import_file(disk::utf8(file.filename()), std::get<std::string>(bytes),
                                               [&](double done) { return progress && progress(user, done) != 0; });
        if (const auto *refusal = std::get_if<core::Refusal>(&read))
            return refusal->reason.empty() ? fail(HC_STOPPED, "The import was stopped.") : fail(HC_BAD_FILE, refusal->reason.c_str());
        *import = new hc_import{std::get<json::Value>(std::move(read)), {}, {}, {}, false};
        return HC_OK;
    });
}

hc_status hc_read_board(const char *path, const char *saved, hc_import_progress progress, void *user, hc_import **board) {
    if (board)
        *board = nullptr;
    if (!path || !saved || !board)
        return fail(HC_BAD_ARGUMENT, "hc_read_board needs a file, when it was saved and a place for the answer.");
    return run([&] {
        auto read = core::electronics::read_board_file(path, [&](double done) { return progress && progress(user, done) != 0; });
        if (const auto *refusal = std::get_if<core::Refusal>(&read))
            return refusal->reason.empty() ? fail(HC_STOPPED, "The reading was stopped.") : fail(HC_BAD_FILE, refusal->reason.c_str());
        auto &found = std::get<core::electronics::BoardRead>(read);
        found.link.path = path;
        found.link.saved = saved;
        json::Object geometry;
        for (auto &[hash, text] : found.shapes)
            geometry.emplace(hash, json::Value{std::move(text)});
        *board = new hc_import{{json::Object{{"board", core::electronics::to_json(found.link)}, {"geometry", {std::move(geometry)}}}}, {}, {}, {}, true};
        return HC_OK;
    });
}

hc_status hc_pack_import(hc_import *import, const char **text) {
    if (text)
        *text = nullptr;
    if (!import || !text)
        return fail(HC_BAD_ARGUMENT, "hc_pack_import needs an import and a place for the text.");
    return run([&] {
        auto &kept = import->text;
        kept = json::write(import->file);
        *text = kept.c_str();
        return HC_OK;
    });
}

hc_status hc_open_import(const char *text, hc_import **import) {
    if (import)
        *import = nullptr;
    if (!text || !import)
        return fail(HC_BAD_ARGUMENT, "hc_open_import needs a text and a place for the answer.");
    return run([&] {
        auto file = json::parse(text);
        if (!file || schema::check(*file, *schema::definition("import_file")))
            return fail(HC_BAD_ARGUMENT, "The text is not one of hc_pack_import().");
        *import = new hc_import{std::move(*file), {}, {}, {}, false};
        return HC_OK;
    });
}

hc_status hc_report_import(hc_import *import, const char **report) {
    if (report)
        *report = nullptr;
    if (!import || import->is_board || !report)
        return fail(HC_BAD_ARGUMENT, "hc_report_import needs an import and a place for the report.");
    return run([&] {
        auto &kept = import->report;
        kept = json::write(exchange::report_of(import->file));
        *report = kept.c_str();
        return HC_OK;
    });
}

hc_status hc_import_mesh(const hc_import *import, double scale, const hc_mesh **mesh) {
    if (mesh)
        *mesh = nullptr;
    if (!import || import->is_board || !mesh || !is_scale(scale))
        return fail(HC_BAD_ARGUMENT, "hc_import_mesh needs an import, a scale above 0 and a place for the mesh.");
    return run([&] {
        const auto made = exchange::preview_of(import->file, scale);
        if (const auto *refusal = std::get_if<core::Refusal>(&made))
            return fail(HC_NO_SHAPE, refusal->reason.c_str());
        *mesh = new OwnedMesh(std::get<kernel::Mesh>(made));
        return HC_OK;
    });
}

hc_status hc_import_command(hc_import *import, int as_reference, double scale, const char **args) {
    if (args)
        *args = nullptr;
    if (!import || import->is_board || !args || !is_scale(scale))
        return fail(HC_BAD_ARGUMENT, "hc_import_command needs an import, a scale above 0 and a place for the arguments.");
    return run([&] {
        auto &kept = import->command;
        kept = json::write(exchange::command_of(import->file, as_reference != 0 ? "reference" : "part", scale));
        *args = kept.c_str();
        return HC_OK;
    });
}

void hc_free_import(hc_import *import) { delete import; }
