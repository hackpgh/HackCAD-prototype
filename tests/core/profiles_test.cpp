// The project types, and the files of a space (R-TYPE-001, R-TYPE-002).
#include "core/profiles.h"

#include "core/schema.h"
#include "core/session.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <thread>

#include <gtest/gtest.h>

#include "commands.h"
#include "temporary.h"
#include "timing.h"

namespace {

using core::Profiles;
using core::Units;

std::vector<std::string> ids(const std::vector<core::Named> &list) {
    std::vector<std::string> result;
    for (const auto &item : list)
        result.push_back(item.id);
    return result;
}

std::vector<std::string> names(const std::vector<core::Named> &list) {
    std::vector<std::string> result;
    for (const auto &item : list)
        result.push_back(item.name);
    return result;
}

std::vector<std::string> type_ids(const Profiles &profiles) {
    std::vector<std::string> result;
    for (const auto &type : profiles.types)
        result.push_back(type.id);
    return result;
}

const core::ProjectType &type(const Profiles &profiles, const std::string &id) {
    const auto *found = core::find_type(profiles, id);
    if (!found)
        throw std::runtime_error("no type " + id);
    return *found;
}

// The text of a type without its place among the others.
std::string text(const Profiles &profiles, const std::string &id) {
    const auto json = core::to_json(profiles);
    for (const auto &item : *json.member("types")->as<json::Array>())
        if (*item.member("id")->as<std::string>() == id)
            return json::write(item);
    return "";
}

// A space folder with files in `profiles`.
struct Space {
    Temporary folder;
    Space() { std::filesystem::create_directories(folder.folder() / "profiles"); }
    void file(const std::string &name, const std::string &content) { put(folder.path("profiles/" + name), content); }
    Profiles load() const { return core::load_profiles(disk::utf8(folder.folder())); }
};

Profiles with(const std::string &content) { return core::make_profiles({{"a.json", content}}); }

} // namespace

// R-TYPE-001 TC-1
TEST(profiles, the_four_built_in_types) {
    const auto profiles = core::load_profiles("");
    EXPECT_EQ(type_ids(profiles), (std::vector<std::string>{"woodworking", "print3d", "electronics", "machining"}));
    EXPECT_TRUE(profiles.reached);
    EXPECT_TRUE(profiles.faulty.empty());
    EXPECT_EQ(profiles.notes, std::vector<std::string>{}) << "a built-in file names something that is not in the catalogue";
    for (const auto &each : profiles.types) {
        EXPECT_FALSE(each.name.empty() || each.summary.empty() || each.templates.empty() || each.toolbar.empty() ||
                     each.shelves.empty() || each.drawing_template.empty() || each.exports.empty())
            << each.id;
        EXPECT_EQ(each.based_on, each.id);
    }
    const struct {
        const char *id, *name;
        Units units;
        std::vector<std::string> shelves, exports, first_tools;
    } table[] = {
        {"woodworking", "Woodworking", Units::inch_fractions, {"Lumber", "Sheet goods", "Hardware", "Router bases"}, {"PDF", "CSV", "DXF"},
         {"cut_from_stock", "glue_up", "joinery", "cabinet", "drawers", "turning", "engrave", "inlay", "cut_list", "print_plans", "arrange"}},
        {"print3d", "3D print", Units::mm, {"Printer profiles", "Hardware"}, {"STL", "3MF"},
         {"split", "shell", "draft", "fits", "print_features", "edge_profile", "colour", "orient"}},
        {"electronics", "Electronics", Units::mm, {"Boards", "Components", "Controls", "Power", "Motion"}, {"G-code", "STL"},
         {"board", "place_part", "mounting_plate", "route", "place_from_case"}},
        {"machining", "Machining", Units::inch_decimals, {"Metal stock", "Profiles", "Motion", "Hardware"}, {"PDF", "DXF", "STEP"},
         {"metal_bar", "hole_wizard", "thread", "pocket", "chamfer", "tolerance", "mark_machined"}},
    };
    for (const auto &row : table) {
        const auto &each = type(profiles, row.id);
        EXPECT_EQ(each.name, row.name);
        EXPECT_EQ(each.units, row.units) << row.id;
        EXPECT_EQ(names(each.shelves), row.shelves) << row.id;
        EXPECT_EQ(names(each.exports), row.exports) << row.id;
        auto tools = ids(each.toolbar);
        tools.resize(std::min(tools.size(), row.first_tools.size()));
        EXPECT_EQ(tools, row.first_tools) << row.id;
    }
    EXPECT_EQ(schema::check(core::to_json(profiles), *schema::definition("profiles")).value_or(""), "");
}

// R-TYPE-001 TC-2
TEST(profiles, tool_sets_and_tools_of_the_future) {
    const auto built_in = core::make_profiles({});
    std::vector<std::string> sets;
    for (const auto &set : built_in.tool_sets) {
        sets.push_back(set.name);
        EXPECT_FALSE(set.toolbar.empty() || set.shelves.empty()) << set.id;
    }
    EXPECT_EQ(sets, (std::vector<std::string>{"Motion", "Electronics", "CNC toolpaths", "3D print", "Casting"}));
    const auto offered = [&](const char *id) { return core::addable(built_in, type(built_in, id)); };
    EXPECT_EQ(offered("electronics"), (std::vector<std::string>{"motion", "cnc", "print3d", "casting"}));
    EXPECT_EQ(offered("print3d"), (std::vector<std::string>{"motion", "electronics", "cnc", "casting"}));
    EXPECT_EQ(offered("woodworking").size(), 5u);
    EXPECT_EQ(offered("machining").size(), 5u);

    const auto loaded = with(R"({"id":"print3d","toolbar":["shell","future.tool","split","future.tool","shell"],)"
                             R"("shelves":["hardware","resins"],"exports":["obj","stl"],"templates":["rocket","box"],)"
                             R"("toolSets":["lasers","print3d"],"drawingTemplate":"poster"})");
    EXPECT_TRUE(loaded.faulty.empty());
    const auto &changed = type(loaded, "print3d");
    EXPECT_EQ(ids(changed.toolbar), (std::vector<std::string>{"shell", "split"}));
    EXPECT_EQ(ids(changed.shelves), std::vector<std::string>{"hardware"});
    EXPECT_EQ(ids(changed.exports), std::vector<std::string>{"stl"});
    EXPECT_EQ(ids(changed.templates), std::vector<std::string>{"box"});
    EXPECT_EQ(changed.tool_sets, std::vector<std::string>{"print3d"});
    EXPECT_EQ(changed.drawing_template, "part_sheet");
    EXPECT_EQ(loaded.notes.size(), 6u);
    EXPECT_EQ(std::count_if(loaded.notes.begin(), loaded.notes.end(),
                            [](const auto &line) { return line.find("`future.tool`") != std::string::npos; }),
              1);
}

// R-TYPE-017 TC-1: one list of common tools, and each type with only its own.
TEST(profiles, common_tools_and_the_own_tools_of_each_type) {
    const auto built_in = core::make_profiles({});
    const std::vector<std::string> common{"sketch", "extrude", "revolve", "sweep", "loft", "edges",
                                          "hole",   "pattern", "mirror", "combine", "measure"};
    EXPECT_EQ(ids(built_in.common), common);
    EXPECT_EQ(names(built_in.common).front(), "Sketch");
    const struct {
        const char *id;
        std::vector<std::string> own;
    } table[] = {
        {"woodworking", {"cut_from_stock", "glue_up", "joinery", "cabinet", "drawers", "turning", "engrave", "inlay", "cut_list", "print_plans", "arrange", "exploded_view", "text"}},
        {"print3d", {"split", "shell", "draft", "fits", "print_features", "edge_profile", "colour", "orient", "text"}},
        {"electronics", {"board", "place_part", "mounting_plate", "route", "place_from_case", "enclosure", "cutout", "design_check", "wiring", "pin_map", "reference_board"}},
        {"machining", {"metal_bar", "hole_wizard", "thread", "pocket", "chamfer", "tolerance", "mark_machined"}},
    };
    for (const auto &row : table)
        EXPECT_EQ(ids(type(built_in, row.id).toolbar), row.own) << row.id;
    EXPECT_EQ(std::count(common.begin(), common.end(), "text"), 0) << "Text is the own tool of two types (F-TYPE-1 N1)";

    // C6: a space's profile that names a common tool gets it once, among the common ones.
    const auto space = with(R"({"id":"woodworking","toolbar":["sketch","joinery"]})");
    EXPECT_TRUE(space.faulty.empty());
    EXPECT_EQ(ids(type(space, "woodworking").toolbar), std::vector<std::string>{"joinery"});
    EXPECT_EQ(ids(space.common), common);
    const auto json = core::to_json(space);
    EXPECT_EQ(json.member("common")->as<json::Array>()->size(), common.size());
    EXPECT_EQ(schema::check(json, *schema::definition("profiles")).value_or(""), "");
}

// R-TYPE-002 TC-1
TEST(profiles, a_space_changes_and_adds_types) {
    Space space;
    space.file("woodworking.json", R"({"id":"woodworking","shelves":["hardware","lumber","sheet_goods"]})");
    space.file("jewelry.json", "\xEF\xBB\xBF{\r\n\"id\":\"jewelry\",\"basedOn\":\"print3d\"}\r\n"); // as Notepad writes it
    space.file("readme.txt", "not a profile");
    space.file("._jewelry.json", "what macOS leaves on shared drives");
    std::filesystem::create_directories(space.folder.folder() / "profiles" / "old.json");
    const auto profiles = space.load(), built_in = core::make_profiles({});
    EXPECT_TRUE(profiles.reached);
    EXPECT_TRUE(profiles.faulty.empty());
    EXPECT_EQ(type_ids(profiles), (std::vector<std::string>{"woodworking", "print3d", "electronics", "machining", "jewelry"}));
    EXPECT_EQ(ids(type(profiles, "woodworking").shelves), (std::vector<std::string>{"hardware", "lumber", "sheet_goods"}));
    auto same = built_in;
    same.types[0].shelves = type(profiles, "woodworking").shelves;
    for (const auto *id : {"woodworking", "print3d", "electronics", "machining"})
        EXPECT_EQ(text(profiles, id), text(same, id));
    const auto &jewelry = type(profiles, "jewelry");
    EXPECT_EQ(jewelry.units, Units::mm);
    EXPECT_EQ(jewelry.name, "jewelry");
    EXPECT_EQ(jewelry.based_on, "print3d");
    EXPECT_EQ(jewelry.toolbar, type(built_in, "print3d").toolbar);
    EXPECT_EQ(schema::check(core::to_json(profiles), *schema::definition("profiles")).value_or(""), "");
}

// R-TYPE-002 TC-2
TEST(profiles, faulty_files_are_ignored_and_reported) {
    Space space;
    space.file("machining.json", R"({"id":"machining","name":"Metal","units":"furlongs"})");
    space.file("woodworking.json", R"({"id":"woodworking","name":"Wood","shel)");
    space.file("x.json", R"({"id":"x","basedOn":"print3d","script":"run me"})");
    const auto profiles = space.load(), built_in = core::make_profiles({});
    EXPECT_EQ(json::write(*core::to_json(profiles).member("types")), json::write(*core::to_json(built_in).member("types")));
    ASSERT_EQ(profiles.faulty.size(), 3u);
    EXPECT_EQ(profiles.faulty[0].file, "machining.json");
    EXPECT_NE(profiles.faulty[0].reason.find("`units`"), std::string::npos);
    EXPECT_EQ(profiles.faulty[1].file, "woodworking.json");
    EXPECT_NE(profiles.faulty[1].reason.find("JSON"), std::string::npos);
    EXPECT_EQ(profiles.faulty[2].file, "x.json");
    EXPECT_NE(profiles.faulty[2].reason.find("`script`"), std::string::npos);
    EXPECT_EQ(schema::check(core::to_json(profiles), *schema::definition("profiles")).value_or(""), "");

    for (const auto &[content, named] : {std::pair{R"({"name":"A"})", "`id`"},
                                         {R"({"id":"a"})", "`basedOn`"},
                                         {R"({"id":"a","basedOn":"b"})", "`basedOn`"},
                                         {R"({"id":"machining","basedOn":"print3d"})", "`basedOn`"},
                                         {R"({"id":"a","basedOn":"print3d","toolbar":"all"})", "`toolbar`"},
                                         {R"({"id":"a","basedOn":"print3d","shelves":[3]})", "`shelves[0]`"},
                                         {R"({"id":""})", "`id`"},
                                         {"[]", "object"},
                                         {"", "JSON"}}) {
        const auto result = with(content);
        ASSERT_EQ(result.faulty.size(), 1u) << content;
        EXPECT_NE(result.faulty[0].reason.find(named), std::string::npos) << result.faulty[0].reason;
        EXPECT_EQ(result.types.size(), 4u);
    }
    const auto twice = core::make_profiles({{"a.json", R"({"id":"machining","name":"A"})"}, {"b.json", R"({"id":"machining","name":"B"})"}});
    ASSERT_EQ(twice.faulty.size(), 1u);
    EXPECT_EQ(twice.faulty[0].file, "b.json");
    EXPECT_EQ(type(twice, "machining").name, "A");

    Space large;
    large.file("large.json", std::string(1'000'001, ' '));
    ASSERT_EQ(large.load().faulty.size(), 1u);
    EXPECT_NE(large.load().faulty[0].reason.find("too large"), std::string::npos);
}

// R-TYPE-002 TC-4
TEST(profiles, what_a_new_type_is_based_on) {
    Space space;
    space.file("a.json", R"({"id":"print3d","name":"Plastic","shelves":["lumber"],"units":"in_fractions"})");
    space.file("jewelry.json", R"({"id":"jewelry","basedOn":"print3d"})");
    space.file("nothing.json", R"({"id":"nothing"})");
    space.file("wrong.json", R"({"id":"wrong","basedOn":"jewelry"})");
    const auto profiles = space.load(), built_in = core::make_profiles({});
    EXPECT_EQ(type(profiles, "print3d").name, "Plastic");
    const auto &jewelry = type(profiles, "jewelry");
    const auto &print3d = type(built_in, "print3d");
    EXPECT_EQ(jewelry.name, "jewelry");
    EXPECT_EQ(jewelry.units, print3d.units);
    EXPECT_EQ(jewelry.toolbar, print3d.toolbar);
    EXPECT_EQ(ids(jewelry.shelves), ids(print3d.shelves));
    EXPECT_EQ(profiles.types.size(), 5u);
    ASSERT_EQ(profiles.faulty.size(), 2u);
    for (const auto &faulty : profiles.faulty)
        EXPECT_NE(faulty.reason.find("`basedOn`"), std::string::npos) << faulty.file;
}

TEST(profiles, folders_that_are_not_there) {
    Temporary folder;
    EXPECT_FALSE(core::load_profiles(folder.path("gone")).reached);
    EXPECT_EQ(core::load_profiles(folder.path("gone")).types.size(), 4u);
    EXPECT_TRUE(core::load_profiles(disk::utf8(folder.folder())).reached) << "a space without profiles of its own";
}

// R-TYPE-002 TC-2, the second run
TEST(profiles, a_folder_that_does_not_answer) {
    struct Answer {
        std::atomic<bool> wanted = false, given = false;
    };
    const auto answer = std::make_shared<Answer>();
    const auto start = std::chrono::steady_clock::now();
    const auto profiles = core::load_profiles("a drive that is gone", [answer](const std::string &) {
        while (!answer->wanted)
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        answer->given = true;
        return std::optional(std::vector<core::ProfileFile>{{"a.json", R"({"id":"machining","name":"Late"})"}});
    });
    const std::chrono::duration<double, std::milli> took = std::chrono::steady_clock::now() - start;
    std::printf("gave the folder up after %.0f ms\n", took.count());
    if constexpr (!timing::SIMULATOR)
        EXPECT_LT(took.count(), 2500);
    EXPECT_FALSE(profiles.reached);
    EXPECT_EQ(type_ids(profiles).size(), 4u);
    EXPECT_EQ(type(profiles, "machining").name, "Machining");
    answer->wanted = true; // and nothing happens when it answers after all
    while (!answer->given)
        std::this_thread::sleep_for(std::chrono::milliseconds(5));

    const auto failed = core::load_profiles("broken", [](const std::string &) -> std::optional<std::vector<core::ProfileFile>> {
        throw std::runtime_error("The drive is broken.");
    });
    EXPECT_FALSE(failed.reached);
}

// R-TYPE-002 TC-3
TEST(profiles, a_project_remembers_its_type) {
    Space space;
    space.file("jewelry.json", R"({"id":"jewelry","name":"Jewelry","basedOn":"print3d","units":"in_decimals"})");
    const auto path = space.folder.path("ring.hackcad");
    const auto with_folder = space.load(), without = core::make_profiles({});
    core::Project made;
    made.model = core::new_model(type(with_folder, "jewelry"));
    core::Session first(std::move(made));
    EXPECT_FALSE(first.state().unsaved) << "a new project of any type";
    ASSERT_TRUE(std::holds_alternative<std::uint64_t>(first.execute(commands::part("Ring"))));
    ASSERT_FALSE(first.save(path));

    const auto open = [&] { return std::get<std::unique_ptr<core::Session>>(core::Session::open(path, {}, {})); };
    const auto second = open();
    const auto before = second->document().snapshot();
    EXPECT_EQ(core::type_of(without, *before).id, "print3d");
    EXPECT_EQ(core::write(*before), core::write(*first.document().snapshot()));
    EXPECT_EQ(before->units, Units::inch_decimals);
    ASSERT_FALSE(second->save(path));

    const auto third = open();
    const auto after = third->document().snapshot();
    EXPECT_EQ(core::type_of(with_folder, *after).id, "jewelry");
    EXPECT_EQ(core::write(*after), core::write(*before));
    EXPECT_EQ(after->units, Units::inch_decimals);
}
