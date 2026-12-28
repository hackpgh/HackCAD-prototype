/**
 * @file
 * The built-in font and the outlines of a line of text (R-SKT-042, R-FEAT-028).
 */
#include "core/artwork/text.h"

#include <gtest/gtest.h>

#include <cmath>
#include <fstream>
#include <iterator>
#include <numbers>
#include <string>

namespace {

using namespace core::artwork;

/** R-SKT-042 TC-1: STOP in the built-in font, 10 mm high. */
TEST(Text, stop_has_six_outlines_and_holes_in_o_and_p) {
    const auto stop = moved(lettering("STOP", nullptr, Align::left).shapes, {10, 0, 0, 10, 0, 0});
    ASSERT_EQ(stop.size(), 4U);
    EXPECT_EQ(stop[0].holes.size() + stop[1].holes.size(), 0U);
    EXPECT_EQ(stop[2].holes.size(), 1U);
    EXPECT_EQ(stop[3].holes.size(), 1U);
    const auto t = box_of(stop[1].outer);
    EXPECT_NEAR(t.height(), 10, 0.01);
    EXPECT_NEAR(t.low.y, 0, 0.01);
    EXPECT_NEAR(box_of(stop).low.x, 0, 1e-9);
}

TEST(Text, every_letter_of_the_built_in_font_is_a_clean_outline) {
    std::string all;
    for (char32_t c = U'!'; c <= U'\u017F'; ++c)
        if ((c < 0x7F || c > 0xA0) && c != 0x149) // an old way to write two characters, which fonts leave out
            all += utf8(c);
    for (const auto c : characters_of(all)) {
        SCOPED_TRACE(utf8(c));
        const auto line = lettering(utf8(c), nullptr, Align::left);
        if (c != 0xAD) { // the soft hyphen
            EXPECT_TRUE(line.missing.empty());
            EXPECT_FALSE(line.shapes.empty());
        }
        for (auto shape : moved(line.shapes, {10, 0, 0, 10, 0, 0}))
            if (const auto solid = kernel::extrude(shape, {0, 0, 1}, 1); !solid)
                ADD_FAILURE() << solid.failure().reason;
            else
                EXPECT_NEAR(kernel::measure(*solid)->volume, area_of(Shapes{shape}), 1e-3);
    }
}

TEST(Text, the_anchor_is_where_the_ink_starts_ends_or_has_its_middle) {
    for (const auto align : {Align::left, Align::centre, Align::right}) {
        const auto box = box_of(lettering("START", nullptr, align).shapes);
        const double at = align == Align::left ? box.low.x : align == Align::centre ? box.middle().x : box.high.x;
        EXPECT_NEAR(at, 0, 1e-9);
        EXPECT_EQ(align_from(word_of(align)), align);
    }
}

/** R-SKT-042 C8: a character that the font does not have comes from the built-in one and is named. */
TEST(Text, a_missing_character_is_drawn_in_the_built_in_font) {
    Letters letters;
    letters[U'M'] = {{{kernel::Line{{0, 0}, {1, 0}}, kernel::Line{{1, 0}, {1, 1}}, kernel::Line{{1, 1}, {0, 0}}}}, 1.2};
    letters[U'a'] = letters[U'M'];
    const auto line = lettering("Maßß", &letters, Align::left);
    EXPECT_EQ(line.missing, std::vector<std::string>{"ß"});
    ASSERT_EQ(line.shapes.size(), 4U);
    EXPECT_EQ(line.shapes[0].outer.size(), 3U);
    EXPECT_GT(line.shapes[2].outer.size(), 10U);
}

TEST(Text, damaged_fonts_are_refused_or_have_no_outlines) {
    EXPECT_FALSE(Font::read(""));
    EXPECT_FALSE(Font::read(std::string(4000, '\xff')));
    // The bytes of a font with every 97th one wrong: whatever comes out, nothing reads outside it.
    std::ifstream file(HACKCAD_DATA "/fonts/Inter-Bold.ttf", std::ios::binary);
    const std::string bytes{std::istreambuf_iterator<char>(file), {}};
    ASSERT_GT(bytes.size(), 100000U);
    for (std::size_t first = 0; first < 97; first += 7) {
        auto damaged = bytes;
        for (std::size_t i = first; i < damaged.size(); i += 97)
            damaged[i] = static_cast<char>(damaged[i] ^ 0x5a);
        if (const auto font = Font::read(damaged))
            for (char32_t c = U'A'; c < U'z'; ++c)
                (void)font->glyph(c);
        if (const auto font = Font::read(bytes.substr(0, first * bytes.size() / 97)))
            (void)font->glyph(U'O');
    }
}

TEST(Outlines, moved_kept_and_measured) {
    using namespace kernel;
    const Outline half{Arc{{10, 0}, {0, 10}, {-10, 0}}, Line{{-10, 0}, {10, 0}}};
    EXPECT_NEAR(area_of(half), std::numbers::pi * 50, 1e-9);
    EXPECT_NEAR(box_of(half).high.y, 10, 1e-9);
    const auto flat = moved(half, {1, 0, 0, 0.5, 3, 0});
    EXPECT_EQ(flat.size(), 3U); // two exact quarters of an ellipse
    EXPECT_NEAR(area_of(flat), std::numbers::pi * 25, 0.01);
    EXPECT_NEAR(box_of(flat).high.y, 5, 1e-9);
    const Shapes shapes{{flat, {{Circle{{3, 2}, 0.1}}}, {}}, {half, {}, {}}};
    const auto text = json::write(shapes_json(shapes));
    const auto back = shapes_from(*json::parse(text));
    ASSERT_TRUE(back);
    EXPECT_EQ(json::write(shapes_json(*back)), text);
    EXPECT_FALSE(shapes_from(*json::parse("[[[[1,2,3,4,5]]]]")));
}

} // namespace
