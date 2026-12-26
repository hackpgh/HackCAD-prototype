// A part published as a template (R-LIB-009), suggestions to its owner and the Gridfinity set (R-LIB-010), and templates that
// come broken, huge or hostile from another member.
#include "library_work.h"

#include "../command_work.h"
#include "../commands.h"
#include "../params_fixtures.h"
#include "../temporary.h"

#include "hackcad/hc_api.h"

#include "core/library/build.h"
#include "core/files.h"
#include "core/library/insert_commands.h"
#include "core/library/publish.h"
#include "core/library/space.h"
#include "core/schema.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

using namespace library_work;

namespace {

namespace fs = std::filesystem;

// A Gridfinity bin in a project that also has a baseplate: grid and unit_h of the project, units_x, units_y and units_h that the
// bin's sizes use, and dividers and label of the bin itself; the baseplate's plate_x is used by nothing of the bin.
commands::Work bin_project() {
    commands::Work work;
    for (const auto &[name, formula] : std::vector<std::pair<std::string, std::string>>{
             {"grid", "42 mm"}, {"unit_h", "7 mm"}, {"units_x", "2"}, {"units_y", "1"}, {"units_h", "3"}, {"plate_x", "4"}})
        work.good(params_fixtures::add(name, formula));
    work.good(commands::part("Bin"));
    work.good(params_fixtures::add_to("part-1", "dividers", "1"));
    work.good(params_fixtures::add_to("part-1", "label", "yes"));
    work.good(params_fixtures::extrude("part-1", "units_x * grid - 0.5", "units_y * grid - 0.5", "units_h * unit_h"));
    work.good(commands::part("Baseplate"));
    work.good(params_fixtures::extrude("part-2", "plate_x * grid", "plate_x * grid", "5 mm"));
    return work;
}

library::Publishing bin_publishing() {
    library::Publishing publishing{.part = "part-1", .name = "Gridfinity bin", .shelf = "storage", .tags = {"gridfinity"},
                                   .source = "Measured by me", .settings = {}, .sizes = {}};
    for (const auto *name : {"units_x", "units_y", "units_h", "dividers", "label"})
        publishing.settings.push_back({.name = name, .open = true, .label = {}, .smallest = {}, .largest = {}});
    publishing.settings.front() = {.name = "units_x", .open = true, .label = "Cells wide", .smallest = "1", .largest = "6"};
    publishing.sizes.push_back({"Screws", {{"units_x", "1"}, {"units_h", "3"}}});
    publishing.sizes.push_back({"Drivers", {{"units_x", "3"}, {"units_h", "6"}}});
    return publishing;
}

std::string template_text(const commands::Work &work, const library::Publishing &publishing = bin_publishing()) {
    auto made = library::template_of(work.model(), publishing);
    if (const auto *refusal = std::get_if<core::Refusal>(&made)) {
        ADD_FAILURE() << refusal->reason;
        return {};
    }
    return std::get<std::string>(made);
}

library::Part part_of(const std::string &text) {
    auto read = library::read_part(text, library::Origin::space);
    if (const auto *refusal = std::get_if<core::Refusal>(&read))
        throw std::runtime_error(refusal->reason);
    return std::get<library::Part>(std::move(read));
}

std::string refusal_of(const std::optional<core::Refusal> &refusal) { return refusal ? refusal->reason : std::string(); }

template <class T> std::string refusal_of(const std::variant<T, core::Refusal> &result) {
    const auto *refusal = std::get_if<core::Refusal>(&result);
    return refusal ? refusal->reason : std::string();
}

// A space folder whose library asks for approval or not.
struct Space {
    Temporary folder;
    explicit Space(bool ask = true) {
        fs::create_directories(folder.folder() / "library");
        put(folder.path("library/approval.settings"), ask ? R"({"askForApproval": true})" : R"({"askForApproval": false})");
    }
    std::string path() const { return folder.path(""); }
};

library::Target to_space(const Space &space, const std::string &who, const std::string &date = "2026-12-23") {
    return {.folder = space.path(), .space = true, .who = who, .date = date};
}

std::string published(const library::Target &target, const std::string &text) {
    const auto done = library::publish(target, text);
    if (const auto *refusal = std::get_if<core::Refusal>(&done))
        return refusal->reason;
    return std::get<library::Published>(done).where + "@" + std::get<library::Published>(done).version;
}

std::vector<std::string> names_of(const library::Part &part) {
    std::vector<std::string> names;
    for (const auto &parameter : *part.parameters.as<json::Array>())
        names.push_back(*parameter.member("name")->as<std::string>());
    return names;
}

} // namespace

// R-LIB-009 TC-1: the template holds the bin and the parameters it depends on, not the baseplate; five settings are open and two
// locked; publishing it twice gives versions 1 and 2, with its owner and date.
TEST(publish_template, holds_the_part_and_what_it_depends_on_and_counts_versions) {
    auto work = bin_project();
    const auto text = template_text(work);
    const auto part = part_of(text);
    EXPECT_EQ(part.id, "gridfinity-bin");
    EXPECT_EQ(part.features.member("name")->as<std::string>() ? *part.features.member("name")->as<std::string>() : "", "Bin");
    EXPECT_EQ(text.find("Baseplate"), std::string::npos);
    EXPECT_EQ(text.find("plate_x"), std::string::npos);
    auto names = names_of(part);
    std::sort(names.begin(), names.end());
    EXPECT_EQ(names, (std::vector<std::string>{"dividers", "grid", "label", "unit_h", "units_h", "units_x", "units_y"}));
    EXPECT_EQ(part.exposed, (std::vector<std::string>{"units_x", "units_y", "units_h", "dividers", "label"}));
    EXPECT_TRUE(library::is_locked(part, "grid"));
    EXPECT_TRUE(library::is_locked(part, "unit_h"));
    EXPECT_FALSE(library::is_locked(part, "label"));
    EXPECT_EQ(part.settings.at("units_x").label, "Cells wide");
    EXPECT_EQ(part.source, "Measured by me");
    EXPECT_EQ(part.sizes.size(), 2u);

    Space space(false);
    EXPECT_EQ(published(to_space(space, "Ana", "2026-12-20"), text), "shelf@1");
    EXPECT_EQ(published(to_space(space, "Ana", "2026-12-23"), text), "shelf@2");
    const auto shelf = library::load_library(space.path(), std::string());
    const auto *on_shelf = library::find_part(shelf, "gridfinity-bin");
    ASSERT_NE(on_shelf, nullptr);
    EXPECT_EQ(on_shelf->version, "2");
    EXPECT_EQ(on_shelf->owner, "Ana");
    EXPECT_EQ(on_shelf->date, "2026-12-23");
    EXPECT_EQ(library::earlier_versions(space.path(), "gridfinity-bin"), (std::vector<std::string>{"1"}));
    // The project is as it was (C7).
    EXPECT_EQ(work.model().parts.size(), 2u);
}

// A part that is all locked is possible (DLG-LIB-01 S1): its settings say so, and none is open.
TEST(publish_template, may_lock_every_setting) {
    auto work = bin_project();
    auto publishing = bin_publishing();
    publishing.settings.clear();
    publishing.sizes.clear();
    const auto part = part_of(template_text(work, publishing));
    EXPECT_TRUE(part.exposed.empty());
    EXPECT_TRUE(library::is_locked(part, "units_x"));
    EXPECT_TRUE(library::is_locked(part, "label"));
}

// DLG-LIB-01 S1: a part without a single parameter can be published, everything fixed.
TEST(publish_template, holds_a_part_without_parameters) {
    commands::Work work;
    work.good(commands::part("Block"));
    work.good(params_fixtures::extrude("part-1", "20 mm", "10 mm", "5 mm"));
    const library::Publishing publishing{.part = "part-1", .name = "Block", .shelf = "storage", .tags = {}, .source = {}, .settings = {},
                                         .sizes = {}};
    const auto part = part_of(template_text(work, publishing));
    EXPECT_EQ(part.name, "Block");
    EXPECT_TRUE(part.exposed.empty());
}

// R-LIB-009 TC-2: an inserted copy takes values within the limits of an open setting, and refuses one outside them, naming them,
// and any value of a locked one.
TEST(publish_template, an_inserted_copy_keeps_to_the_limits_and_the_locks) {
    auto bins = bin_project();
    const auto text = template_text(bins);
    const auto part = part_of(text);
    const auto built = library::build(part, "", {{"units_x", "3"}});
    ASSERT_TRUE(std::holds_alternative<kernel::Shape>(built)) << std::get<core::Refusal>(built).reason;
    const auto box = measures(std::get<kernel::Shape>(built));
    EXPECT_NEAR(box.high.x - box.low.x, 125.5, 1e-6);

    commands::Work work;
    const auto insert = [&](const std::string &settings) {
        return work.run(commands::make("insert_part", R"({"file":)" + json::write(json::Value{text}) + R"(,"settings":)" + settings + "}"));
    };
    EXPECT_EQ(insert(R"({"units_x":"3"})"), "ok");
    EXPECT_EQ(insert(R"({"units_x":"7"})"), "Cells wide (units_x) of Gridfinity bin may be from 1 to 6.");
    EXPECT_EQ(insert(R"({"units_x":"0.5"})"), "Cells wide (units_x) of Gridfinity bin may be from 1 to 6.");
    EXPECT_EQ(insert(R"({"grid":"50 mm"})"), "The setting grid of Gridfinity bin is locked.");
}

// R-LIB-009 C6: a name or ID that another owner has on the shelf, or waiting for approval, is refused; the owner may publish a
// new version of their own.
TEST(publish_template, refuses_a_name_that_another_owner_uses) {
    auto work = bin_project();
    const auto text = template_text(work);
    Space space;
    EXPECT_EQ(published(to_space(space, "Ana"), text), "request@1");
    EXPECT_EQ(published(to_space(space, "Ben"), text), "Gridfinity bin is already in the space library, shared by Ana. Choose another name.");
    EXPECT_EQ(published(to_space(space, "Ana"), text), "request@2");
    auto publishing = bin_publishing();
    publishing.name = "Disc magnet";
    EXPECT_NE(published(to_space(space, "Ana"), template_text(work, publishing)).find("built-in"), std::string::npos);
}

// R-LIB-009 C4: a size that does not build keeps the template from being published, naming the size.
TEST(publish_template, refuses_a_size_that_does_not_build) {
    auto work = bin_project();
    auto publishing = bin_publishing();
    publishing.sizes.push_back({"Flat", {{"units_h", "0"}}});
    Space space;
    EXPECT_NE(published(to_space(space, "Ana"), template_text(work, publishing)).find("Size Flat does not build"), std::string::npos);
    EXPECT_FALSE(fs::exists(space.folder.folder() / "library-requests"));
}

// R-LIB-009 C7: to the member's own library when the space cannot be written; versions count there too.
TEST(publish_template, goes_to_my_library) {
    auto work = bin_project();
    const auto text = template_text(work);
    Temporary member;
    const library::Target mine{.folder = member.path(""), .space = false, .who = "Ana", .date = "2026-12-23"};
    EXPECT_EQ(published(mine, text), "mine@1");
    EXPECT_EQ(published(mine, text), "mine@2");
    const auto mine_library = library::load_library(std::string(), member.path(""));
    ASSERT_NE(library::find_part(mine_library, "gridfinity-bin"), nullptr);
    EXPECT_EQ(library::find_part(mine_library, "gridfinity-bin")->version, "2");
}

// What a template may not be: a setting it does not have, a limit that cannot be worked out, a step of another part.
TEST(publish_template, refuses_what_cannot_be_a_template) {
    auto work = bin_project();
    auto publishing = bin_publishing();
    publishing.settings.push_back({.name = "plate_x", .open = true, .label = {}, .smallest = {}, .largest = {}});
    EXPECT_EQ(refusal_of(library::template_of(work.model(), publishing)), "Bin has no setting \"plate_x\".");
    publishing = bin_publishing();
    publishing.settings.front().largest = "six";
    EXPECT_NE(refusal_of(library::template_of(work.model(), publishing)).find("largest of units_x"), std::string::npos);
    publishing = bin_publishing();
    publishing.part = "part-9";
    EXPECT_EQ(refusal_of(library::template_of(work.model(), publishing)), "There is no part part-9.");
    publishing = bin_publishing();
    publishing.name = "  ";
    EXPECT_EQ(refusal_of(library::template_of(work.model(), publishing)), "Give the template a name.");
}

// A template from another member is data and nothing else (R-APP-019 C3, R-LIB-001 C3): settings with a script, a link, an
// unknown entry, or naming a setting the part does not have, are refused when it is read.
TEST(publish_template, hostile_settings_are_refused) {
    auto work = bin_project();
    const auto text = template_text(work);
    const auto with = [&](const std::string &settings) {
        return refusal_of(std::string_view(changed(part_of(text), [&](json::Value &file) { at(file, "settings") = *json::parse(settings); })));
    };
    EXPECT_NE(with(R"({"units_x":{"label":"https://example.com/x"}})").find("link"), std::string::npos);
    EXPECT_NE(with(R"({"units_x":{"script":"rm"}})").find("script"), std::string::npos);
    EXPECT_NE(with(R"({"units_x":{"colour":"red"}})").find("Unknown entry"), std::string::npos);
    EXPECT_NE(with(R"({"nothing":{}})").find("not a setting"), std::string::npos);
    EXPECT_NE(with(R"({"units_x":{"smallest":1}})").find("no text"), std::string::npos);
    EXPECT_NE(with(R"([1])").find("not an object"), std::string::npos);
}

// R-LIB-010 TC-1: Ben's suggestion with a changed copy is taken over by Ana and published as version 2; the part on the shelf
// changes only then. His next one is closed with a reply. Both are kept with their state.
TEST(suggestions, are_kept_taken_over_and_closed) {
    auto work = bin_project();
    Space space(false);
    ASSERT_EQ(published(to_space(space, "Ana"), template_text(work)), "shelf@1");
    const auto thicker = changed(part_of(template_text(work)), [](json::Value &file) { at(file, "name") = json::Value{std::string("Gridfinity bin")}; });
    EXPECT_EQ(refusal_of(library::suggest(space.path(), "Ben", "2026-12-21", "gridfinity-bin", "thicker floor", thicker)), "");
    EXPECT_EQ(library::find_part(library::load_library(space.path(), std::string()), "gridfinity-bin")->version, "1");
    const auto open = library::open_suggestions(space.path(), "Ana");
    ASSERT_EQ(open.size(), 1u);
    EXPECT_EQ(open[0].author, "Ben");
    EXPECT_TRUE(open[0].copy);
    EXPECT_TRUE(library::open_suggestions(space.path(), "Ben").empty());

    EXPECT_NE(refusal_of(library::take_over(space.path(), "Ben", "gridfinity-bin", open[0].number)).find("Only"), std::string::npos);
    const auto copy = library::take_over(space.path(), "Ana", "gridfinity-bin", open[0].number);
    ASSERT_TRUE(std::holds_alternative<std::string>(copy)) << refusal_of(copy);
    EXPECT_EQ(published(to_space(space, "Ana"), std::get<std::string>(copy)), "shelf@2");

    EXPECT_EQ(refusal_of(library::suggest(space.path(), "Ben", "2026-12-22", "gridfinity-bin", "a label slot")), "");
    const auto second = library::open_suggestions(space.path(), "Ana");
    ASSERT_EQ(second.size(), 1u);
    EXPECT_FALSE(second[0].copy);
    EXPECT_EQ(refusal_of(library::close_suggestion(space.path(), "Ana", "gridfinity-bin", second[0].number, " ")),
              "Write a reply: whoever suggested it reads it.");
    EXPECT_EQ(refusal_of(library::close_suggestion(space.path(), "Ana", "gridfinity-bin", second[0].number, "There is a label already.")), "");
    EXPECT_TRUE(library::open_suggestions(space.path(), "Ana").empty());

    const auto all = library::suggestions(space.path(), "gridfinity-bin");
    ASSERT_EQ(all.size(), 2u);
    EXPECT_EQ(all[0].state, "taken");
    EXPECT_EQ(all[0].text, "thicker floor");
    EXPECT_EQ(all[1].state, "closed");
    EXPECT_EQ(all[1].reply, "There is a label already.");
    EXPECT_EQ(all[1].author, "Ben");
}

// Suggestions from another member are untrusted: a part that is not there, a path for an ID, an empty text, a copy that is no
// part, of another ID or too large, and numbers that lead elsewhere are refused; nothing is written for them.
TEST(suggestions, refuse_what_is_broken_or_hostile) {
    auto work = bin_project();
    Space space(false);
    ASSERT_EQ(published(to_space(space, "Ana"), template_text(work)), "shelf@1");
    const auto suggest = [&](const std::string &id, const std::string &text, const std::string &copy = {}) {
        return refusal_of(library::suggest(space.path(), "Ben", "2026-12-21", id, text, copy));
    };
    EXPECT_EQ(suggest("nothing", "x"), "There is no part nothing in the space library.");
    EXPECT_NE(suggest("../library/gridfinity-bin", "x").find("may hold only"), std::string::npos);
    EXPECT_EQ(suggest("gridfinity-bin", "  "), "Say what you suggest.");
    EXPECT_EQ(suggest("gridfinity-bin", std::string(library::LONGEST_TEXT + 1, 'a')), "The text is too long.");
    EXPECT_NE(suggest("gridfinity-bin", "x", "{ not json").find("not a library part"), std::string::npos);
    EXPECT_NE(suggest("gridfinity-bin", "x", builtin("disc-magnet").text).find("is not gridfinity-bin"), std::string::npos);
    EXPECT_NE(suggest("gridfinity-bin", "x", std::string(library::LARGEST_FILE + 1, ' ')).find("20 MB"), std::string::npos);
    EXPECT_NE(suggest("gridfinity-bin", "x", R"({"format":1,"script":"rm -rf"})").find("script"), std::string::npos);
    EXPECT_FALSE(fs::exists(space.folder.folder() / "library-suggestions"));
    EXPECT_NE(refusal_of(library::take_over(space.path(), "Ana", "gridfinity-bin", "../../library/x")).find("no suggestion"), std::string::npos);
    EXPECT_NE(refusal_of(library::close_suggestion(space.path(), "Ana", "gridfinity-bin", "7", "ok")).find("no suggestion"), std::string::npos);
    // A suggestion's files broken on the drive: listed as far as they can be read, never followed.
    fs::create_directories(space.folder.folder() / "library-suggestions" / "gridfinity-bin");
    put(space.folder.path("library-suggestions/gridfinity-bin/1.suggestion.json"), "{ broken");
    put(space.folder.path("library-suggestions/gridfinity-bin/2.suggestion.json"), R"({"author":["x"],"text":"https://example.com"})");
    const auto all = library::suggestions(space.path(), "gridfinity-bin");
    ASSERT_EQ(all.size(), 2u);
    EXPECT_EQ(all[0].state, "open");
    EXPECT_EQ(all[1].author, "");
    EXPECT_EQ(refusal_of(library::take_over(space.path(), "Ana", "gridfinity-bin", "2")), "This suggestion has no changed copy.");
}

// The view that the publish dialog reads (DLG-LIB-01 E3, E4, S2): the parameters of the part, the template's file and a red row
// for a size that does not build; kept to the schema.
TEST(publish_template, the_dialog_view_builds_each_size) {
    const auto work = bin_project();
    const auto read = [&](const std::string &args) {
        const auto given = *json::parse(args);
        EXPECT_EQ(schema::check(given, *schema::definition("query:part_template")).value_or(""), "");
        auto result = core::library_commands::template_apart_view().read(work.model(), given, {});
        EXPECT_EQ(schema::check(result, *schema::definition("view:part_template")).value_or(""), "") << json::write(result);
        return result;
    };
    const auto first = read("{}");
    EXPECT_EQ(*first.member("part")->as<std::string>(), "part-1");
    EXPECT_EQ(first.member("parts")->as<json::Array>()->size(), 2u);
    std::vector<std::string> names;
    for (const auto &row : *first.member("parameters")->as<json::Array>())
        names.push_back(*row.member("name")->as<std::string>());
    EXPECT_EQ(names, (std::vector<std::string>{"grid", "unit_h", "units_x", "units_y", "units_h", "dividers", "label"}));
    EXPECT_EQ(*first.member("problem")->as<std::string>(), "Give the template a name.");

    const auto sized = read(R"({"part":"part-1","name":"Gridfinity bin","shelf":"storage","settings":[{"name":"units_h","open":true}],
        "sizes":[{"name":"Screws","values":{"units_h":"3"}},{"name":"Flat","values":{"units_h":"0"}}]})");
    EXPECT_EQ(*sized.member("problem")->as<std::string>(), "");
    EXPECT_EQ(*sized.member("id")->as<std::string>(), "gridfinity-bin");
    EXPECT_FALSE(sized.member("file")->as<std::string>()->empty());
    const auto &sizes = *sized.member("sizes")->as<json::Array>();
    ASSERT_EQ(sizes.size(), 2u);
    EXPECT_EQ(*sizes[0].member("fault")->as<std::string>(), "");
    EXPECT_NE(*sizes[1].member("fault")->as<std::string>(), "");
}

// Publishing, suggesting and answering through the C interface (R-LIB-009 C5, R-LIB-010 C1 to C3): the answer names the version, the
// library names the owner and, for the owner, the open suggestions.
TEST(publish_template, through_the_c_interface) {
    const Space space(false);
    const auto file = template_text(bin_project());
    const auto change = [&](json::Object fields) {
        fields.emplace("space", json::Value{space.path()});
        fields.emplace("date", json::Value{std::string("2026-12-23")});
        const auto status = hc_change_space_library(json::write({std::move(fields)}).c_str());
        return status == HC_OK ? std::string("ok") : std::string(hc_last_error());
    };
    const auto answer = [] { return *json::parse(hc_space_library_answer()); };
    EXPECT_EQ(change({{"do", {std::string("publish")}}, {"who", {std::string("ana")}}, {"file", {file}}}), "ok");
    EXPECT_EQ(schema::check(answer(), *schema::definition("space_library_answer")).value_or(""), "");
    EXPECT_EQ(*answer().member("version")->as<std::string>(), "1");
    EXPECT_EQ(*answer().member("where")->as<std::string>(), "shelf");
    EXPECT_EQ(change({{"do", {std::string("publish")}}, {"who", {std::string("ben")}}, {"file", {file}}}),
              "Gridfinity bin is already in the space library, shared by ana. Choose another name.");
    EXPECT_EQ(change({{"do", {std::string("suggest")}}, {"who", {std::string("ben")}}, {"id", {std::string("gridfinity-bin")}},
                      {"text", {std::string("A label slot, please")}}, {"copy", {file}}}),
              "ok");
    EXPECT_EQ(change({{"do", {std::string("suggest")}}, {"who", {std::string("ben")}}, {"id", {std::string("gridfinity-bin")}}, {"text", {std::string(" ")}}}),
              "Say what you suggest.");

    const auto reading = json::write({json::Object{{"space", {space.path()}}, {"who", {std::string("ana")}}}});
    const std::unique_ptr<hc_library, decltype(&hc_free_library)> library(hc_read_library(reading.c_str()), &hc_free_library);
    ASSERT_TRUE(library) << hc_last_error();
    const auto text = *json::parse(hc_library_text(library.get()));
    EXPECT_EQ(schema::check(text, *schema::definition("library")).value_or(""), "");
    const auto *state = text.member("space");
    EXPECT_TRUE(*state->member("mayPublish")->as<bool>());
    const auto &suggestions = *state->member("suggestions")->as<json::Array>();
    ASSERT_EQ(suggestions.size(), 1u);
    EXPECT_EQ(*suggestions[0].member("author")->as<std::string>(), "ben");
    EXPECT_TRUE(*suggestions[0].member("copy")->as<bool>());
    const auto &parts = *text.member("parts")->as<json::Array>();
    const auto bin = std::find_if(parts.begin(), parts.end(), [](const json::Value &part) { return *part.member("id")->as<std::string>() == "gridfinity-bin"; });
    ASSERT_NE(bin, parts.end());
    EXPECT_EQ(*bin->member("owner")->as<std::string>(), "ana");

    const auto number = *suggestions[0].member("number")->as<std::string>();
    EXPECT_EQ(change({{"do", {std::string("takeOver")}}, {"who", {std::string("ben")}}, {"id", {std::string("gridfinity-bin")}}, {"number", {number}}}),
              "Only ana may take over or close a suggestion to Gridfinity bin.");
    const auto project = space.path() + "/mine/Gridfinity bin.hackcad"; // opened to edit it (DLG-LIB-04 E5)
    EXPECT_EQ(change({{"do", {std::string("takeOver")}}, {"who", {std::string("ana")}}, {"id", {std::string("gridfinity-bin")}},
                      {"number", {number}}, {"project", {project}}}),
              "ok");
    EXPECT_EQ(*answer().member("file")->as<std::string>(), file);
    EXPECT_EQ(*answer().member("project")->as<std::string>(), project);
    const auto opened = core::open(project);
    ASSERT_TRUE(std::holds_alternative<core::Project>(opened));
    EXPECT_EQ(std::get<core::Project>(opened).model.parameters.size(), 7u);
    EXPECT_EQ(change({{"do", {std::string("closeSuggestion")}}, {"who", {std::string("ana")}}, {"id", {std::string("gridfinity-bin")}},
                      {"number", {number}}, {"reply", {std::string("Done in version 2")}}}),
              "ok");
}
