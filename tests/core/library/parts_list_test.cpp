// The bill of materials (R-ASM-010): how many of each part a project needs, as they are placed, copied, mirrored and patterned.
#include "core/csv.h"
#include "core/library/parts_list.h"
#include "core/params/variants.h"
#include "core/schema.h"
#include "core/stock/cut_list.h"

#include <algorithm>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "insert_work.h"

namespace {

using namespace insert_work;

/** A row of the list. */
struct Row {
    std::string process, name, shown;
    double count = 0;
    bool operator==(const Row &) const = default;
};
void PrintTo(const Row &row, std::ostream *out) { *out << row.process << ' ' << row.count << ' ' << row.name << " [" << row.shown << ']'; }

std::string word(const Value &row, const char *name) { return row.member(name) ? *row.member(name)->as<std::string>() : std::string(); }

Value list_of(const Work &work) {
    const auto list = core::library_commands::parts_list(work.model());
    EXPECT_EQ(schema::check(list, *schema::definition("view:parts_list")).value_or(""), "") << json::write(list);
    return list;
}
std::vector<Row> rows(const Work &work) {
    std::vector<Row> found;
    const auto list = list_of(work);
    for (const auto &row : *list.member("rows")->as<Array>())
        found.push_back({word(row, "process"), word(row, "name"), word(row, "shown"), *row.member("count")->as<double>()});
    return found;
}
std::vector<std::string> names(const Value &list, const char *of) {
    std::vector<std::string> found;
    for (const auto &one : *list.member(of)->as<Array>())
        found.push_back(*one.as<std::string>());
    return found;
}

/** A part with a block in it. */
std::string block(Work &work, const std::string &name, double x, double y, double z) {
    work.good(commands::part(name));
    const auto number = std::to_string(work.model().parts.size());
    work.good(commands::extrude("part-" + number, x, y, z));
    return "part-" + number;
}
void put(Work &work, const std::string &part, const std::string &more = {}) {
    work.good(commands::make("insert_instance", R"({"part":")" + part + "\"" + (more.empty() ? "" : "," + more) + "}"));
}
void group(Work &work, const std::string &name, const std::string &instances) {
    work.good(commands::make("create_assembly", R"({"name":")" + name + R"(","instances":[)" + instances + "]}"));
}
void made(Work &work, const std::string &body, const std::string &process) {
    work.good(commands::make("set_process", R"({"bodies":[")" + body + R"("],"process":")" + process + "\"}"));
}
/** A part that holds one part of the library. */
std::string bought(Work &work, const std::string &name, const std::string &file, const std::string &more = {}) {
    work.good(commands::part(name));
    const auto part = "part-" + std::to_string(work.model().parts.size());
    EXPECT_EQ(work.insert(file, R"("into":")" + part + R"(","as":"part")" + more), "ok");
    return part;
}

} // namespace

// R-ASM-010 TC-1 (C1, C2, C4): the camera slider: what is cut, printed and bought, without the case it must fit into.
TEST(bill, the_camera_slider) {
    Work work;
    const auto plate = block(work, "End plate", 124, 78, 8), envelope = block(work, "Case", 800, 200, 200);
    made(work, "extrude-2", "ref");
    const auto rail = bought(work, "Rail", builtin("v-slot-2040").text, R"(,"settings":{"length":"600 mm"})");
    const auto motor = bought(work, "Motor", nema17());
    const auto belt = bought(work, "Belt", builtin("gt2-belt").text, R"(,"settings":{"length":"1380 mm"})");
    for (const auto &part : {plate, plate, envelope, rail, motor, motor, belt})
        put(work, part);
    const auto all = rows(work);
    ASSERT_EQ(all.size(), 4U);
    EXPECT_EQ(all[0], (Row{"print", "End plate", "124 × 78 × 8 mm", 2}));
    EXPECT_EQ(std::ranges::count_if(all, [](const Row &row) { return row.process == "cut" && row.count == 1 && row.shown == "600 mm"; }), 1);
    EXPECT_EQ(all[3], (Row{"bought", "NEMA 17 stepper motor", "NEMA 17", 2}));
    const auto list = list_of(work);
    const auto &rows = *list.member("rows")->as<Array>();
    const auto belts = std::ranges::find_if(rows, [](const Value &row) { return row.member("buy") != nullptr; });
    ASSERT_NE(belts, rows.end());
    EXPECT_EQ(word(*belts->member("buy"), "shown"), "1450 mm");
    EXPECT_EQ(list.member("cuts")->as<Array>()->size(), 1U) << "a belt is not sawn: " << json::write(list);
}

// R-MOT-006 C2, as the list uses it: 5 % more, rounded up to 50 mm.
TEST(bill, the_length_to_buy_of_a_belt) {
    using core::library_commands::length_to_buy;
    EXPECT_EQ(length_to_buy(1380), 1450);
    EXPECT_EQ(length_to_buy(1000), 1050) << "exactly on the step";
    EXPECT_EQ(length_to_buy(1001), 1100);
}

// R-ASM-010 TC-2 (C1): a sub-assembly that is placed twice brings its parts twice, in one row with those outside it.
TEST(bill, parts_add_up_through_sub_assemblies) {
    Work work;
    const auto screw = bought(work, "Screw", gear());
    made(work, "library_part-1", "bought");
    for (int i = 0; i < 4; ++i)
        put(work, screw);
    group(work, "Carriage", R"("inst-1","inst-2","inst-3","inst-4")");
    work.good(commands::make("insert_instance", R"({"assembly":"assembly-1"})"));
    put(work, screw);
    put(work, screw);
    const auto all = rows(work);
    ASSERT_EQ(all.size(), 1U);
    EXPECT_EQ(all[0].count, 10);
    // One in another: a carriage and a screw outside it make a gantry, which is placed twice.
    group(work, "Gantry", R"("inst-6","inst-7")");
    work.good(commands::make("insert_instance", R"({"assembly":"assembly-2"})"));
    EXPECT_EQ(rows(work)[0].count, 4 + 1 + 2 * (4 + 1)) << json::write(list_of(work));
}

// R-ASM-010 C1: hidden parts are made too; what is placed as a reference, or stands nowhere, is not.
TEST(bill, hidden_reference_and_forgotten_placings) {
    Work work;
    const auto shelf = block(work, "Shelf", 300, 100, 10), foot = block(work, "Foot", 20, 20, 20);
    auto list = list_of(work);
    EXPECT_FALSE(*list.member("placed")->as<bool>());
    EXPECT_EQ(rows(work).size(), 2U) << "each once until something is placed";
    put(work, shelf);
    put(work, shelf);
    put(work, shelf, R"("mode":"reference")");
    work.good(commands::make("set_instance", R"({"instance":"inst-2","hidden":true})"));
    EXPECT_EQ(rows(work), (std::vector<Row>{{"print", "Shelf", "300 × 100 × 10 mm", 2}}));
    list = list_of(work);
    EXPECT_EQ(names(list, "notPlaced"), std::vector<std::string>{"Foot"});
    put(work, foot, R"("mode":"reference")");
    EXPECT_TRUE(names(list_of(work), "notPlaced").empty()) << "left out on purpose";
}

// R-ASM-010 C1 with R-LIB-015 C3 and C5: patterned, mirrored and unlinked copies in a part, times the placings of that part.
TEST(bill, copies_in_a_part_times_its_placings) {
    Work work;
    work.good(commands::part("Frame"));
    ASSERT_EQ(work.insert(gear(), R"("into":"part-1","as":"part",)" + place(0, 0, 0)), "ok");
    work.good(commands::make("add_pattern", R"({"part":"part-1","items":"body","body":"library_part-1","kind":"linear","direction1":[1,0,0],"count1":3,"spacing1":50})"));
    work.good(commands::make("add_mirror", R"({"part":"part-1","items":"body","body":"library_part-1","plane":{"plane":"right","offset":-60}})"));
    EXPECT_EQ(rows(work)[0].count, 6);
    put(work, "part-1");
    put(work, "part-1");
    EXPECT_EQ(rows(work)[0].count, 12);
    work.good(commands::make("edit_mirror", R"({"feature":"mirror-1","keepLinked":false})"));
    EXPECT_EQ(rows(work)[0].count, 12) << "a mirror that is not linked any longer is still there";
}

// The same for a part that somebody drew.
TEST(bill, drawn_copies_in_a_part_times_its_placings) {
    Work work;
    const auto leg = block(work, "Leg", 20, 20, 100);
    work.good(commands::make("add_pattern", R"({"part":"part-1","items":"body","body":"extrude-1","kind":"linear","direction1":[1,0,0],"count1":4,"spacing1":50})"));
    EXPECT_EQ(rows(work), (std::vector<Row>{{"print", "Leg", "100 × 20 × 20 mm", 4}}));
    put(work, leg);
    put(work, leg);
    EXPECT_EQ(rows(work)[0].count, 8);
    EXPECT_EQ(stock::pieces_of(work.model()).all.size(), 0U);
    made(work, "extrude-1", "cut");
    const auto list = list_of(work);
    const auto &cuts = *list.member("cuts")->as<Array>();
    ASSERT_EQ(cuts.size(), 1U);
    EXPECT_EQ(*cuts[0].member("count")->as<double>(), 8) << "the cut list beside it says the same";
    EXPECT_EQ(rows(work)[0], (Row{"cut", "Leg", "100 × 20 × 20 mm", 8}));
}

// The values of the variant that is in use count (R-PRM-014).
TEST(bill, the_variant_in_use) {
    Work work;
    work.good(commands::make("add_parameter", R"({"name":"side","kind":"length","formula":"300 mm"})"));
    const auto rail = bought(work, "Rail", builtin("v-slot-2040").text, R"(,"settings":{"length":"side"})");
    put(work, rail);
    put(work, rail);
    const auto side = work.model().parameters.front()->id;
    work.good(commands::make("vary_parameter", R"({"parameter":")" + side + R"(","vary":true})"));
    work.good(commands::make("add_variant", R"({"name":"Short"})"));
    work.good(commands::make("add_variant", R"({"name":"Long","values":{")" + side + R"(":"450 mm"}})"));
    EXPECT_EQ(rows(work)[0].shown, "300 mm");
    const auto last = core::params::table_of(work.model()).rows.back().id;
    work.good(commands::make("use_variant", R"({"variant":")" + last + "\"}"));
    EXPECT_EQ(rows(work), (std::vector<Row>{{"cut", rows(work)[0].name, "450 mm", 2}}));
}

// R-ASM-010 TC-3 (C7, C8): the CSV file has the rows of the list, and a text that starts with = stays a text.
TEST(bill, the_file_for_a_spreadsheet) {
    Work work;
    block(work, "=1+1", 10, 20, 30);
    block(work, "Lid, top", 40, 20, 5);
    const auto text = core::library_commands::parts_list_csv(work.model());
    EXPECT_EQ(text, "Process,Quantity,Name,Size,Cut length (mm),Material,Supplier part,Length to buy,Notes\r\n"
                    "Print,1,'=1+1,30 × 20 × 10 mm,,PLA,,,\r\n"
                    "Print,1,\"Lid, top\",40 × 20 × 5 mm,,PLA,,,\r\n");
}

// The rules that all CSV files share.
TEST(bill, fields_of_a_file) {
    using core::csv::field;
    EXPECT_EQ(field("a\tb\r\nc"), "a b  c") << "one line, one cell";
    EXPECT_EQ(field("\t=1+1"), "' =1+1") << "a formula behind a space";
    EXPECT_EQ(field("say \"x\", y"), "\"say \"\"x\"\", y\"");
    EXPECT_EQ(core::csv::line({"", "a", ""}), ",a,\r\n") << "an empty first field keeps its comma";
}
