// The ID of something that was deleted is never given again (A-DOC-1.K5): region names are made of them.
#include "core/json.h"
#include "core/sketch/edit.h"
#include "sketch_drawing.h"

#include <set>
#include <string>
#include <variant>

namespace {

using namespace fixtures;

Sketch read_again(const Sketch &s) {
    const auto text = json::write({sketch::to_json(s)});
    auto again = sketch::from_json(*json::parse(text).value().as<json::Object>());
    EXPECT_TRUE(std::holds_alternative<Sketch>(again));
    const auto now = std::get<Sketch>(std::move(again));
    EXPECT_EQ(json::write({sketch::to_json(now)}), text) << "reading and writing changes nothing";
    return now;
}

} // namespace

TEST(sketch_ids, a_deleted_number_is_not_used_again) {
    auto s = drawn({}, plain("line", {{0, 0}, {10, 0}})).sketch;
    s = drawn(s, plain("line", {{0, 5}, {10, 5}})).sketch;
    ASSERT_TRUE(s.find("line-2"));
    sketch::Edited out{s};
    sketch::drop(out, {"line-2"});
    for (const auto &from : {out.sketch, read_again(out.sketch)}) {
        const auto next = drawn(from, plain("line", {{0, 8}, {10, 8}})).sketch;
        EXPECT_FALSE(next.find("line-2"));
        EXPECT_TRUE(next.find("line-3"));
    }
}

TEST(sketch_ids, constraints_too) {
    auto s = rectangle(0, 0, 40, 20);
    const auto first = sketch::new_rule(s);
    const auto second = sketch::new_rule(s);
    EXPECT_NE(first, second);
    EXPECT_EQ(sketch::new_rule(s = read_again(s)), "c-11");
}

// A file from before, which has no such numbers, opens, and goes on from the highest one it has.
TEST(sketch_ids, files_from_before_still_open) {
    const auto old = json::parse(R"({"entities":[{"id":"line-7","kind":"line","start":[0,0],"end":[10,0]}],"constraints":[]})");
    auto read = sketch::from_json(*old.value().as<json::Object>());
    ASSERT_TRUE(std::holds_alternative<Sketch>(read)) << std::get<std::string>(read);
    auto s = std::get<Sketch>(read);
    EXPECT_FALSE(sketch::to_json(s).contains("lastEntity")) << "nothing new is written until something is deleted";
    EXPECT_EQ(sketch::new_entity(s, Kind::circle), "circle-8");
}
