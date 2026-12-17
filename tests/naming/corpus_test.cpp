// R-HIST-007 TC-1 to TC-4, and the golden names of R-HIST-004 TC-6.
#include "corpus.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

using corpus::Kind;
using corpus::Sizes;
using kernel::Part;

namespace {

// The lines of a file of this folder; git may have given them Windows line ends.
std::string text_of(const std::string &name) {
    std::ifstream file(HACKCAD_CORPUS "/" + name, std::ios::binary);
    EXPECT_TRUE(file) << name;
    std::ostringstream text;
    text << file.rdbuf();
    auto result = text.str();
    std::erase(result, '\r');
    return result;
}

void write_file(const std::string &name, const std::string &text) { std::ofstream(name, std::ios::binary) << text; }

const std::string TOP = steps::cap("extrude-1", "end");

// A plate and a fillet on its back edge. With `off` that line is drawn again, so far back that the edge is lost.
std::vector<corpus::Step> small_part(const Sizes &v) {
    auto corners = steps::rectangle(0, 0, v.at("w"), 40 + v.at("off"));
    if (v.at("off") > 0)
        corners[2].id = "line-9";
    auto plate = steps::outline(1, corners, 0, 10);
    plate.references["region"] = "region(line-1,line-2,line-3,line-4)";
    return {{plate},
            {steps::picking("fillet", 2, {steps::edge(TOP, "extrude-1/line-3/side"), steps::edge(TOP, "extrude-1/line-1/side")}, 1),
             {{"line", 'x', {}, 40 + v.at("off"), 10}, {"line", 'x', {}, 0, 10}}}};
}

corpus::Model sample(const std::string &name, int good, int bad) {
    corpus::Model model{name, {{"w", 80}, {"off", 0}}, &small_part, {}};
    for (int i = 0; i < good; ++i) // the plate alone is a saved model too, and is edited as well
        model.edits.push_back({Kind::resize, "outline", "width " + std::to_string(81 + i), {{"w", 81.0 + i}}});
    for (int i = 0; i < bad; ++i)
        model.edits.push_back({Kind::draw_again, "outline", "line " + std::to_string(i), {{"off", 15.0 + i}}});
    return model;
}

} // namespace

TEST(corpus, finds_every_part_where_it_must_be) {
    const auto report = corpus::run(corpus::models());
    const auto text = report.text();
    write_file("corpus-report.txt", text);
    EXPECT_TRUE(report.wrong.empty()) << text;
    EXPECT_TRUE(report.faults.empty()) << text;
    EXPECT_TRUE(report.passes()) << text;
    // C6. A change is nothing bad in itself: read it, then copy the report over accepted.txt.
    EXPECT_EQ(corpus::difference(report, text_of("accepted.txt")), "");
    std::cout << text.substr(0, text.find("\nmodel")) << "\n";
}

// TC-3
TEST(corpus, the_gridfinity_bin_is_all_right) {
    auto models = corpus::models();
    const auto bin = std::find_if(models.begin(), models.end(), [](const auto &one) { return one.name == "Gridfinity bin"; });
    ASSERT_NE(bin, models.end());
    std::erase_if(bin->edits, [](const auto &edit) { return edit.kind != Kind::resize; });
    ASSERT_EQ(bin->edits.size(), 5u);
    const auto report = corpus::run({*bin});
    EXPECT_EQ(report.saved, 9);
    EXPECT_EQ(report.all.rebuilt, report.all.edits) << report.text();
    EXPECT_EQ(report.all.marked + report.all.lost + report.all.wrong, 0) << report.text();
    EXPECT_GT(report.all.right, 300);
    EXPECT_TRUE(report.faults.empty()) << report.text();
}

// TC-1
TEST(corpus, catches_a_wrong_answer_that_claims_to_be_right) {
    const std::vector models{sample("first", 2, 0), sample("second", 2, 0), sample("third", 2, 0)};
    ASSERT_TRUE(corpus::run(models).passes());
    const auto back = naming::join({TOP, "extrude-1/line-3/side"}), front = naming::join({TOP, "extrude-1/line-1/side"});
    int asked = 0;
    const auto broken = [&](const naming::Index &body, const naming::Reference &reference) {
        auto answer = reference;
        // Only once: the first model when it is 82 mm wide.
        if (reference.path == back && std::abs(*kernel::diagonal(body.shape()) - std::sqrt(82.0 * 82 + 1700)) < 1e-3 && ++asked == 1)
            answer.path = front;
        return naming::resolve(body, answer);
    };
    const auto report = corpus::run(models, broken);
    EXPECT_FALSE(report.passes());
    ASSERT_EQ(report.wrong.size(), 1u);
    EXPECT_EQ(report.wrong[0], "first after 2 steps, width 82, Fillet 2, " + back + ": found line at 41, 0, 10, must be line along x Y = 40 Z = 10 (line at 41, 40, 10)");
    EXPECT_NE(report.text().find("WRONG: first after 2 steps, width 82, Fillet 2"), std::string::npos);
}

// TC-2. Each good edit counts twice, for the plate alone and with its fillet, and so does one that loses the edge.
TEST(corpus, needs_95_of_100_edits) {
    const auto passes = corpus::run({sample("a", 45, 5)});
    EXPECT_EQ(passes.all.edits, 100);
    EXPECT_EQ(passes.all.rebuilt, 95);
    EXPECT_TRUE(passes.passes());
    EXPECT_EQ(corpus::difference(passes, passes.text()), "");
    const auto fails = corpus::run({sample("a", 44, 6)});
    EXPECT_EQ(fails.all.edits, 100);
    EXPECT_EQ(fails.all.rebuilt, 94);
    EXPECT_FALSE(fails.passes());
    const auto change = corpus::difference(fails, passes.text());
    EXPECT_NE(change.find("was shares: 95%"), std::string::npos) << change;
    EXPECT_NE(change.find("is  shares: 94%"), std::string::npos) << change;
    EXPECT_NE(change.find("was outline draw again: edits 10, rebuilt 5"), std::string::npos) << change;
    EXPECT_NE(change.find("is  outline draw again: edits 12, rebuilt 6"), std::string::npos) << change;
}

// TC-4. For release 1.0 this list is empty and there are 200 models; until then it only may not grow unnoticed.
TEST(corpus, knows_what_it_does_not_cover) {
    std::string text;
    for (const auto &gap : corpus::gaps(corpus::models()))
        text += gap + "\n";
    EXPECT_EQ(text, text_of("gaps.txt")) << "gaps.txt lists what is missing for release 1.0 (R-HIST-007.C8).";
    EXPECT_EQ(corpus::gaps({}).size(), steps::features().size() * 6);
}

// R-HIST-004 TC-6: the names of the bin, the same on every system and in whatever order the kernel numbers the parts.
TEST(corpus, the_names_of_the_bin_are_the_golden_ones) {
    const auto models = corpus::models();
    const auto bin = std::find_if(models.begin(), models.end(), [](const auto &one) { return one.name == "Gridfinity bin"; });
    std::vector<eval::Step> all;
    for (const auto &one : bin->make(bin->sizes))
        all.push_back(one.step);
    const auto golden = text_of("bin-names.txt");
    for (const auto order : {kernel::Order::kernel, kernel::Order::reversed, kernel::Order::shuffled}) {
        const steps::Reordered other(order);
        eval::Cache cache;
        const auto index = steps::index_of(steps::build(all, cache));
        std::multiset<std::string> names;
        for (std::uint32_t i = 1; i <= index.count(Part::face); ++i) {
            std::string list = "face";
            for (const auto &name : index.faces()[i - 1])
                list += " " + name;
            names.insert(list);
        }
        for (const auto part : {Part::edge, Part::corner})
            for (std::uint32_t i = 1; i <= index.count(part); ++i)
                if (part == Part::corner || !index.is_seam(i))
                    names.insert(std::string(naming::name(part)) + " " + *index.full_path(part, i));
        std::string text;
        for (const auto &name : names)
            text += name + "\n";
        write_file("bin-names.txt", text);
        EXPECT_TRUE(text == golden) << "The names are in bin-names.txt where the test ran. A new rule for names needs a new version in scheme.h.";
    }
}
