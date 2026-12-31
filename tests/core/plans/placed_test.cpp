// One number in every list: parts that are placed in the assembly are counted alike in the parts list, the cut list, the lumber order, the
// sheet layout and the plan set (R-ASM-010 C10).
#include "core/library/parts_list.h"
#include "core/stock/lumber_order.h"
#include "plans_work.h"

#include <gtest/gtest.h>

#include <map>
#include <random>
#include <string>
#include <vector>

using namespace plans_work;
using Counts = std::map<std::string, std::size_t>;
using Lines = std::vector<std::string>;

namespace {

/** Parts of different sizes: two from plywood, two from boards that are bought by length, two from rough lumber; one with a pattern, one with a mirror. */
struct Rack : Shop {
    /** How many of it are in the part itself. */
    const Counts drawn{{"Side", 1}, {"Shelf", 3}, {"Rail", 2}, {"Stud", 1}, {"Leg", 1}, {"Post", 1}};

    Rack() {
        const auto side = board("Side", {0, 0, 0}, {30, 12, 0.75}), shelf = board("Shelf", {0, 20, 0}, {22, 11, 0.75}), rail = board("Rail", {0, 40, 0}, {31, 3.5, 1.5}),
                   stud = board("Stud", {0, 60, 0}, {17, 3.5, 1.5}), leg = board("Leg", {0, 80, 0}, {25, 3, 0.75}), post = board("Post", {0, 100, 0}, {14, 4, 0.75});
        stock("plywood-3-4", {side, shelf});
        stock("softwood-2x4", {rail, stud});
        stock("walnut-4-4", {leg, post});
        params_fixtures::run(*this, command("add_pattern", {{"part", {part("Shelf")}}, {"items", text("body")}, {"body", {shelf}}, {"kind", text("linear")},
                                                            {"direction1", {json::Array{{0.0}, {0.0}, {1.0}}}}, {"count1", {3.0}}, {"spacing1", {100.0}}}));
        params_fixtures::run(*this, command("add_mirror", {{"part", {part("Rail")}}, {"items", text("body")}, {"body", {rail}},
                                                           {"plane", {json::Object{{"plane", text("top")}, {"offset", {-200.0}}}}}}));
    }

    std::string part(const std::string &name) const {
        for (const auto &one : document().snapshot()->parts)
            if (one->name == name)
                return one->id;
        throw std::runtime_error("no part " + name);
    }
    void put(const std::string &name, json::Object more = {}) {
        more.insert_or_assign("part", json::Value{part(name)});
        params_fixtures::run(*this, command("insert_instance", std::move(more)));
    }
    Lines at_the_top() const {
        Lines ids;
        for (const auto &one : document().snapshot()->instances)
            if (one->parent.empty())
                ids.push_back(one->id);
        return ids;
    }
};

/** Counts what is placed by going down into each sub-assembly, one placing after the other. */
void walk(const core::Model &model, const std::string &parent, Counts &counts) {
    for (const auto &one : model.instances) {
        if (one->parent != parent || one->mode == "reference")
            continue;
        if (one->kind == "assembly")
            walk(model, one->source, counts);
        else
            ++counts[one->source];
    }
}

Counts expected(const Rack &rack) {
    const auto &model = *rack.document().snapshot();
    Counts placed, all;
    walk(model, "", placed);
    for (const auto &[name, drawn] : rack.drawn)
        if (const auto count = model.instances.empty() ? 1 : placed[rack.part(name)]; count > 0)
            all[name] = drawn * count;
    return all;
}

Counts rows_of(const json::Array &rows) {
    Counts all;
    for (const auto &row : rows)
        all[word(row, "name")] += number(row, "count");
    return all;
}

Counts cut_list(const Rack &rack) {
    Counts all;
    const auto read = rack.read("cut_list");
    for (const auto &group : list(read, "groups"))
        all.merge(rows_of(list(group, "rows")));
    return all;
}

Counts on_sheets(const Rack &rack) {
    Counts all;
    const auto read = rack.read("sheet_layout");
    for (const auto &stock : list(read, "stocks"))
        for (const auto &sheet : list(stock, "sheets"))
            for (const auto &one : list(sheet, "parts"))
                ++all[word(one, "name")];
    return all;
}

Counts pages(const json::Value &plans) {
    Counts all;
    for (const auto &page : list(plans, "pages"))
        if (const auto count = page.member("titleBlock") ? cell(page, "quantity") : std::string(); !count.empty())
            all[word(page, "title")] = std::stoul(count);
    all.erase("Overall"); // of the whole, one each
    all.erase("Exploded");
    return all;
}

Lines names(const json::Value &view, const char *of) {
    Lines all;
    if (view.member(of))
        for (const auto &one : list(view, of))
            all.push_back(*one.as<std::string>());
    std::ranges::sort(all);
    return all;
}

/** That each list has the same numbers. */
void agree(const Rack &rack) {
    const auto all = expected(rack);
    const auto count = [&](const char *name) { return all.contains(name) ? all.at(name) : 0; };
    const auto bill = core::library_commands::parts_list(*rack.document().snapshot());
    EXPECT_EQ(rows_of(list(bill, "rows")), all);
    EXPECT_EQ(rows_of(list(bill, "cuts")), all);
    EXPECT_EQ(cut_list(rack), all);

    Counts sheets;
    for (const char *name : {"Side", "Shelf"})
        if (count(name) > 0)
            sheets[name] = count(name);
    EXPECT_EQ(on_sheets(rack), sheets);

    std::map<std::string, std::pair<std::size_t, std::size_t>> bought; // of each way to buy: how many parts, how many to buy
    const auto order = rack.read("lumber_order"), layout = rack.read("sheet_layout");
    for (const auto &one : list(order, "stocks"))
        bought[word(one, "buy")] = {number(one, "parts"), number(one, "count")};
    EXPECT_EQ(bought["sheets"].first, count("Side") + count("Shelf"));
    EXPECT_EQ(bought["lengths"].first, count("Rail") + count("Stud"));
    EXPECT_EQ(bought["feet"].first, count("Leg") + count("Post"));
    std::vector<double> lengths(count("Rail"), 31 * INCH);
    lengths.insert(lengths.end(), count("Stud"), 17 * INCH);
    EXPECT_EQ(bought["lengths"].second, stock::lengths_for(lengths, 96 * INCH, 0.125 * INCH));
    std::size_t laid = 0;
    for (const auto &stock : list(layout, "stocks"))
        laid += list(stock, "sheets").size();
    EXPECT_EQ(bought["sheets"].second, laid);

    const auto plans = rack.plans();
    EXPECT_EQ(pages(plans), all);
    EXPECT_EQ(names(rack.read("cut_list"), "notPlaced"), names(bill, "notPlaced"));
    EXPECT_EQ(names(plans, "notPlaced"), names(bill, "notPlaced"));
}

} // namespace

// trace: R-ASM-010.TC-5, R-WOOD-016.TC-8, R-WOOD-017.TC-6, R-WOOD-018.TC-6, R-WOOD-019.TC-5
TEST(placed, every_list_has_the_same_numbers_over_random_placings) {
    Rack rack;
    agree(rack); // nothing is placed: each once, with its copies
    std::mt19937 random(418);
    const auto below = [&](std::size_t end) { return random() % end; };
    const Lines all{"Side", "Shelf", "Rail", "Stud", "Leg", "Post"};
    const json::Object reference{{"mode", text("reference")}};
    std::size_t groups = 0;
    for (int step = 1; step <= 30; ++step) {
        SCOPED_TRACE("step " + std::to_string(step));
        const auto top = rack.at_the_top();
        const auto turn = below(8);
        if (turn == 0 && top.size() > 2) {
            const auto first = below(top.size() - 1);
            params_fixtures::run(rack, command("create_assembly", {{"name", text("Group " + std::to_string(++groups))}, {"instances", {json::Array{{top[first]}, {top[first + 1]}}}}}));
        } else if (turn == 1 && groups > 0) {
            json::Object args = below(4) == 0 ? reference : json::Object{};
            args.insert_or_assign("assembly", text("assembly-" + std::to_string(1 + below(groups))));
            params_fixtures::run(rack, command("insert_instance", std::move(args)));
        } else if (turn == 2 && top.size() > 4) {
            params_fixtures::run(rack, command("delete_instances", {{"instances", {json::Array{{top[below(top.size())]}}}}}));
        } else if (turn == 3 && !top.empty()) {
            params_fixtures::run(rack, command("set_instance", {{"instance", {top[below(top.size())]}}, {"hidden", {true}}}));
        } else {
            rack.put(all[below(std::min<std::size_t>(all.size(), 1 + static_cast<std::size_t>(step) / 3))], below(6) == 0 ? reference : json::Object{});
        }
        if (step % 5 == 0 || step < 4)
            agree(rack);
        if (testing::Test::HasFailure())
            return;
    }
    EXPECT_GT(groups, 1U);
}

// trace: R-ASM-010.TC-5, R-WOOD-016.TC-8, R-WOOD-018.TC-6, R-WOOD-019.TC-5
TEST(placed, a_part_that_is_not_placed_is_named) {
    Rack rack;
    const auto key = [&] { return word(rack.read("cut_list"), "key"); };
    const auto drawn = key(); // of the boards that come from sheets
    for (const char *name : {"Side", "Shelf", "Stud", "Leg"})
        rack.put(name);
    rack.put("Post", {{"mode", text("reference")}});
    EXPECT_EQ(names(rack.read("cut_list"), "notPlaced"), Lines{"Rail"}) << "a reference is left out on purpose";
    const auto plans = rack.plans();
    EXPECT_EQ(names(plans, "notPlaced"), Lines{"Rail"});
    EXPECT_FALSE(has(titles(plans), "Rail"));
    std::string said;
    for (const auto &page : list(plans, "pages"))
        if (word(page, "form") == "table")
            said += json::write(page);
    EXPECT_NE(said.find("Not placed in Assembly, not listed: Rail"), std::string::npos) << said;

    const auto once = key();
    EXPECT_EQ(once, drawn) << "a side and three shelves, as before";
    rack.put("Side");
    EXPECT_NE(key(), once) << "a layout that is shown is out of date when only a placing is added";
    params_fixtures::run(rack, command("delete_instances", {{"instances", {json::Array{{rack.at_the_top().back()}}}}}));
    EXPECT_EQ(key(), once);
}

// trace: R-WOOD-017.C8, R-WOOD-018.C6
TEST(placed, a_part_that_is_too_large_is_named_once) {
    Rack rack;
    const auto big = rack.board("Counter", {0, 200, 0}, {120, 20, 0.75});
    rack.stock("plywood-3-4", {big});
    for (int i = 0; i < 3; ++i)
        rack.put("Counter");
    const auto layout = rack.read("sheet_layout");
    ASSERT_EQ(list(layout, "stocks").size(), 1U);
    EXPECT_EQ(list(list(layout, "stocks")[0], "tooLarge").size(), 1U);
    const auto order = rack.read("lumber_order");
    const auto &line = list(order, "stocks")[0];
    EXPECT_EQ(names(line, "tooLarge"), Lines{"Counter"});
    EXPECT_EQ(number(line, "parts"), 3U);
}
