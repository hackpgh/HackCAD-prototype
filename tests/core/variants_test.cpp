// Variants: the table, its values in the file, building each apart, and file names from values (R-PRM-014 to R-PRM-016).
#include "core/eval/evaluator.h"
#include "core/kernel/kernel.h"
#include "core/params/variants.h"
#include "core/queries.h"
#include "core/schema.h"
#include "core/session.h"

#include <array>
#include <cmath>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "params_fixtures.h"
#include "temporary.h"

using namespace params_fixtures;
namespace params = core::params;

namespace {

std::string vary(const std::string &parameter, bool on = true) {
    return commands::make("vary_parameter", json::write(json::Value{json::Object{{"parameter", {parameter}}, {"vary", {on}}}}));
}

// A row with values by parameter name; `ids` gives the IDs of the names.
std::string add_row(const core::Session &session, const std::string &name, int quantity,
                    const std::vector<std::pair<std::string, std::string>> &values) {
    json::Object given;
    for (const auto &[parameter, formula] : values)
        given.emplace(id_of(session.document(), parameter), json::Value{formula});
    return commands::make("add_variant", json::write(json::Value{json::Object{
                                             {"name", {name}}, {"quantity", {static_cast<double>(quantity)}}, {"values", {std::move(given)}}}}));
}

std::string row_id(const core::Model &model, const std::string &name) {
    for (const auto &row : params::table_of(model).rows)
        if (row.name == name)
            return row.id;
    ADD_FAILURE() << "no variant " << name;
    return {};
}

// The Gridfinity bin of SRC-25: a box of units_x by units_y grid cells, units_h units high.
void make_bin(core::Session &session) {
    for (const auto &[name, formula, kind] : std::vector<std::array<std::string, 3>>{{"units_x", "2", "number"},
                                                                                    {"units_y", "1", "number"},
                                                                                    {"units_h", "3", "number"},
                                                                                    {"dividers", "1", "number"},
                                                                                    {"magnets", "yes", "yes_no"}})
        run(session, add(name, formula, kind));
    run(session, commands::part("Bin"));
    run(session, extrude("part-1", "units_x * 42 - 0.5", "units_y * 42 - 0.5", "units_h * 7"));
}

void make_four_bins(core::Session &session) {
    make_bin(session);
    for (const auto *name : {"units_x", "units_y", "units_h", "dividers", "magnets"})
        run(session, vary(id_of(session.document(), name)));
    run(session, add_row(session, "Screws", 2, {{"units_x", "1"}, {"units_y", "1"}, {"units_h", "3"}, {"dividers", "0"}}));
    run(session, add_row(session, "Bits", 2, {{"units_x", "2"}, {"units_y", "1"}, {"units_h", "3"}, {"dividers", "1"}}));
    run(session, add_row(session, "Drivers", 1, {{"units_x", "3"}, {"units_y", "1"}, {"units_h", "6"}, {"dividers", "0"}}));
    run(session, add_row(session, "Tools", 1, {{"units_x", "3"}, {"units_y", "2"}, {"units_h", "6"}, {"dividers", "2"}}));
}

// The size of the one body that a model builds, in x and y.
std::array<double, 2> outer_size(const core::Model &model) {
    const auto built = eval::evaluate(eval::plan_of(model), {.cache = eval::shared_cache(), .types = eval::registry()});
    if (!built || built->bodies.size() != 1 || !built->bodies.front().solid) {
        ADD_FAILURE() << "the bin was not built";
        return {};
    }
    const auto box = kernel::bounding_box(built->bodies.front().solid->shape);
    if (!box) {
        ADD_FAILURE() << box.failure().reason;
        return {};
    }
    return {box->high.x - box->low.x, box->high.y - box->low.y};
}

json::Value read_view(const core::Session &session, const std::string &name, const json::Value &args) {
    EXPECT_EQ(schema::check(args, *schema::definition("query:" + name)).value_or(""), "");
    auto result = core::views().at(name).read(session, args);
    EXPECT_EQ(schema::check(result, *schema::definition("view:" + name)).value_or(""), "") << json::write(result);
    return result;
}

json::Value read_apart(const core::Model &model, const std::string &name, const json::Value &args) {
    EXPECT_EQ(schema::check(args, *schema::definition("query:" + name)).value_or(""), "");
    auto result = core::apart_views().at(name)(model, args, {});
    EXPECT_EQ(schema::check(result, *schema::definition("view:" + name)).value_or(""), "") << json::write(result);
    return result;
}

const json::Array &list(const json::Value &value, const char *name) { return *value.member(name)->as<json::Array>(); }

} // namespace

// R-PRM-014 TC-1
TEST(variants, the_four_bins) {
    const Temporary temporary;
    const auto path = temporary.path("bins.hcad");
    core::Session session({}, "", {temporary.path("recovery")});
    make_four_bins(session);
    ASSERT_FALSE(session.save(path));
    const auto opened = core::Session::open(path, {}, {temporary.path("recovery2")});
    const auto *again = std::get_if<std::unique_ptr<core::Session>>(&opened);
    ASSERT_TRUE(again);
    const auto model = (*again)->document().snapshot();
    const auto table = params::table_of(*model);
    ASSERT_EQ(table.columns.size(), 5u);
    ASSERT_EQ(table.rows.size(), 4u);
    const std::vector<std::pair<std::string, std::array<double, 2>>> sizes{
        {"Screws", {41.5, 41.5}}, {"Bits", {83.5, 41.5}}, {"Drivers", {125.5, 41.5}}, {"Tools", {125.5, 83.5}}};
    for (std::size_t i = 0; i < sizes.size(); ++i) {
        EXPECT_EQ(table.rows[i].name, sizes[i].first);
        EXPECT_EQ(table.rows[i].quantity, i < 2 ? 2 : 1);
        EXPECT_EQ(table.rows[i].values.size(), 5u) << "magnets was filled with the present value";
        EXPECT_FALSE(params::variant_problem(*model, table, table.rows[i]));
        const auto size = outer_size(params::variant_model(*model, table, table.rows[i]));
        EXPECT_NEAR(size[0], sizes[i].second[0], 1e-6) << sizes[i].first;
        EXPECT_NEAR(size[1], sizes[i].second[1], 1e-6) << sizes[i].first;
    }
    EXPECT_EQ(table.rows[3].values.at(id_of((*again)->document(), "magnets")), "yes");
    EXPECT_EQ(value((*again)->document(), "units_x"), 2) << "the project's values are unchanged";
    EXPECT_EQ(value((*again)->document(), "units_h"), 3);
    const auto size = outer_size(*model);
    EXPECT_NEAR(size[0], 83.5, 1e-6);
}

// R-PRM-014 TC-3
TEST(variants, names_and_quantities) {
    core::Session session;
    make_bin(session);
    run(session, vary(id_of(session.document(), "units_x")));
    run(session, add_row(session, "Bits", 2, {{"units_x", "2"}}));
    EXPECT_EQ(refusal(session, add_row(session, "Bits", 1, {})), "There is a variant called Bits already");
    EXPECT_EQ(refusal(session, add_row(session, "bits", 1, {})), "There is a variant called Bits already");
    const auto bits = row_id(*session.document().snapshot(), "Bits");
    const auto quantity = [&](int how_many) {
        return commands::make("change_variant", R"({"variant":")" + bits + R"(","quantity":)" + std::to_string(how_many) + "}");
    };
    EXPECT_NE(refusal(session, quantity(-1)), "");
    EXPECT_EQ(refusal(session, quantity(0)), "");
    EXPECT_EQ(params::table_of(*session.document().snapshot()).rows.front().quantity, 0);
    EXPECT_EQ(refusal(session, add_row(session, "", 1, {})), "A variant needs a name");
}

// R-PRM-014 C3, C6, C7: a new column is filled, a new row copies the selected one, unticking is one step, and values are checked.
TEST(variants, columns_rows_and_values) {
    core::Session session;
    make_bin(session);
    run(session, add("wall", "1.2", "length"));
    const auto wall = id_of(session.document(), "wall");
    run(session, add_row(session, "Small", 1, {}));
    run(session, vary(wall));
    auto model = session.document().snapshot();
    EXPECT_EQ(params::table_of(*model).rows.front().values.at(wall), "1.2");
    const auto small_row = row_id(*model, "Small");
    const auto with_value = [&](const std::string &formula) {
        return commands::make("change_variant", json::write(json::Value{json::Object{
                                                    {"variant", {small_row}}, {"values", {json::Object{{wall, {formula}}}}}}}));
    };
    EXPECT_EQ(refusal(session, with_value("wall * 2")), "This goes round in a circle: wall \xE2\x86\x92 wall");
    EXPECT_EQ(refusal(session, with_value("15 deg")), "This needs a length, but the formula gives an angle");
    run(session, with_value("2"));
    run(session, commands::make("add_variant", R"({"name":"Large","copy":")" + small_row + R"("})"));
    model = session.document().snapshot();
    EXPECT_EQ(params::table_of(*model).rows.back().values.at(wall), "2");
    run(session, vary(wall, false));
    EXPECT_TRUE(params::table_of(*session.document().snapshot()).columns.empty());
    ASSERT_TRUE(session.undo());
    const auto table = params::table_of(*session.document().snapshot());
    ASSERT_EQ(table.columns.size(), 1u);
    EXPECT_EQ(table.rows.front().values.at(wall), "2");
    EXPECT_EQ(table.rows.back().values.at(wall), "2");
}

// R-PRM-015 C1, C3: using a row sets the parameters in one step; the matching row is the current one.
TEST(variants, use_a_row) {
    core::Session session;
    make_four_bins(session);
    auto model = session.document().snapshot();
    ASSERT_TRUE(params::current_row(*model, params::table_of(*model)));
    EXPECT_EQ(params::current_row(*model, params::table_of(*model))->name, "Bits");
    run(session, commands::make("use_variant", R"({"variant":")" + row_id(*model, "Tools") + R"("})"));
    model = session.document().snapshot();
    EXPECT_EQ(value(session.document(), "units_y"), 2);
    EXPECT_EQ(params::current_row(*model, params::table_of(*model))->name, "Tools");
    run(session, edit(id_of(session.document(), "units_h"), "5"));
    model = session.document().snapshot();
    EXPECT_FALSE(params::current_row(*model, params::table_of(*model)));
    ASSERT_TRUE(session.undo());
    ASSERT_TRUE(session.undo());
    EXPECT_EQ(value(session.document(), "units_x"), 2);
    const auto view = read_view(session, "variants", {json::Object{}});
    EXPECT_EQ(text(view, "current"), row_id(*session.document().snapshot(), "Bits"));
    EXPECT_EQ(list(view, "rows").size(), 4u);
}

// R-PRM-015 TC-5
TEST(variants, only_what_changed_is_built_again) {
    core::Session session;
    make_four_bins(session);
    const json::Value all{json::Object{}};
    const auto first = read_apart(*session.document().snapshot(), "variant_shapes", all);
    ASSERT_EQ(list(first, "variants").size(), 4u);
    const auto drivers = row_id(*session.document().snapshot(), "Drivers");
    run(session, commands::make("change_variant", json::write(json::Value{json::Object{
                                                      {"variant", {drivers}},
                                                      {"values", {json::Object{{id_of(session.document(), "units_h"), {std::string("4")}}}}}}})));
    const auto second = read_apart(*session.document().snapshot(), "variant_shapes", all);
    std::size_t rebuilt = 0, changed = 0;
    for (std::size_t i = 0; i < 4; ++i) {
        const auto &before = list(first, "variants")[i];
        const auto &after = list(second, "variants")[i];
        EXPECT_TRUE(*after.member("ok")->as<bool>());
        rebuilt += *after.member("rebuilt")->as<bool>() ? 1 : 0;
        changed += json::write(*before.member("bodies")) != json::write(*after.member("bodies")) ? 1 : 0;
        EXPECT_EQ(text(after, "id") == drivers, *after.member("rebuilt")->as<bool>());
    }
    EXPECT_EQ(rebuilt, 1u);
    EXPECT_EQ(changed, 1u) << "one thumbnail is drawn again";
}

// R-PRM-016 TC-2
TEST(variants, values_in_names) {
    core::Document document;
    run(document, add("wall", "1.2", "length"));
    run(document, add("grid", "42.000", "length"));
    run(document, add("d", "1/3", "number"));
    run(document, add("magnets", "yes", "yes_no"));
    const auto model = document.snapshot();
    const auto resolved = params::resolve_name(*model, "{variant}_{wall}_{grid}_{d}_{magnets}", "Big/Deep");
    EXPECT_EQ(resolved.problem, "");
    EXPECT_EQ(resolved.name, "Big-Deep_1.2_42_0.33_yes");
    EXPECT_EQ(params::resolve_name(*model, "a:b*c?d\"e<f>g|h\\i", "").name, "a-b-c-d-e-f-g-h-i");
    EXPECT_EQ(params::resolve_name(*model, "bin-{units_w}", "").problem, "There is no parameter called units_w");
    run(document, commands::make("set_units", R"({"units":"in_decimals"})"));
    EXPECT_EQ(params::resolve_name(*document.snapshot(), "{grid}", "").name, "1.65") << "in project units";
}

// R-PRM-016 C6, C7: the names of the files, what keeps them from being written, and the parts that are not varied.
TEST(variants, batch_files) {
    core::Session session;
    make_four_bins(session);
    run(session, add("plate_x", "3", "number"));
    run(session, add("plate_y", "2", "number"));
    run(session, commands::part("Baseplate"));
    run(session, extrude("part-2", "plate_x * 42", "plate_y * 42", "5"));
    const auto files = [&](const std::string &pattern, bool include) {
        json::Object args{{"pattern", {pattern}}};
        if (include)
            args.emplace("include", json::Value{json::Array{{json::Object{{"part", {std::string("part-2")}},
                                                                          {"pattern", {std::string("baseplate-{plate_x}x{plate_y}")}}}}}});
        return read_view(session, "batch_files", {std::move(args)});
    };
    const auto good = files("bin-{units_x}x{units_y}x{units_h}", true);
    std::vector<std::string> names;
    for (const auto &file : list(good, "files"))
        names.push_back(text(file, "name"));
    EXPECT_EQ(names, (std::vector<std::string>{"bin-1x1x3", "bin-2x1x3", "bin-3x1x6", "bin-3x2x6", "baseplate-3x2"}));
    EXPECT_EQ(text(good, "problem"), "");
    const auto &others = list(good, "others");
    ASSERT_EQ(others.size(), 1u);
    EXPECT_EQ(text(others.front(), "pattern"), "baseplate");
    EXPECT_EQ(text(files("bin-{units_w}", false), "problem"), "There is no parameter called units_w");
    EXPECT_EQ(text(files("bin-{units_h}", false), "problem"),
              "Screws and Bits would overwrite each other\nDrivers and Tools would overwrite each other");
    EXPECT_EQ(text(files("", false), "problem"), "A file needs a name");
}
