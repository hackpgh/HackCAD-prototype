// The blank of a playback as triangles (R-CAM-021).
#include "../mesh_checks.h"
#include "core/cam/stock_picture.h"
#include "table_program.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <vector>

using namespace cam_work;

namespace {

double volume_of(const cam::Stock &stock) {
    const auto &grid = stock.top.grid();
    double sum = 0;
    for (int row = 0; row < grid.rows; ++row)
        for (int column = 0; column < grid.columns; ++column)
            sum += std::max(0.0, stock.thickness(column, row));
    return sum * grid.cell * grid.cell;
}

struct Seen {
    double volume = 0, agreement = 1, cut = 0;
};
Seen look(const cam::StockPicture &picture) {
    Seen seen;
    for (std::size_t tile = 0; tile < picture.tiles(); ++tile) {
        const auto mesh = picture.tile(tile);
        const auto facts = checks::look_at(mesh);
        seen.volume += facts.volume;
        seen.agreement = std::min(seen.agreement, facts.least_agreement);
        seen.cut += static_cast<double>(std::ranges::count_if(mesh.triangles, [](const auto &one) { return one.face == static_cast<std::uint32_t>(cam::Skin::cut); }));
    }
    return seen;
}

bool same(const kernel::Mesh &one, const kernel::Mesh &two) {
    return std::ranges::equal(one.points, two.points, [](const auto &a, const auto &b) { return a.position == b.position && a.normal == b.normal; }) &&
           std::ranges::equal(one.triangles, two.triangles, [](const auto &a, const auto &b) { return a.points == b.points && a.face == b.face; });
}

} // namespace

// What encloses a volume and faces outward everywhere is what is left of the blank, without a hole in it.
TEST(stock_picture, it_encloses_what_is_left_of_the_blank) {
    Simulated mill(shaped(60, 40, 12, {{box(10, 10, 40, 30), -5}}), {.margin = 6, .above = 1});
    mill.add("pocket", mill.floors(), flat(6));
    mill.add("contour", mill.walls(), flat(6), cutting({{"side", text("outside")}, {"tabs", tabs(4, 6, 3)}}));
    const auto result = cam::simulate(mill.program());
    ASSERT_TRUE(result.playback) << result.reason;
    auto &playback = *result.playback;
    cam::StockPicture picture(playback.at(-1).stock);
    double before = 1e300;
    for (const double part : {0.0, 0.2, 0.6, 1.0}) {
        const auto now = playback.at(playback.length() * part);
        picture.show(now.stock);
        const auto seen = look(picture);
        const double volume = volume_of(now.stock);
        EXPECT_NEAR(seen.volume, volume, volume * 1e-4) << part;
        EXPECT_GT(seen.agreement, 0) << part;
        EXPECT_LT(volume, before);
        EXPECT_EQ(seen.cut > 0, part > 0) << part;
        before = volume;
    }
}

TEST(stock_picture, only_the_tiles_that_look_different_are_named) {
    Simulated mill(shaped(120, 90, 12, {{box(10, 10, 100, 80), -5}}), {.margin = 6});
    mill.add("pocket", mill.floors(), flat(6));
    const auto result = cam::simulate(mill.program());
    ASSERT_TRUE(result.playback) << result.reason;
    auto &playback = *result.playback;
    const auto fresh = playback.at(-1).stock;
    cam::StockPicture picture(fresh);
    EXPECT_EQ(picture.show(fresh).size(), picture.tiles());
    EXPECT_TRUE(picture.show(fresh).empty());
    std::vector<kernel::Mesh> kept;
    for (std::size_t tile = 0; tile < picture.tiles(); ++tile)
        kept.push_back(picture.tile(tile));
    std::size_t renewed = 0, asked = 0;
    for (double at = 0; at <= playback.length() + 3; at += 3, ++asked) {
        const auto now = playback.at(at).stock;
        for (const auto tile : picture.show(now)) {
            kept[tile] = picture.tile(tile);
            ++renewed;
        }
        cam::StockPicture whole(fresh);
        whole.show(now);
        for (std::size_t tile = 0; tile < picture.tiles(); ++tile)
            ASSERT_TRUE(same(kept[tile], whole.tile(tile))) << at << " s, tile " << tile;
    }
    EXPECT_LT(renewed, asked * picture.tiles() / 2);
}

// trace: R-CAM-021/TC-1
TEST(stock_picture, the_router_table_plays_at_fifty_times_the_speed) {
    RouterTable table;
    const auto result = cam::simulate(router_table(table));
    ASSERT_TRUE(result.playback) << result.reason;
    auto &playback = *result.playback;
    cam::StockPicture picture(playback.at(-1).stock);
    // The slowest part of the job is somewhere, so 30 s of playing begin at more than one place.
    std::vector<double> frames;
    std::size_t triangles = 0;
    for (const double from : {0.0, 0.1, 0.5, 0.8}) {
        const double begin = playback.length() * from;
        for (const auto tile : picture.show(playback.at(begin).stock))
            triangles = std::max(triangles, picture.tile(tile).triangles.size());
        for (int frame = 1; frame <= 30 * 60; ++frame) {
            const auto start = std::chrono::steady_clock::now();
            for (const auto tile : picture.show(playback.at(begin + frame * 50 / 60.0).stock))
                triangles = std::max(triangles, picture.tile(tile).triangles.size());
            frames.push_back(seconds_since(start));
        }
    }
    std::ranges::sort(frames);
    const auto at = [&](double part) { return frames[static_cast<std::size_t>(part * static_cast<double>(frames.size() - 1))]; };
    RecordProperty("median_us", static_cast<int>(at(0.5) * 1e6));
    RecordProperty("p95_us", static_cast<int>(at(0.95) * 1e6));
    RecordProperty("worst_us", static_cast<int>(frames.back() * 1e6));
    RecordProperty("triangles_of_a_tile", static_cast<int>(triangles));
    EXPECT_LE(at(0.95), 1 / 60.0);
}
