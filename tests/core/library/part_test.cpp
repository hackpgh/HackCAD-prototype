// Reading library parts (R-LIB-001): one file per part, every fault refused with its name, nothing run or followed.
#include "library_work.h"
#include "recipes.h"

#include "../temporary.h"

#include "core/disk.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <functional>
#include <string>
#include <variant>
#include <vector>

using namespace library_work;

namespace {

constexpr const char *SCREW = "socket-head-cap-screw-metric";

// A library folder with these files in `library`.
void put_files(const Temporary &folder, const std::vector<std::pair<std::string, std::string>> &files) {
    std::filesystem::create_directories(folder.folder() / "library");
    for (const auto &[name, text] : files)
        put(folder.path("library/" + name), text);
}

} // namespace

// R-LIB-001 TC-1: a socket head cap screw with two sizes and its source; a copy without a source says so.
TEST(library_part, a_screw_has_its_sizes_and_its_source) {
    const auto &screw = builtin(SCREW);
    ASSERT_NE(library::find_size(screw, "M3 × 8"), nullptr);
    ASSERT_NE(library::find_size(screw, "M3 × 10"), nullptr);
    EXPECT_EQ(screw.exposed, std::vector<std::string>{"length"});
    EXPECT_FALSE(screw.connectors.empty());
    EXPECT_FALSE(screw.footprint.empty());
    EXPECT_NE(library::source_of(screw).find("ISO 4762"), std::string::npos);
    // Under the head, which sits on z = 0, the screw is as long as its size says.
    EXPECT_NEAR(measures(solid(screw, "M3 × 10")).low.z, -10, 0.01);
    EXPECT_NEAR(measures(solid(screw, "M3 × 8")).low.z, -8, 0.01);

    const auto copy = changed(screw, [](json::Value &file) {
        std::get<json::Object>(at(file, "metadata").content).erase("source");
        at(file, "id") = {std::string("my-screw")};
    });
    const auto read = library::read_part(copy);
    ASSERT_TRUE(std::holds_alternative<library::Part>(read)) << refusal_of(copy);
    const auto &mine = std::get<library::Part>(read);
    EXPECT_EQ(library::source_of(mine), "Source not stated");
    EXPECT_NEAR(measures(solid(mine, "M3 × 10")).low.z, -10, 0.01);
}

// R-LIB-001 TC-2: each fault is refused with its own reason; nothing in a file is run or followed.
TEST(library_part, faulty_files_are_refused_with_their_reasons) {
    const auto &screw = builtin(SCREW);
    const auto step = [](json::Value &file) -> json::Value & {
        return std::get<json::Array>(at(at(file, "part"), "features").content).at(1);
    };
    const std::vector<std::pair<std::string, std::string>> cases = {
        {changed(screw, [&](json::Value &file) { at(step(file), "type") = {std::string("teleport")}; }),
         "Step 2 is of a type that this HackCAD does not know: \"teleport\"."},
        {changed(screw, [](json::Value &file) { std::get<json::Object>(file.content).erase("id"); }), "The part has no \"id\"."},
        {changed(screw, [&](json::Value &file) { std::get<json::Object>(step(file).content).erase("id"); }), "Step 2 has no \"id\"."},
        {changed(screw,
                 [](json::Value &file) {
                     auto &row = std::get<json::Array>(at(file, "sizes").content).at(0);
                     at(at(row, "values"), "colour") = {std::string("3 mm")};
                 }),
         "Size \"M2 × 4\" names \"colour\", which is not a setting of the part."},
        {changed(screw, [&](json::Value &file) { at(at(step(file), "params"), "script") = {std::string("rm -rf ~")}; }),
         "It holds a script (\"script\"). A library part is data only; HackCAD runs nothing in it."},
        {changed(screw, [](json::Value &file) { at(file, "macro") = {std::string("Sub Main")}; }),
         "It holds a script (\"macro\"). A library part is data only; HackCAD runs nothing in it."},
        {changed(screw, [](json::Value &file) { at(at(file, "metadata"), "supplier") = {std::string("https://example.com/m3")}; }),
         "It holds a link (\"supplier\"). A library part is data only; HackCAD follows no link in it."},
        {changed(screw, [](json::Value &file) { at(file, "thumbnail") = {std::string("x")}; }),
         "Unknown entry \"thumbnail\" in the file. This HackCAD reads only the entries that it knows."},
        {changed(screw, [](json::Value &file) { at(file, "format") = {2.0}; }), "The part was made for a newer HackCAD (format 2)."},
        {changed(screw, [](json::Value &file) { at(file, "top") = {std::string("left")}; }),
         "The \"top\" of a part is \"below\", or it is left out."},
        {"{\"format\": 1,", "The file is not JSON."},
    };
    for (const auto &[text, reason] : cases)
        EXPECT_EQ(refusal_of(text), reason);
}

// M-LIB-1 F7 to F9 (R-LIB-014, R-LIB-015): places that are formulas, holes in a row, whole numbers that count what fits, the process.
TEST(library_part, places_counts_and_process_are_read_or_refused) {
    const auto &rail = builtin("linear-rail-mgn9");
    const auto &end = *library::connector_of(rail, "last hole");
    EXPECT_FALSE(end.formulas[0].empty());
    EXPECT_TRUE(end.formulas[2].empty()) << "a number stays a number";
    EXPECT_FALSE(rail.footprint.front().count.empty());
    EXPECT_EQ(rail.counts.size(), 1U);
    EXPECT_EQ(rail.process, "cut");
    const auto entry = [](json::Value &file, const std::string &list, const std::string &name, json::Value value) {
        at(std::get<json::Array>(at(file, list).content).front(), name) = std::move(value);
    };
    const auto place = [](json::Value x) { return json::Value{json::Array{std::move(x), {0.0}, {0.0}}}; };
    const auto count = [](json::Value value) { return [value](json::Value &file) { at(file, "counts") = value; }; };
    const auto metadata = [](const std::string &process, bool bought) {
        return [=](json::Value &file) {
            at(at(file, "metadata"), "process") = {process};
            at(at(file, "metadata"), "bought") = {bought};
        };
    };
    const std::vector<std::pair<std::function<void(json::Value &)>, std::string>> cases = {
        {[&](json::Value &file) { entry(file, "connectors", "at", place({true})); },
         "A connector needs a \"name\", \"kind\" axis or seat, \"at\" as three numbers or formulas, and \"direction\" as three numbers."},
        {[&](json::Value &file) {
             for (auto &one : std::get<json::Array>(at(file, "connectors").content))
                 at(one, "at") = place({std::string("length")});
         },
         "The place of the connector \"seat\", on which the part stands, is three numbers."},
        {count({3.0}), "\"counts\" is not an object."},
        {count({json::Object{{"holes", {json::Object{}}}}}), "\"counts\" names \"holes\", which is not a setting of the part."},
        {count({json::Object{{"length", {1.0}}}}), "A count is not an object."},
        {count({json::Object{{"length", {json::Object{{"along", {std::string("length")}}}}}}}), "A count needs \"along\" and \"every\" as formulas."},
        {metadata("melt", false), "The \"process\" of a part is print, cut or bought."},
        {metadata("cut", true), "A part is bought or has the process cut, not both."},
    };
    for (const auto &[change, reason] : cases)
        EXPECT_EQ(refusal_of(changed(rail, change)), reason);
}

// R-LIB-001 C4: too large, too many steps, too many sizes: refused before anything is worked out.
TEST(library_part, limits_are_checked_first) {
    const auto &screw = builtin(SCREW);
    EXPECT_EQ(refusal_of(std::string(library::LARGEST_FILE + 1, ' ')), "The file is larger than 20 MB. A library part is never that large.");
    const auto steps = changed(screw, [](json::Value &file) {
        auto &list = std::get<json::Array>(at(at(file, "part"), "features").content);
        list.assign(library::MOST_STEPS + 1, list.front());
    });
    EXPECT_EQ(refusal_of(steps), "The part has 2001 steps; a library part may have at most 2000.");
    const auto sizes = changed(screw, [](json::Value &file) {
        json::Array rows;
        for (std::size_t i = 0; i <= library::MOST_SIZES; ++i)
            rows.push_back({json::Object{{"name", {std::to_string(i)}}, {"values", {json::Object{}}}}});
        at(file, "sizes") = {std::move(rows)};
    });
    EXPECT_EQ(refusal_of(sizes), "The part has 10001 sizes; a library part may have at most 10000.");
}

// R-LIB-001 TC-2, C4: a file of 25 MB in a library folder is refused without being read; the others are read.
TEST(library_part, a_huge_file_in_a_folder_is_refused) {
    Temporary folder;
    const auto &screw = builtin(SCREW);
    put_files(folder, {{"huge.json", std::string(25u * 1024 * 1024, ' ')},
                       {"mine.json", changed(screw, [](json::Value &file) { at(file, "id") = {std::string("my-screw")}; })},
                       {"again.json", screw.text}});
    const auto library = library::load_library(folder.path(""), "");
    EXPECT_NE(library::find_part(library, "my-screw"), nullptr);
    ASSERT_EQ(library.faulty.size(), 2u);
    EXPECT_EQ(library.faulty[0].file, "again.json");
    EXPECT_EQ(library.faulty[0].reason, "The ID \"socket-head-cap-screw-metric\" is already that of Socket head cap screw (metric) (built-in).");
    EXPECT_EQ(library.faulty[1].file, "huge.json");
    EXPECT_EQ(library.faulty[1].reason, "The file is larger than 20 MB. A library part is never that large.");
    EXPECT_EQ(library::find_part(library, "my-screw")->origin, library::Origin::space);
}

// The parts of the space come before the member's own; a part of the member with the ID of one of the space is refused.
TEST(library_part, the_space_and_the_member_add_parts) {
    Temporary space, member;
    const auto &screw = builtin(SCREW);
    const auto mine = changed(screw, [](json::Value &file) { at(file, "id") = {std::string("my-screw")}; });
    put_files(space, {{"shared.json", mine}});
    put_files(member, {{"mine.json", mine}});
    const auto library = library::load_library(space.path(""), member.path(""));
    EXPECT_EQ(library.parts.size(), library::builtin_library().parts.size() + 1);
    ASSERT_EQ(library.faulty.size(), 1u);
    EXPECT_EQ(library.faulty[0].file, "mine.json");
    // No folder, or one without `library`: only the built-in parts.
    EXPECT_EQ(library::load_library(space.path("nothing"), "").parts.size(), library::builtin_library().parts.size());
}

// The files of data/library are what the recipes make: run library_maker after a recipe changes.
TEST(library_part, the_built_in_files_are_those_of_the_recipes) {
    const auto files = recipes::all();
    for (const auto &faulty : library::builtin_library().faulty)
        ADD_FAILURE() << faulty.file << ": " << faulty.reason;
    ASSERT_EQ(files.size(), library::builtin_library().parts.size());
    for (const auto &file : files) {
        const auto there = disk::read(std::string(HACKCAD_DATA) + "/library/" + file.name);
        ASSERT_TRUE(std::holds_alternative<std::string>(there)) << file.name;
        EXPECT_EQ(std::get<std::string>(there), file.text) << file.name << ": run library_maker data/library";
    }
}
