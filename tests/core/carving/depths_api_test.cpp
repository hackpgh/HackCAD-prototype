/**
 * @file
 * Depth pictures through the C interface (R-CAM-031, R-CAM-032): hc_depths.h.
 */
#include "pictures.h"

#include "core/json.h"
#include "core/schema.h"

#include <cstddef>
#include <fstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "core/temporary.h"
#include "hackcad/hc_api.h"

namespace {

std::string written(const Temporary &folder, const std::string &name, const std::string &bytes) {
    const auto path = folder.path(name);
    std::ofstream(path, std::ios::binary) << bytes;
    return path;
}

struct Told {
    std::string kept;
    json::Value report;
};

Told told(const hc_depths *depths) {
    const char *kept = nullptr, *report = nullptr;
    EXPECT_EQ(hc_get_depths(depths, &kept, &report), HC_OK);
    Told made{kept, *json::parse(report)};
    const auto wrong = schema::check(made.report, *schema::definition("depth_report"));
    EXPECT_FALSE(wrong) << *wrong;
    return made;
}

int stop(void *, double) { return 1; }

int count(void *user, double done) {
    auto &all = *static_cast<std::vector<double> *>(user);
    all.push_back(done);
    return 0;
}

} // namespace

TEST(depths_api, a_file_is_read_kept_shown_and_saved) {
    const Temporary folder;
    const auto path = written(folder, "a picture \xC3\xA4.dat", pictures::ramp_png(1024, 256, 16));
    hc_depths *depths = nullptr;
    std::vector<double> done;
    ASSERT_EQ(hc_read_depths(path.c_str(), &count, &done, &depths), HC_OK) << hc_last_error();
    EXPECT_FALSE(done.empty());
    const auto first = told(depths);
    EXPECT_EQ(json::write(first.report).find("picture \xC3\xA4"), std::string::npos) << "nothing of its name is kept";
    EXPECT_EQ(first.kept.find("dat"), std::string::npos);

    const unsigned char *grey = nullptr;
    size_t columns = 0, rows = 0;
    ASSERT_EQ(hc_grey_of_depths(depths, &grey, &columns, &rows), HC_OK);
    EXPECT_EQ(columns, 1024U);
    EXPECT_EQ(grey[0], 0);
    EXPECT_EQ(grey[columns - 1], 255);

    const unsigned char *bytes = nullptr;
    size_t size = 0;
    ASSERT_EQ(hc_write_depths(depths, &bytes, &size), HC_OK);
    EXPECT_EQ(pictures::read(std::string(reinterpret_cast<const char *>(bytes), size)).samples, core::carving::depths_from(first.kept)->samples);

    hc_depths *again = nullptr;
    ASSERT_EQ(hc_open_depths(first.kept.c_str(), &again), HC_OK);
    EXPECT_EQ(told(again).kept, first.kept);
    hc_free_depths(again);
    hc_free_depths(depths);
    hc_free_depths(nullptr);
}

TEST(depths_api, what_cannot_be_read_is_refused_with_the_reason) {
    const Temporary folder;
    auto *depths = reinterpret_cast<hc_depths *>(1);
    EXPECT_EQ(hc_read_depths(folder.path("nowhere.png").c_str(), nullptr, nullptr, &depths), HC_BAD_FILE);
    EXPECT_EQ(depths, nullptr);
    EXPECT_NE(std::string(hc_last_error()), "");
    EXPECT_EQ(hc_read_depths(written(folder, "a.png", "just text").c_str(), nullptr, nullptr, &depths), HC_BAD_FILE);
    EXPECT_NE(std::string(hc_last_error()).find("PNG, JPEG and TIFF"), std::string::npos);
    EXPECT_EQ(hc_read_depths(written(folder, "b.png", pictures::ramp_png(600, 600, 8)).c_str(), &stop, nullptr, &depths), HC_STOPPED);
    EXPECT_EQ(hc_read_depths(nullptr, nullptr, nullptr, &depths), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_open_depths("{}", &depths), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_get_depths(nullptr, nullptr, nullptr), HC_BAD_ARGUMENT);
}

TEST(depths_api, pixels_of_the_shell_are_taken_with_the_same_limits) {
    std::vector<unsigned char> rgb;
    for (int i = 0; i < 4 * 3; ++i)
        for (const auto value : {255, 0, 0})
            rgb.push_back(static_cast<unsigned char>(value));
    hc_depths *depths = nullptr;
    ASSERT_EQ(hc_take_pixels(rgb.data(), 4, 3, 12, &depths), HC_OK);
    const auto samples = core::carving::depths_from(told(depths).kept)->samples;
    EXPECT_NEAR(samples[0] / 65535.0, 0.299, 0.0001) << "red by its luminance";
    hc_free_depths(depths);
    EXPECT_EQ(hc_take_pixels(rgb.data(), 20'000, 20'000, 60'000, &depths), HC_BAD_FILE);
    EXPECT_EQ(hc_take_pixels(rgb.data(), 4, 3, 8, &depths), HC_BAD_ARGUMENT);
    // Without pixels it only says whether the size is taken, before a picture is unpacked.
    EXPECT_EQ(hc_take_pixels(nullptr, 4, 3, 0, &depths), HC_OK);
    EXPECT_EQ(depths, nullptr);
    EXPECT_EQ(hc_take_pixels(nullptr, 20'000, 20'000, 0, &depths), HC_BAD_FILE);
}
