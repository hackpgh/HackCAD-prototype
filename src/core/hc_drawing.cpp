/**
 * @file
 * Reading an SVG or DXF file through the C interface (R-FEAT-027), on whichever thread the caller has for it.
 */
#include "hackcad/hc_api.h"

#include "core/artwork/artwork.h"
#include "core/artwork/drawing.h"
#include "core/artwork/font.h"
#include "core/disk.h"
#include "core/hc_support.h"
#include "core/json.h"

#include <cstddef>
#include <filesystem>
#include <string>
#include <system_error>
#include <variant>

using hc_support::fail;
using hc_support::run;

/** What was read from a file, as the texts that are given. */
struct hc_drawing {
    std::string kept, report;
};

// trace: R-FEAT-027.C1, C7
hc_status hc_read_drawing(const char *path, hc_drawing **drawing) {
    if (drawing)
        *drawing = nullptr;
    if (!path || !drawing)
        return fail(HC_BAD_ARGUMENT, "hc_read_drawing needs a file and a place for the answer.");
    return run([&] {
        const auto file = disk::native(path);
        std::error_code problem;
        if (!std::filesystem::is_regular_file(file, problem))
            return fail(HC_BAD_FILE, "It is not a file.");
        if (std::filesystem::file_size(file, problem) > core::artwork::MOST_DRAWING_BYTES)
            return fail(HC_BAD_FILE, core::artwork::too_large_a_file().reason.c_str());
        const auto bytes = disk::read(path);
        if (const auto *refusal = std::get_if<core::Refusal>(&bytes))
            return fail(HC_BAD_FILE, refusal->reason.c_str());
        const auto read = core::artwork::read_drawing(disk::utf8(file.filename()), std::get<std::string>(bytes));
        if (const auto *refusal = std::get_if<core::Refusal>(&read))
            return fail(HC_BAD_FILE, refusal->reason.c_str());
        const auto &found = std::get<core::artwork::Drawing>(read);
        *drawing = new hc_drawing{core::artwork::kept_text(found), json::write(core::artwork::report_json(found))};
        return HC_OK;
    });
}

hc_status hc_get_drawing(const hc_drawing *drawing, const char **kept, const char **report) {
    if (!drawing || !kept || !report)
        return fail(HC_BAD_ARGUMENT, "hc_get_drawing needs a drawing and places for its texts.");
    *kept = drawing->kept.c_str();
    *report = drawing->report.c_str();
    return HC_OK;
}

const unsigned char *hc_built_in_font(size_t *size) {
    const auto file = core::artwork::built_in_font_file();
    if (size)
        *size = file.size();
    return reinterpret_cast<const unsigned char *>(file.data());
}

void hc_free_drawing(hc_drawing *drawing) { delete drawing; }
