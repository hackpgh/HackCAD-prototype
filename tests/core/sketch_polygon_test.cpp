// A polygon keeps its number of sides and width (R-SKT-052): TC-1, TC-2 and TC-3 without the screen.
#include "core/schema.h"
#include "hackcad/hc_api.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "temporary.h"

namespace {

constexpr double nearby = 1e-6;

using Lines = std::map<std::string, std::vector<double>>;

// A document with one sketch, given its messages as the shell gives them.
struct Bench {
    std::unique_ptr<hc_context, decltype(&hc_destroy)> context{hc_create(), &hc_destroy};

    explicit Bench(const std::string &entities = "", const std::string &constraints = "") {
        EXPECT_EQ(run(commands::part("Plate")), "");
        EXPECT_EQ(run(commands::make("add_sketch", R"({"part":"part-1","entities":[)" + entities + R"(],"constraints":[)" + constraints + "]}")), "");
    }
    // The refusal; empty when the command was carried out.
    std::string run(const std::string &command) {
        return hc_execute(context.get(), command.c_str(), nullptr) == HC_OK ? "" : hc_last_error();
    }
    std::string polygon(const std::string &points, int sides) {
        return run(commands::make("draw_shape", R"({"feature":"sketch-1","shape":"polygon","points":)" + points + R"(,"sides":)" +
                                                    std::to_string(sides) + "}"));
    }
    std::string sides(const std::string &entity, const std::string &count) {
        return run(commands::make("set_polygon_sides", R"({"feature":"sketch-1","entity":")" + entity + R"(","sides":)" + count + "}"));
    }
    std::string rule(const std::string &type, const std::string &items, const std::string &more = "") {
        return run(commands::make("add_rule", R"({"feature":"sketch-1","type":")" + type + R"(","items":)" + items + more + "}"));
    }
    bool undo() { return hc_undo(context.get(), nullptr) == HC_OK; }
    json::Value read(const std::string &view, const std::string &args) {
        const char *text = nullptr;
        if (hc_query(context.get(), view.c_str(), args.c_str(), &text) != HC_OK) {
            ADD_FAILURE() << view << ": " << hc_last_error();
            return json::Value{json::Object{}};
        }
        auto value = json::parse(text).value();
        const auto *rule = schema::definition("view:" + view);
        if (!rule) {
            ADD_FAILURE() << "no rule for the view " << view;
            return value;
        }
        const auto wrong = schema::check(value, *rule);
        EXPECT_FALSE(wrong) << *wrong;
        return value;
    }
    json::Value shown(const std::string &entities, const std::string &more = "") {
        return read("sketch_polygon", R"({"feature":"sketch-1","entities":)" + entities + more + "}");
    }
    json::Value sketch() { return read("sketch", R"({"sketch":"sketch-1"})"); }

    // The lines of the sketch that are not construction, by ID: x1, y1, x2, y2.
    Lines lines() {
        Lines out;
        const auto drawing = sketch();
        for (const auto &entity : *drawing.member("entities")->as<json::Array>()) {
            const auto *construction = entity.member("construction");
            if (*entity.member("kind")->as<std::string>() != "line" || (construction && *construction->as<bool>()))
                continue;
            std::vector<double> numbers;
            for (const auto *name : {"start", "end"})
                for (const auto &number : *entity.member(name)->as<json::Array>())
                    numbers.push_back(*number.as<double>());
            out[*entity.member("id")->as<std::string>()] = numbers;
        }
        return out;
    }
    // The rules of the sketch as "type:entity,entity,".
    std::vector<std::string> rules() {
        std::vector<std::string> out;
        const auto drawing = sketch();
        for (const auto &rule : *drawing.member("constraints")->as<json::Array>()) {
            std::string said = *rule.member("type")->as<std::string>() + ":";
            for (const auto &ref : *rule.member("refs")->as<json::Array>())
                said += *ref.member("entity")->as<std::string>() + ",";
            out.push_back(said);
        }
        return out;
    }
    static std::string text(const json::Value &view, const char *name) {
        const auto *found = view.member(name);
        return found && found->as<std::string>() ? *found->as<std::string>() : std::string();
    }
    static double number(const json::Value &view, const char *name) {
        const auto *found = view.member(name);
        return found && found->as<double>() ? *found->as<double>() : -1;
    }
};

// Whether the lines make a regular polygon of `sides` around a centre, with a corner at the angle `first`.
void regular(const Lines &lines, std::size_t sides, double x, double y, double radius, std::optional<double> first = {}) {
    ASSERT_EQ(lines.size(), sides);
    const double side = 2 * radius * std::sin(std::numbers::pi / static_cast<double>(sides));
    bool found_first = !first;
    for (const auto &[id, at] : lines) {
        EXPECT_NEAR(std::hypot(at[0] - x, at[1] - y), radius, nearby) << id;
        EXPECT_NEAR(std::hypot(at[2] - x, at[3] - y), radius, nearby) << id;
        EXPECT_NEAR(std::hypot(at[2] - at[0], at[3] - at[1]), side, nearby) << id;
        if (first && std::abs(at[0] - (x + radius * std::cos(*first))) < nearby && std::abs(at[1] - (y + radius * std::sin(*first))) < nearby)
            found_first = true;
    }
    EXPECT_TRUE(found_first) << "no corner at the first angle";
}

Lines without(Lines lines, int from, int to) {
    for (int i = from; i < to; ++i)
        lines.erase("line-" + std::to_string(i));
    return lines;
}

} // namespace

// R-SKT-052 TC-1 (C4): the section's values, and new counts around the same centre, each one undo step.
TEST(sketch_polygon, a_new_count_keeps_the_centre_width_and_first_corner) {
    Bench bench;
    ASSERT_EQ(bench.polygon("[[10,5],[30,5]]", 6), "");
    const auto hexagon = bench.shown(R"(["line-2"])");
    EXPECT_EQ(Bench::number(hexagon, "sides"), 6);
    EXPECT_NEAR(Bench::number(hexagon, "width"), 40, nearby);
    EXPECT_EQ(Bench::text(hexagon, "circle"), "circle-1");
    EXPECT_EQ(Bench::number(bench.shown(R"(["circle-1"])"), "sides"), 6) << "the construction circle selects it too";
    EXPECT_EQ(Bench::number(bench.shown(R"(["line-2","line-5","circle-1"])"), "sides"), 6);

    ASSERT_EQ(bench.sides("line-2", "8"), "");
    regular(bench.lines(), 8, 10, 5, 20, 0.0);
    EXPECT_EQ(Bench::number(bench.shown(R"(["line-2"])"), "sides"), 8);
    ASSERT_EQ(bench.sides("line-2", "9"), "");
    regular(bench.lines(), 9, 10, 5, 20, 0.0);
    ASSERT_EQ(bench.sides("line-2", "8"), "");
    regular(bench.lines(), 8, 10, 5, 20, 0.0);

    ASSERT_TRUE(bench.undo());
    regular(bench.lines(), 9, 10, 5, 20, 0.0);
    ASSERT_TRUE(bench.undo());
    regular(bench.lines(), 8, 10, 5, 20, 0.0);
    ASSERT_TRUE(bench.undo());
    regular(bench.lines(), 6, 10, 5, 20, 0.0);
    EXPECT_EQ(Bench::number(bench.shown(R"(["line-2"])"), "sides"), 6);
}

// R-SKT-052 TC-1 (C1): the polygon is kept with the sketch in the file.
TEST(sketch_polygon, the_count_is_kept_in_the_file) {
    Temporary folder;
    const auto path = folder.path("hexagon.hackcad");
    {
        Bench bench;
        ASSERT_EQ(bench.polygon("[[10,5],[30,5]]", 6), "");
        ASSERT_EQ(hc_save(bench.context.get(), path.c_str()), HC_OK) << hc_last_error();
    }
    Bench opened;
    ASSERT_EQ(hc_open(opened.context.get(), path.c_str()), HC_OK) << hc_last_error();
    const auto hexagon = opened.shown(R"(["line-4"])");
    EXPECT_EQ(Bench::number(hexagon, "sides"), 6);
    ASSERT_TRUE(hexagon.member("kept"));
    EXPECT_TRUE(*hexagon.member("kept")->as<bool>()) << "found from what the file keeps, not from the shape";
}

// R-SKT-052 TC-2 (C5, C7): rules on the sides that remain stay, those on removed sides go; counts outside 3 to 64 are refused.
TEST(sketch_polygon, rules_on_removed_sides_go_with_them) {
    Bench bench;
    ASSERT_EQ(bench.polygon("[[0,0],[20,0]]", 8), ""); // its centre is held at the origin, where it was drawn
    const auto centred = [&] {
        const auto all = bench.rules();
        return std::count_if(all.begin(), all.end(), [](const std::string &rule) { return rule.find("circle-1,") != std::string::npos && rule.rfind("on:", 0) != 0; });
    };
    ASSERT_EQ(centred(), 1);
    ASSERT_EQ(bench.rule("horizontal", R"([{"entity":"line-2"}])"), "");
    ASSERT_EQ(bench.rule("length", R"([{"entity":"line-8"}])", R"(,"value":15)"), "");
    const auto asked = bench.shown(R"(["line-2"])", R"(,"sides":6)");
    EXPECT_EQ(Bench::number(asked, "removes"), 1) << json::write(asked);

    ASSERT_EQ(bench.sides("line-2", "6"), "");
    const auto lines = bench.lines();
    EXPECT_EQ(lines.size(), 6u);
    EXPECT_FALSE(lines.count("line-8"));
    const auto rules = bench.rules();
    EXPECT_EQ(centred(), 1);
    EXPECT_EQ(std::count(rules.begin(), rules.end(), "horizontal:line-2,"), 1);
    for (const auto &rule : rules)
        EXPECT_EQ(rule.find("line-8"), std::string::npos) << rule;
    regular(lines, 6, 0, 0, 15 / (2 * std::sin(std::numbers::pi / 8)));
    EXPECT_NEAR(lines.at("line-2")[1], lines.at("line-2")[3], nearby) << "still horizontal";

    for (const auto *wrong : {"2", "65", "5.5", "0", "-6"})
        EXPECT_EQ(bench.sides("line-2", wrong), "A polygon has 3 to 64 sides") << wrong;
    EXPECT_EQ(bench.lines(), lines);
}

// R-SKT-052 TC-3 (C9): a polygon from before the count was kept is found from its shape; an uneven chain is none.
TEST(sketch_polygon, an_older_polygon_is_found_from_its_shape) {
    Bench drawn;
    ASSERT_EQ(drawn.polygon("[[0,0],[25,0]]", 5), "");
    const auto params = drawn.sketch();
    std::string entities, constraints;
    for (const auto &one : *params.member("entities")->as<json::Array>())
        entities += (entities.empty() ? "" : ",") + json::write(one);
    for (const auto &one : *params.member("constraints")->as<json::Array>())
        constraints += (constraints.empty() ? "" : ",") + json::write(one);
    // Five uneven lines in a closed chain beside it.
    const double at[5][2] = {{100, 0}, {140, 0}, {150, 30}, {120, 50}, {95, 25}};
    for (int i = 0; i < 5; ++i) {
        const auto &from = at[i], &to = at[(i + 1) % 5];
        entities += R"(,{"id":"line-)" + std::to_string(20 + i) + R"(","kind":"line","start":[)" + std::to_string(from[0]) + "," +
                    std::to_string(from[1]) + R"(],"end":[)" + std::to_string(to[0]) + "," + std::to_string(to[1]) + "]}";
        constraints += R"(,{"id":"c-)" + std::to_string(40 + i) + R"(","type":"coincident","refs":[{"entity":"line-)" + std::to_string(20 + i) +
                       R"(","at":"end"},{"entity":"line-)" + std::to_string(20 + (i + 1) % 5) + R"(","at":"start"}]})";
    }
    Bench old(entities, constraints);
    const auto pentagon = old.shown(R"(["line-3"])");
    EXPECT_EQ(Bench::number(pentagon, "sides"), 5) << json::write(pentagon);
    EXPECT_NEAR(Bench::number(pentagon, "width"), 50, nearby);
    ASSERT_TRUE(pentagon.member("kept"));
    EXPECT_FALSE(*pentagon.member("kept")->as<bool>());
    EXPECT_EQ(Bench::number(old.shown(R"(["line-21"])"), "sides"), -1) << "an uneven chain is no polygon";
    EXPECT_EQ(Bench::number(old.shown(R"(["line-3","line-21"])"), "sides"), -1) << "two shapes are not one polygon";
    ASSERT_EQ(old.sides("line-3", "7"), "");
    regular(without(old.lines(), 20, 25), 7, 0, 0, 25, 0.0);
    EXPECT_TRUE(*old.shown(R"(["line-3"])").member("kept")->as<bool>()) << "kept from now on";
}
