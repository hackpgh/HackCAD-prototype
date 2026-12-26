// The library through the C interface (R-LIB-001, R-LIB-002 C2 and C3, SCR-LIB-01): what a shell reads of it.
#include "library_work.h"

#include "../temporary.h"

#include "hackcad/hc_api.h"

#include "core/schema.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <memory>
#include <string>

using namespace library_work;

namespace {

struct FreeLibrary {
    void operator()(hc_library *library) const { hc_free_library(library); }
};
using Library = std::unique_ptr<hc_library, FreeLibrary>;

json::Value parsed(const char *text) {
    auto value = json::parse(text ? text : "");
    return value ? *value : json::Value{};
}

// The IDs a search finds, as JSON.
std::string found(hc_library *library, const char *text, const char *shelves) {
    const char *ids = nullptr;
    EXPECT_EQ(hc_search_library(library, text, shelves, &ids), HC_OK) << hc_last_error();
    return ids ? ids : "";
}

} // namespace

// A space's parts come after the built-in ones, and a refused file is named with its reason; the text keeps to the schema.
TEST(library_api, reads_the_space_and_names_refused_files) {
    Temporary space;
    std::filesystem::create_directories(space.folder() / "library");
    put(space.path("library/shop-screw.json"), changed(builtin("socket-head-cap-screw-metric"), [](json::Value &file) {
            at(file, "id") = {std::string("shop-screw")};
            at(file, "name") = {std::string("Shop screw")};
        }));
    put(space.path("library/macro.json"), changed(builtin("hex-nut-metric"), [](json::Value &file) {
            at(file, "id") = {std::string("macro-nut")};
            at(file, "script") = {std::string("print('hello')")};
        }));
    const Library library(hc_load_library(space.path("").c_str(), nullptr));
    ASSERT_TRUE(library);
    const auto text = parsed(hc_library_text(library.get()));
    EXPECT_EQ(schema::check(text, *schema::definition("library")).value_or(""), "");
    const auto &parts = *text.member("parts")->as<json::Array>();
    ASSERT_EQ(parts.size(), library::builtin_library().parts.size() + 1);
    EXPECT_EQ(*parts.back().member("id")->as<std::string>(), "shop-screw");
    EXPECT_EQ(*parts.back().member("origin")->as<std::string>(), "space");
    EXPECT_EQ(*parts.front().member("origin")->as<std::string>(), "builtIn");
    const auto &problems = *text.member("problems")->as<json::Array>();
    ASSERT_EQ(problems.size(), 1u);
    EXPECT_EQ(*problems[0].member("file")->as<std::string>(), "macro.json");
}

// Search ignores case, spaces and hyphens and wants every word; the exact name comes first (R-LIB-002 C2, C3).
TEST(library_api, searches_every_shelf) {
    const Library library(hc_load_library(nullptr, nullptr));
    ASSERT_TRUE(library);
    EXPECT_EQ(found(library.get(), "608", "[\"hardware\"]"), "[\"ball-bearing-608\"]");
    EXPECT_EQ(found(library.get(), "Ball bearing 608", "[]"), "[\"ball-bearing-608\"]");
    EXPECT_EQ(found(library.get(), "nema 99", "[]"), "[]");
    const auto nuts = parsed(found(library.get(), "NUT m3", "[\"hardware\"]").c_str());
    ASSERT_TRUE(nuts.as<json::Array>());
    ASSERT_FALSE(nuts.as<json::Array>()->empty());
    const auto all = parsed(found(library.get(), "", "[]").c_str());
    EXPECT_EQ(all.as<json::Array>()->size(), library::builtin_library().parts.size());
    const char *ids = nullptr;
    EXPECT_EQ(hc_search_library(library.get(), "x", "not json", &ids), HC_BAD_ARGUMENT);
    EXPECT_EQ(ids, nullptr);
}

// The details of a size have its settings with their values; a part builds into triangles on any thread.
TEST(library_api, gives_details_and_meshes) {
    const Library library(hc_load_library(nullptr, nullptr));
    ASSERT_TRUE(library);
    const char *details = nullptr;
    ASSERT_EQ(hc_library_details(library.get(), "socket-head-cap-screw-metric", "M3 × 10", &details), HC_OK) << hc_last_error();
    const auto read = parsed(details);
    EXPECT_EQ(schema::check(read, *schema::definition("library_details")).value_or(""), "");
    bool length = false;
    for (const auto &setting : *read.member("settings")->as<json::Array>())
        if (*setting.member("name")->as<std::string>() == "length") {
            length = true;
            EXPECT_DOUBLE_EQ(*setting.member("value")->as<double>(), 10);
        }
    EXPECT_TRUE(length);
    EXPECT_EQ(hc_library_details(library.get(), "socket-head-cap-screw-metric", "M3 × 99", &details), HC_NOT_FOUND);
    EXPECT_EQ(hc_library_details(library.get(), "no-such-part", nullptr, &details), HC_NOT_FOUND);

    const hc_mesh *mesh = nullptr;
    ASSERT_EQ(hc_library_mesh(library.get(), "ball-bearing-608", "608", 0.05, 12, &mesh), HC_OK) << hc_last_error();
    ASSERT_NE(mesh, nullptr);
    EXPECT_GT(mesh->triangle_count, 0u);
    hc_free_mesh(mesh);
    EXPECT_EQ(hc_library_mesh(library.get(), "no-such-part", nullptr, 0.05, 12, &mesh), HC_NOT_FOUND);
    EXPECT_EQ(mesh, nullptr);
}

// The space library through the C interface (R-LIB-007, R-LIB-008): its state and requests in the text, kept to the schema; a
// request's part read for its picture; a change refused with its reason.
TEST(library_api, reads_the_space_state_and_changes_it) {
    Temporary space, cache;
    std::filesystem::create_directories(space.folder() / "library");
    const auto bin = changed(builtin("disc-magnet"), [](json::Value &file) {
        at(file, "id") = {std::string("shop-bin")};
        at(file, "name") = {std::string("Shop bin")};
    });
    const auto change = [&](const std::string &what) {
        return hc_change_space_library(json::write({json::Object{{"do", {what}}, {"space", {space.path("")}}, {"who", {std::string("ana")}},
                                                                 {"file", {bin}}, {"date", {std::string("2026-12-12")}}, {"id", {std::string("shop-bin")}}}})
                                           .c_str());
    };
    EXPECT_EQ(change("askForApproval"), HC_OK) << hc_last_error(); // off until the space turns it on (R-LIB-008 C6)
    EXPECT_EQ(change("send"), HC_OK) << hc_last_error();
    const auto reading = json::write({json::Object{{"space", {space.path("")}}, {"cache", {cache.path("copy.json")}}, {"who", {std::string("ana")}}}});
    const Library library(hc_read_library(reading.c_str()));
    ASSERT_TRUE(library) << hc_last_error();
    const auto text = parsed(hc_library_text(library.get()));
    EXPECT_EQ(schema::check(text, *schema::definition("library")).value_or(""), "");
    const auto *state = text.member("space");
    ASSERT_NE(state, nullptr);
    EXPECT_EQ(*state->member("state")->as<std::string>(), "reached");
    EXPECT_TRUE(*state->member("askForApproval")->as<bool>());
    const auto &requests = *state->member("requests")->as<json::Array>();
    ASSERT_EQ(requests.size(), 1u);
    EXPECT_EQ(*requests[0].member("name")->as<std::string>(), "Shop bin");
    EXPECT_EQ(*requests[0].member("fault")->as<std::string>(), "");
    const Library sent(hc_request_library(library.get()));
    ASSERT_TRUE(sent);
    EXPECT_EQ(parsed(hc_library_text(sent.get())).member("parts")->as<json::Array>()->size(), 1u);

    EXPECT_EQ(hc_change_space_library(R"({"do":"return","space":"x","id":"shop-bin","reason":" "})"), HC_BAD_COMMAND);
    EXPECT_EQ(hc_change_space_library(R"({"do":"fly"})"), HC_BAD_COMMAND);
    EXPECT_EQ(hc_read_library(R"({"space":3})"), nullptr);
}
