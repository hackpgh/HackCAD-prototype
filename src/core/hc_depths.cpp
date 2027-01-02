/**
 * @file
 * Depth pictures through the C interface (R-CAM-031, R-CAM-032), on whichever thread the caller has for it.
 */
#include "hackcad/hc_api.h"

#include "core/carving/depths.h"
#include "core/disk.h"
#include "core/hc_support.h"
#include "core/json.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

using core::carving::Depths;
using hc_support::fail;
using hc_support::run;

/** A picture, and what is given of it. */
struct hc_depths {
    Depths depths;
    std::string kept, report;
    std::vector<unsigned char> grey; ///< What was given last.
    std::string file;                ///< Likewise.
};

namespace {

/** A file that is larger than this is refused before it is read: 100 million pixels of three colours in 16 bits need 600 MB. */
constexpr std::uintmax_t MOST_BYTES = std::uintmax_t{650} * 1000 * 1000;

hc_depths *made_of(Depths depths) {
    auto kept = core::carving::kept_text(depths);
    auto report = json::write(core::carving::report_json(depths));
    return new hc_depths{std::move(depths), std::move(kept), std::move(report), {}, {}};
}

/** Gives the picture, or why there is none. */
hc_status give(std::variant<Depths, core::Refusal> read, hc_depths **depths) {
    if (const auto *refusal = std::get_if<core::Refusal>(&read))
        return refusal->reason.empty() ? fail(HC_STOPPED, "The reading was stopped.") : fail(HC_BAD_FILE, refusal->reason.c_str());
    *depths = made_of(std::get<Depths>(std::move(read)));
    return HC_OK;
}

} // namespace

// trace: R-CAM-031.C1, C3, C10
hc_status hc_read_depths(const char *path, hc_import_progress progress, void *user, hc_depths **depths) {
    if (depths)
        *depths = nullptr;
    if (!path || !depths)
        return fail(HC_BAD_ARGUMENT, "hc_read_depths needs a file and a place for the answer.");
    return run([&] {
        const auto file = disk::native(path);
        std::error_code problem;
        if (!std::filesystem::is_regular_file(file, problem))
            return fail(HC_BAD_FILE, "It is not a file.");
        if (std::filesystem::file_size(file, problem) > MOST_BYTES)
            return fail(HC_BAD_FILE, "The picture is larger than 650 MB. Make it smaller in a picture editor.");
        auto bytes = disk::read(path);
        if (const auto *refusal = std::get_if<core::Refusal>(&bytes))
            return fail(HC_BAD_FILE, refusal->reason.c_str());
        return give(core::carving::read_picture(std::get<std::string>(std::move(bytes)), [&](double done) { return progress && progress(user, done) != 0; }),
                    depths);
    });
}

hc_status hc_take_pixels(const unsigned char *rgb, size_t width, size_t height, size_t stride, hc_depths **depths) {
    if (depths)
        *depths = nullptr;
    if (!depths)
        return fail(HC_BAD_ARGUMENT, "hc_take_pixels needs a place for the answer.");
    return run([&] {
        if (const auto refusal = core::carving::refused_size(width, height))
            return fail(HC_BAD_FILE, refusal->reason.c_str());
        if (!rgb)
            return HC_OK;
        if (stride < width * 3 || stride > core::carving::MOST_PIXELS * 4)
            return fail(HC_BAD_ARGUMENT, "A row of the pixels is not that long.");
        return give(core::carving::from_pixels({rgb, stride * (height - 1) + width * 3}, width, height, stride), depths);
    });
}

hc_status hc_open_depths(const char *kept, hc_depths **depths) {
    if (depths)
        *depths = nullptr;
    if (!kept || !depths)
        return fail(HC_BAD_ARGUMENT, "hc_open_depths needs a text and a place for the answer.");
    return run([&] {
        auto read = core::carving::depths_from(kept);
        if (!read)
            return fail(HC_BAD_ARGUMENT, "The text is not one of hc_get_depths().");
        *depths = made_of(*std::move(read));
        return HC_OK;
    });
}

hc_status hc_get_depths(const hc_depths *depths, const char **kept, const char **report) {
    if (!depths || !kept || !report)
        return fail(HC_BAD_ARGUMENT, "hc_get_depths needs a depth picture and places for its texts.");
    *kept = depths->kept.c_str();
    *report = depths->report.c_str();
    return HC_OK;
}

hc_status hc_grey_of_depths(hc_depths *depths, const unsigned char **pixels, size_t *columns, size_t *rows) {
    if (!depths || !pixels || !columns || !rows)
        return fail(HC_BAD_ARGUMENT, "hc_grey_of_depths needs a depth picture and places for its pixels and their number.");
    return run([&] {
        auto &grey = depths->grey;
        grey.clear();
        grey.reserve(depths->depths.samples.size());
        for (const auto sample : depths->depths.samples)
            grey.push_back(static_cast<unsigned char>(sample >> 8));
        *pixels = grey.data();
        *columns = depths->depths.columns;
        *rows = depths->depths.rows;
        return HC_OK;
    });
}

// trace: R-CAM-032.C7
hc_status hc_write_depths(hc_depths *depths, const unsigned char **bytes, size_t *size) {
    if (!depths || !bytes || !size)
        return fail(HC_BAD_ARGUMENT, "hc_write_depths needs a depth picture and places for the file and its size.");
    return run([&] {
        depths->file = core::carving::png_file(depths->depths);
        *bytes = reinterpret_cast<const unsigned char *>(depths->file.data());
        *size = depths->file.size();
        return HC_OK;
    });
}

void hc_free_depths(hc_depths *depths) { delete depths; }
