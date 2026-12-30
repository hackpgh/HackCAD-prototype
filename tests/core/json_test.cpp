// JSON as commands are written in.
#include "core/json.h"

#include <cmath>
#include <limits>
#include <random>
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
    const auto tiny = json::parse(json::write(json::Value{1e-310}));
    ASSERT_TRUE(tiny && tiny->as<double>());
    EXPECT_LT(*tiny->as<double>(), 1e-300);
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

TEST(json, refuses_bytes_that_are_not_utf8) {
    for (const std::string text : {"\x80", "\xC3", "\xC0\xAF", "\xE2\x82", "\xE0\x80\xAF", "\xED\xA0\x80",
                                   "\xF0\x80\x80\x80", "\xF4\x90\x80\x80", "\xF5\x80\x80\x80", "\xFF", "\xC3("})
        EXPECT_FALSE(json::parse("\"" + text + "\"")) << json::write({text});
    for (const std::string text : {"\x7F", "\xC2\x80", "\xDF\xBF", "\xE0\xA0\x80", "\xED\x9F\xBF", "\xEE\x80\x80",
                                   "\xF0\x90\x80\x80", "\xF4\x8F\xBF\xBF"})
        EXPECT_TRUE(json::parse("\"" + text + "\"")) << text;
}

TEST(json, writes_every_kind_of_value) {
    const std::string text = R"({"a":[1,[],{}],"b":[true,false,null],"s":"\"\\/\u000a\u001fé"})";
    const auto value = json::parse(text);
    ASSERT_TRUE(value);
    EXPECT_EQ(json::write(*value), text);
    EXPECT_EQ(json::write(*json::parse("{ \"b\" : 1 , \"a\" : 2 }")), R"({"a":2,"b":1})");
}

TEST(json, writes_numbers_that_read_back_the_same) {
    EXPECT_EQ(json::write({1e6}), "1000000");
    EXPECT_EQ(json::write({0.1}), "0.1");
    EXPECT_EQ(json::write({-2.5}), "-2.5");
    EXPECT_EQ(json::write({0.0}), "0");
    const auto same = [](double number) {
        const auto read = json::parse(json::write({number}));
        return read && read->as<double>() && *read->as<double>() == number;
    };
    using limits = std::numeric_limits<double>;
    for (const double number : {1e-7, 1e21, 1e20, 1e-6, limits::max(), limits::min(), limits::epsilon(), 1.0 / 3})
        EXPECT_TRUE(same(number) && same(-number)) << number;
    std::mt19937_64 random(1);
    for (int i = 0; i < 10000; ++i) {
        const double number = std::ldexp(static_cast<double>(random() >> 11), static_cast<int>(random() % 120) - 110);
        ASSERT_TRUE(same(number)) << json::write({number});
    }
}
