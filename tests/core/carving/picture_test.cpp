/**
 * @file
 * Reading picture files as depth pictures (R-CAM-031 C1 to C3, C10), also damaged ones and ones that were made to do harm.
 */
#include "pictures.h"

#include "core/carving/base64.h"
#include "core/carving/depths.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

namespace {

using namespace pictures;
using core::carving::from_base64;
using core::carving::grey_of;
using core::carving::WHITE;

/** 24 x 12 pixels of 16 bits as Python's zlib packed them, with a name in the file. */
const std::string FROM_ZLIB =
    "iVBORw0KGgoAAAANSUhEUgAAABgAAAAMEAAAAAANy/7qAAAAD3RFWHRBdXRob3IAc29tZWJvZHmKs+TfAAACV0lEQVR42gFMArP9AAAABR8KPg"
    "9dFHwZmx66I9ko+C4XMzY4VT10QpNHskzRUfBXD1wuYU1mbGuLcKp1yQACBQr1E+Uc1SXFHxQoBDD0OeQzMzwjRRNOA0dSUEJZMmIiW3FkYW1R"
    "dkFvkHiAgXAABAoYbR0vIfEmsyt1MDc0+Tm7Pn1DP0gBTMNRhVZHWwlfy2SNaU9uEXLTd5V8V4EZAAYPDkUWex6xJucvHSeyL+g4HkBUSIpBH0"
    "lVUYtZwWH3Woxiwmr4cy57ZHP5fC+EZQAIFBtgHwsitiZhKgwttzFiNQ04uDxjT69TWlcFWrBeW2IGZbFpXG0HcLJ0XYepi1QAChkQ2xedHl8l"
    "ISvjMqU5Z0ApRus+DETOS5BSUlkUX9ZmmG1adBx63nH/eMF/g4ZFAAweHZkfcyFNIyc0ojZ8OFY6MDwKTYVPX1E5UxNU7WZoaEJqHGv2bdB/S4"
    "Elgv+E2QAOIyJYJuwrgDAUNKg5PD3QQmRG+EuMUCBUtFlIXdxicGcEa5hwLHTAeVR96IJ8hxAAECgfGB5nLVcspiv1OuU6NDmDSHNHwlayVgFV"
    "UGRAY49i3nHOcR2ADX9cfquNm4zqABItI3olJibSKH45yzt3PSM+z0B7UchTdFUgVsxoGWnFa3FtHW7JgBaBwoNuhRqWZwAUMh/dK4gnkjM9L0"
    "c68kadQqdOUkpcVgdSEV28aWdlcXEcbSZ40YR8gIaMMYg7k+YAFjcj4iHsL5ctoTtMOVZHAUULUrZQwE7KXHVaf2gqZjRz33Hpf5R9notJiVOH"
    "XZUI1NbZyzswZN4AAAAASUVORK5CYII=";
/** The same pixels as LZW: the strip of a file that tiffutil of macOS wrote. */
const std::string FROM_TIFFUTIL =
    "gAAAAFD4KHwPLoUPgZTYeXQjbIofAuC4zGw4Ko9OhCSZHWRMaJReBXB5cFxhJpmNhrRZwVR1ZICAoKeoTcocaolYofCgoAgweg5cgzGY8EZFCZ"
    "OAZHKRQIRZGRiERbOJkMJtKJ2IJvSB4QCBOAEBQYNodF4heImWYrOowG40fI5XY+PpDH5IAJMYZRQpWI5bBJfZZkRppJ5uCJyaZ3Sp8K6BDIGB"
    "4OIoWPYeWImc4vDonWQvdA4DxAKhIRRBD5JKpRRZZYJhe5aRhiYRqfBzFx7MhzfJ8F6EMoICgbMAfBYiWwmMIqBgtW4xMQ1Bo4XA8MZPV5TLRX"
    "ApaWBeLZiAxlWJpLhtA5wWR0LqHVKLKgKDIQbYXToeL4lEIrcYyUocjOIAUiMdYfAYIhnCWSApCkLIKC+awzEwNotDoDg9G8OJ/jwYI/kGQwig"
    "YDwOkyD45hCJoRhOGhRBsPgcCsHQYB4BQmkKJ4viiHIpgmKh2jMNA0CENQODWew2mgP4lkCEpBH+QhsgcEYRCwEx2BWQAYAoGhUByHgemgIQyC"
    "MfAlkYKAQCoWgsiQLpuDEOAzgINZMDgFg6GAPIqD6dBBD4Q4IAgFAPgwDwzhaK4WFMFZ6h0codBoHJBiQOYjmEKxZCsAIqigMggDGR4xQyZw4g"
    "6QAGj+Lg/FWRpNkYdQJBaEY9BKEwTGkFA/ByZYdjuHoRh8Z4gD2KJkCmOgqhAKxmDQDI0mKNY4rKNxkkACxAmEQY3EKDRLDOCgZA+boVkQE5JB"
    "mHoXiOHR5CMTohFOJwpCULgrAOKQIi6Xg0jOMo4jiDg2hMPBokIPhAEMRgYkQHZJnMCwbhGcQQnYF5LhaUIdiYHK/ACIoFikWwoGAJxlC4OotD"
    "+NAVDMGg5m+OJ0j+Sg+k8RYkkSKZDi6SoEIC";

unsigned known(std::size_t x, std::size_t y) { return static_cast<unsigned>((x * 1311 + y * 517 + (x * y * y * 977) % 4001) % 65536); }

void expect_known(const Depths &read) {
    ASSERT_EQ(read.columns, 24U);
    ASSERT_EQ(read.rows, 12U);
    EXPECT_EQ(read.levels, 65536U);
    for (std::size_t y = 0; y < 12; ++y)
        for (std::size_t x = 0; x < 24; ++x)
            ASSERT_EQ(read.samples[y * 24 + x], known(x, y)) << x << ", " << y;
}

/** An LZW strip as the TIFF standard tells a writer to make it. */
std::string lzw(const std::string &bytes) {
    std::string made;
    std::uint32_t hold = 0;
    unsigned held = 0, bits = 9, next = 258;
    const auto put = [&](unsigned code) {
        hold = hold << bits | code;
        for (held += bits; held >= 8; held -= 8)
            made += static_cast<char>(static_cast<unsigned char>(hold >> (held - 8)));
    };
    std::map<std::string, unsigned> words;
    const auto clear = [&] {
        put(256);
        words.clear();
        for (unsigned i = 0; i < 256; ++i)
            words[std::string(1, static_cast<char>(static_cast<unsigned char>(i)))] = i;
        bits = 9;
        next = 258;
    };
    clear();
    std::string now;
    for (const char byte : bytes) {
        if (words.contains(now + byte)) {
            now += byte;
            continue;
        }
        put(words[now]);
        words[now + byte] = next++;
        if (next == 4095)
            clear();
        else if (next == 512 || next == 1024 || next == 2048)
            ++bits;
        now = std::string(1, byte);
    }
    put(words[now]);
    put(257);
    return made + static_cast<char>(static_cast<unsigned char>(hold << (8 - held)));
}

} // namespace

// trace: R-CAM-031.C1, C3
TEST(depth_pictures, files_of_other_programs_are_read_with_all_16_bits) {
    const auto png = *from_base64(FROM_ZLIB);
    ASSERT_NE(png.find("somebody"), std::string::npos);
    const auto read = pictures::read(png);
    expect_known(read);
    EXPECT_EQ(core::carving::kept_text(read).find("somebody"), std::string::npos);
    expect_known(pictures::read(file_of(Tiff{.width = 24, .height = 12, .bits = 16, .little = false, .packing = 5, .packed = *from_base64(FROM_TIFFUTIL)}, {})));
}

// trace: R-CAM-031.C1, C2
TEST(depth_pictures, every_kind_of_png_is_read) {
    for (const unsigned interlaced : {0U, 1U})
        for (const auto &[bits, kind] : std::vector<std::pair<unsigned, unsigned>>{{1, 0}, {2, 0}, {4, 0}, {8, 0}, {16, 0}, {8, 2}, {16, 2}, {8, 4}, {16, 4}, {8, 6}, {16, 6}}) {
            const unsigned most = (1U << bits) - 1;
            const Value value = [&](std::size_t x, std::size_t y, std::size_t c) { return static_cast<unsigned>((x * 7919 + y * 104729 + c * 31337 + x * x * y) & most); };
            const auto read = pictures::read(file_of(Png{.width = 13, .height = 11, .bits = bits, .kind = kind, .interlaced = interlaced}, value));
            ASSERT_EQ(read.samples.size(), 143U) << bits << " " << kind;
            EXPECT_EQ(read.levels, most + 1);
            EXPECT_EQ(read.coloured, kind == 2 || kind == 6);
            EXPECT_EQ(read.see_through, kind >= 4);
            for (std::size_t y = 0; y < 11; ++y)
                for (std::size_t x = 0; x < 13; ++x) {
                    const auto full = [&](std::size_t c) { return value(x, y, c) * (65535 / most); };
                    const bool colours = kind == 2 || kind == 6;
                    double grey = colours ? grey_of(full(0), full(1), full(2)) : full(0);
                    if (kind >= 4)
                        grey *= full(kind == 4 ? 1 : 3) / 65535.0;
                    ASSERT_NEAR(read.samples[y * 13 + x], grey, 0.51) << bits << " " << kind << " at " << x << ", " << y;
                }
        }
}

TEST(depth_pictures, colours_count_as_bright_as_they_look) {
    const Png png{.width = 4, .height = 2, .bits = 8, .kind = 3, .before = chunk("PLTE", std::string("\xFF\0\0\0\xFF\0\0\0\xFF\xFF\xFF\xFF", 12))};
    const auto read = pictures::read(file_of(png, [](std::size_t x, std::size_t, std::size_t) { return static_cast<unsigned>(x); }));
    EXPECT_NEAR(read.samples[0] / 65535.0, 0.299, 0.0001);
    EXPECT_NEAR(read.samples[1] / 65535.0, 0.587, 0.0001);
    EXPECT_NEAR(read.samples[2] / 65535.0, 0.114, 0.0001);
    EXPECT_EQ(read.samples[3], WHITE);
    EXPECT_EQ(read.levels, 4U);
    EXPECT_TRUE(read.coloured);
}

TEST(depth_pictures, what_is_see_through_counts_as_black) {
    const auto of_one = [](std::size_t x, std::size_t, std::size_t) { return static_cast<unsigned>(x * 50); };
    const auto read = pictures::read(file_of(Png{.width = 3, .height = 2, .before = chunk("tRNS", std::string("\0\x64", 2))}, of_one));
    EXPECT_EQ(read.samples[1], 50 * 257);
    EXPECT_EQ(read.samples[2], 0);
    EXPECT_TRUE(read.see_through);
}

TEST(depth_pictures, eight_bits_saved_as_sixteen_are_known) {
    const auto read = pictures::read(ramp_png(256, 4, 16));
    EXPECT_EQ(read.levels, 256U);
    EXPECT_EQ(pictures::read(ramp_png(300, 4, 16)).levels, 65536U);
}

// trace: R-CAM-031.C1, C3
TEST(depth_pictures, plain_tiff_is_read_in_every_form_that_is_promised) {
    for (const bool little : {true, false})
        for (const unsigned bits : {8U, 16U})
            for (const unsigned channels : {1U, 3U, 4U})
                for (const unsigned packing : {1U, 5U, 8U})
                    for (const unsigned predictor : {1U, 2U})
                        for (const std::uint32_t rows : {0U, 4U}) {
                            if ((packing == 1 && predictor == 2) || (packing == 5 && rows))
                                continue;
                            const unsigned most = (1U << bits) - 1;
                            const Value value = [&](std::size_t x, std::size_t y, std::size_t c) { return static_cast<unsigned>((x * 7919 + y * 15013 + c * 31337 + x * x * y * 77) & most); };
                            Tiff tiff{.width = 61, .height = 90, .bits = bits, .channels = channels, .shades = channels > 1 ? 2U : 1U, .little = little, .rows = rows, .packing = packing, .predictor = predictor};
                            if (packing == 5) { // the strip of the same file without packing
                                auto plain = tiff;
                                plain.packing = 1;
                                tiff.packed = lzw(file_of(plain, value).substr(8, 61UL * 90 * channels * (bits / 8)));
                            }
                            const auto read = pictures::read(file_of(tiff, value));
                            ASSERT_EQ(read.samples.size(), 61U * 90) << little << bits << " " << channels << packing << predictor << rows;
                            for (std::size_t y = 0; y < 90; ++y)
                                for (std::size_t x = 0; x < 61; ++x) {
                                    const auto full = [&](std::size_t c) { return value(x, y, c) * (65535 / most); };
                                    ASSERT_EQ(read.samples[y * 61 + x], channels == 1 ? full(0) : grey_of(full(0), full(1), full(2)))
                                        << little << bits << channels << packing << predictor << rows << " at " << x << ", " << y;
                                }
                        }
    const auto turned = pictures::read(file_of(Tiff{.width = 2, .height = 2, .shades = 0}, [](std::size_t x, std::size_t, std::size_t) { return static_cast<unsigned>(x * 255); }));
    EXPECT_EQ(turned.samples[0], WHITE) << "white is 0";
}

TEST(depth_pictures, a_kind_of_tiff_that_is_not_read_is_named) {
    const Value none = [](std::size_t, std::size_t, std::size_t) { return 0U; };
    const auto said = [&](Tiff tiff) { return refusal_of(file_of(tiff, none)); };
    EXPECT_NE(said({.width = 4, .height = 4, .more = {{322, 16}}}).find("stored in tiles"), std::string::npos);
    EXPECT_NE(said({.width = 4, .height = 4, .bits = 32}).find("32 bits"), std::string::npos);
    EXPECT_NE(said({.width = 4, .height = 4, .bits = 16, .more = {{339, 3}}}).find("not whole"), std::string::npos);
    EXPECT_NE(said({.width = 4, .height = 4, .more = {{259, 7}}}).find("its compression"), std::string::npos);
    EXPECT_NE(said({.width = 4, .height = 4, .shades = 3}).find("its kind of colours"), std::string::npos);
    EXPECT_NE(said({.width = 4, .height = 4, .channels = 3, .shades = 2, .more = {{284, 2}}}).find("stored apart"), std::string::npos);
}

// The pictures of TC-4, and others. trace: R-CAM-031.TC-4
TEST(depth_pictures, each_bad_file_has_a_reason_of_its_own) {
    EXPECT_EQ(refusal_of(""), "The file is empty.");
    EXPECT_NE(refusal_of("This is a list of things to buy.").find("none of them, whatever its name says"), std::string::npos);
    EXPECT_NE(refusal_of("\xFF\xD8\xFF\xE0 and so on").find("cannot read JPEG"), std::string::npos);
    const auto whole = ramp_png(64, 64, 8);
    EXPECT_NE(refusal_of(whole.substr(0, whole.size() / 2)).find("ends too early"), std::string::npos);
    const auto huge = PNG_START + head_of({.width = 20000, .height = 20000, .bits = 16});
    EXPECT_NE(refusal_of(huge).find("20000 x 20000 pixels. HackCAD reads at most 100 million"), std::string::npos) << refusal_of(huge);
    EXPECT_NE(refusal_of(PNG_START + head_of({.width = 0xFFFFFFFF, .height = 0xFFFFFFFF})).find("at most 100 million"), std::string::npos);
    EXPECT_NE(refusal_of(PNG_START + head_of({.width = 70000, .height = 2})).find("65,535"), std::string::npos);
    EXPECT_NE(refusal_of(PNG_START + head_of({.width = 0, .height = 5})).find("empty"), std::string::npos);
    EXPECT_NE(refusal_of(file_of(Tiff{.width = 20000, .height = 20000, .rows = 20000, .packed = "abc"}, {})).find("at most 100 million"), std::string::npos);
    auto flipped = whole;
    flipped[whole.size() / 2] ^= 1;
    EXPECT_NE(refusal_of(flipped).find("damaged"), std::string::npos);
    const auto short_of = PNG_START + head_of({.width = 64, .height = 64}) + chunk("IDAT", stored(std::string(65 * 30, '\0'))) + chunk("IEND", "");
    EXPECT_NE(refusal_of(short_of), "") << "fewer pixels than the head says";
    const auto filter = PNG_START + head_of({.width = 2, .height = 2}) + chunk("IDAT", stored(std::string("\7ab\0cd", 6))) + chunk("IEND", "");
    EXPECT_NE(refusal_of(filter).find("damaged"), std::string::npos);
}

TEST(depth_pictures, no_damage_does_harm) {
    std::mt19937 random(98);
    const Value value = [](std::size_t x, std::size_t y, std::size_t c) { return static_cast<unsigned>((x * 31 + y * 17 + c * 5) & 255); };
    const auto tiff = file_of(Tiff{.width = 20, .height = 20, .rows = 7, .packing = 8, .predictor = 2}, value);
    const auto packed = file_of(Tiff{.width = 24, .height = 12, .bits = 16, .little = false, .packing = 5, .packed = *from_base64(FROM_TIFFUTIL)}, {});
    const std::array files{*from_base64(FROM_ZLIB), file_of(Png{.width = 20, .height = 20, .kind = 6, .interlaced = 1}, value), tiff, packed};
    for (const auto &file : files)
        for (std::size_t size = 0; size < file.size(); size += 1 + file.size() / 400)
            static_cast<void>(core::carving::read_picture(file.substr(0, size), {}));
    for (int i = 0; i < 6000; ++i) {
        auto file = files[static_cast<std::size_t>(i) % files.size()];
        const auto changes = 1 + random() % 4;
        for (std::uint32_t k = 0; k < changes; ++k) {
            const bool head = random() % 2 != 0;
            const auto reach = head ? std::min<std::size_t>(file.size(), 200) : file.size();
            const auto at = random() % reach;
            file[i % 3 ? at : file.size() - 1 - at] = static_cast<char>(static_cast<unsigned char>(random()));
        }
        const auto read = core::carving::read_picture(file, {});
        if (const auto *made = std::get_if<Depths>(&read))
            ASSERT_EQ(made->samples.size(), made->columns * made->rows);
    }
}

// Strips that all point to the same bytes would unpack the same over and over.
TEST(depth_pictures, a_tiff_cannot_use_its_bytes_twice) {
    Tiff tiff{.width = 10, .height = 10, .rows = 1};
    const Value value = [](std::size_t, std::size_t, std::size_t) { return 9U; };
    auto file = file_of(tiff, value);
    ASSERT_EQ(refusal_of(file), "");
    tiff.height = 1000;
    tiff.width = 1000;
    tiff.packing = 8;
    tiff.packed = stored(std::string(1000, 'a'));
    file = file_of(tiff, value); // sound: each strip has bytes of its own
    EXPECT_EQ(refusal_of(file), "");
    const auto lists = 8 + (tiff.packed.size() + tiff.packed.size() % 2) * 1000;
    for (std::size_t i = 0; i < 1000; ++i) // all strips at the start, and as long as most of the file
        for (std::size_t k = 0; k < 4; ++k) {
            file[lists + i * 4 + k] = static_cast<char>(k == 0 ? 8 : 0);
            file[lists + 4000 + i * 4 + k] = static_cast<char>(k == 1 ? 64 : 0);
        }
    EXPECT_NE(refusal_of(file).find("damaged"), std::string::npos);
}

TEST(depth_pictures, a_tag_of_a_tiff_is_there_once) {
    const Value value = [](std::size_t, std::size_t, std::size_t) { return 9U; };
    auto file = file_of(Tiff{.width = 10, .height = 10}, value);
    ASSERT_EQ(refusal_of(file), "");
    const auto entries = file.size() - 4 - 10 * 12; // ten of them, in the order of their numbers
    file.replace(entries + 12, 12, file.substr(entries, 12));
    EXPECT_NE(refusal_of(file).find("damaged"), std::string::npos) << refusal_of(file);
}

TEST(depth_pictures, a_large_picture_is_reduced_and_reading_can_be_stopped) {
    const auto file = ramp_png(2048, 2048, 16);
    double last = 0;
    int asked = 0;
    const auto read = core::carving::read_picture(file, [&](double done) {
        EXPECT_GE(done, last);
        last = done;
        ++asked;
        return false;
    });
    EXPECT_GT(asked, 10);
    const auto &depths = std::get<Depths>(read);
    EXPECT_LE(depths.samples.size(), core::carving::MOST_SAMPLES);
    EXPECT_GE(depths.samples.size(), core::carving::MOST_SAMPLES * 9 / 10);
    EXPECT_EQ(depths.across, 2048);
    for (std::size_t x = 0; x < depths.columns; ++x) // still a ramp, with its ends
        ASSERT_NEAR(depths.samples[x], 65535.0 * static_cast<double>(x) / static_cast<double>(depths.columns - 1), 1.1) << x;
    int left = 3;
    const auto stopped = core::carving::read_picture(file, [&](double) { return --left == 0; });
    ASSERT_TRUE(std::holds_alternative<core::Refusal>(stopped));
    EXPECT_EQ(std::get<core::Refusal>(stopped).reason, "");
}

TEST(depth_pictures, pixels_of_the_shell_become_one) {
    const std::vector<unsigned char> rgb{255, 255, 255, 0, 0, 0, 9, 9, 0, 0, 0, 10, 10, 10};
    const auto made = core::carving::from_pixels(rgb, 2, 2, 8);
    const auto &depths = std::get<Depths>(made);
    EXPECT_EQ(depths.samples, (std::vector<std::uint16_t>{WHITE, 0, 0, 2570}));
    EXPECT_EQ(depths.levels, 256U);
    EXPECT_FALSE(depths.coloured);
    EXPECT_TRUE(std::holds_alternative<core::Refusal>(core::carving::from_pixels(rgb, 2, 3, 8)));
    EXPECT_TRUE(std::holds_alternative<core::Refusal>(core::carving::from_pixels(rgb, 3, 2, 8)));
}

TEST(depth_pictures, the_kept_text_reads_back_the_same_and_damage_is_seen) {
    const auto read = pictures::read(*from_base64(FROM_ZLIB));
    const auto text = core::carving::kept_text(read);
    const auto back = core::carving::depths_from(text);
    ASSERT_TRUE(back);
    EXPECT_EQ(back->samples, read.samples);
    EXPECT_EQ(core::carving::kept_text(*back), text);
    for (const auto *bad : {"", "{}", "[]", "nothing", R"({"columns":1e9})"})
        EXPECT_FALSE(core::carving::depths_from(bad)) << bad;
    EXPECT_FALSE(core::carving::depths_from(text.substr(0, text.size() - 9)));
    auto thin = read;
    thin.across = 5e-324; // the height beside a width would be beyond all numbers
    EXPECT_FALSE(core::carving::depths_from(core::carving::kept_text(thin)));
}

TEST(depth_pictures, bytes_as_letters) {
    for (const auto &[bytes, letters] : std::vector<std::pair<std::string, std::string>>{{"", ""}, {"f", "Zg=="}, {"fo", "Zm8="}, {"foo", "Zm9v"}, {"foob", "Zm9vYg=="}, {"\xFB\xFF", "+/8="}}) {
        EXPECT_EQ(core::carving::to_base64(bytes), letters);
        EXPECT_EQ(from_base64(letters), bytes);
    }
    for (const auto *bad : {"Zg", "Zg=", "Z===", "Zm9v*", "Zh==", "Zg==Zg=="})
        EXPECT_FALSE(from_base64(bad)) << bad;
}

// trace: R-CAM-032.C7
TEST(depth_pictures, a_saved_one_reads_back_the_same) {
    const auto first = pictures::read(*from_base64(FROM_ZLIB));
    const auto file = core::carving::png_file(first);
    const auto second = pictures::read(file);
    EXPECT_EQ(second.samples, first.samples);
    EXPECT_EQ(second.columns, first.columns);
    EXPECT_EQ(second.levels, 65536U);
}
