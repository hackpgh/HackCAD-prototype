// JSON as commands are written in.
#include "core/json.h"

#include <string>

#include <gtest/gtest.h>

namespace {

const double *number(const json::Value &value, std::string_view name) {
    const auto *member = value.member(name);
    return member ? member->as<double>() : nullptr;
}

} // namespace

TEST(json, reads_every_kind_of_value) {
    const auto value = json::parse(
        " {\"n\" : -1.5e2, \"i\":40,\"t\":true,\"f\":false,\"z\":null,\r\n\t\"a\":[1,[],{}],\"s\":\"x\"} ");
    ASSERT_TRUE(value);
    ASSERT_TRUE(number(*value, "n"));
    EXPECT_EQ(*number(*value, "n"), -150);
    EXPECT_EQ(*number(*value, "i"), 40);
    EXPECT_TRUE(*value->member("t")->as<bool>());
    EXPECT_FALSE(*value->member("f")->as<bool>());
    EXPECT_TRUE(value->member("z")->as<std::monostate>());
    EXPECT_EQ(value->member("a")->as<json::Array>()->size(), 3u);
    EXPECT_EQ(*value->member("s")->as<std::string>(), "x");
    EXPECT_EQ(value->member("missing"), nullptr);
    EXPECT_EQ(value->member("s")->member("x"), nullptr);
}

TEST(json, reads_text_with_escapes) {
    const auto text = json::parse(R"("a\"\\\/\b\f\n\r\t\u0041\u00e9\u20ac\ud83d\ude00é")");
    ASSERT_TRUE(text);
    EXPECT_EQ(*text->as<std::string>(), "a\"\\/\b\f\n\r\tA\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80\xC3\xA9");
}

TEST(json, refuses_what_is_not_json) {
    for (const std::string text :
         {"", " ", "{\"type\":", "{", "[", "[1", "[1,]", "{\"a\"}", "{\"a\":1,}", "{a:1}", "{\"a\":1,\"a\":2}",
          "{\"a\":1 \"b\":2}",
          "1 2", "01", "-", "1.", ".5", "1e", "+1",
          "0x1", "1e999", "NaN", "tru", "nulll", "'a'", "\"a", "\"\\", "\"\\x\"",
          "\"\\u12\"", "\"\\u12g4\"", "\"\\ud83d\"", "\"\\ud83d\\u0041\"", "\"\\ude00\"", "\"a\nb\""})
        EXPECT_FALSE(json::parse(text)) << text;
}

TEST(json, refuses_to_nest_without_end) {
    EXPECT_TRUE(json::parse(std::string(60, '[') + std::string(60, ']')));
    EXPECT_FALSE(json::parse(std::string(100000, '[')));
}
