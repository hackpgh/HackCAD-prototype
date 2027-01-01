// R-ELEC-020 C6 to C8: a project with a board from KiCad in a file, the path to KiCad's file, and what the views say of the board.
#include "core/electronics/linked_paths.h"
#include "core/files.h"
#include "core/kicad/linked_work.h"
#include "core/modules.h"
#include "core/session.h"
#include "core/temporary.h"
#include "hackcad/hc_api.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <memory>
#include <string>
#include <variant>

namespace {

using core::electronics::near_path;
using core::electronics::whole_path;
using linked_work::Arcade;
using linked_work::kicad;

using Import = std::unique_ptr<hc_import, decltype(&hc_free_import)>;

// A file as the app reads it; empty when it cannot be read.
std::string read_board(const std::string &path) {
    hc_import *read = nullptr;
    const auto status = hc_read_board(path.c_str(), "2026-12-31T14:32:05", nullptr, nullptr, &read);
    const Import owned(read, &hc_free_import);
    const char *text = nullptr;
    return status == HC_OK && hc_pack_import(read, &text) == HC_OK ? text : "";
}

json::Value view(const core::Session &session, const std::string &name, const std::string &args) {
    const auto wanted = *json::parse(args);
    EXPECT_EQ(schema::check(wanted, *schema::definition("query:" + name)).value_or(""), "");
    for (const auto &[known, read] : core::apart_views())
        if (known == name) {
            auto answer = read(*session.document().snapshot(), wanted, {});
            EXPECT_EQ(schema::check(answer, *schema::definition("view:" + name)).value_or(""), "") << json::write(answer);
            return answer;
        }
    throw std::runtime_error("no view " + name);
}

#ifndef _WIN32
TEST(LinkedFile, a_path_is_relative_when_both_files_share_a_folder) {
    EXPECT_EQ(near_path("/home/ada/case/board/a.kicad_pcb", "/home/ada/case/case.hackcad"), "board/a.kicad_pcb");
    EXPECT_EQ(near_path("/home/ada/boards/a.kicad_pcb", "/home/ada/case/case.hackcad"), "../boards/a.kicad_pcb");
    EXPECT_EQ(near_path("/media/stick/a.kicad_pcb", "/home/ada/case/case.hackcad"), "/media/stick/a.kicad_pcb");
    EXPECT_EQ(whole_path("../boards/a.kicad_pcb", "/home/ada/case/case.hackcad"), "/home/ada/boards/a.kicad_pcb");
    EXPECT_EQ(whole_path("/media/stick/a.kicad_pcb", "/home/ada/case/case.hackcad"), "/media/stick/a.kicad_pcb");
}
#endif

// TC-3 of R-ELEC-020.
TEST(LinkedFile, a_project_opens_without_the_file_of_kicad) {
    const Temporary folder;
    std::filesystem::create_directory(folder.path("one"));
    const auto board = folder.path("one/pocket-arcade.kicad_pcb"), project = folder.path("one/case.hackcad");
    put(board, kicad_board::pocket_arcade().text());
    const auto file = read_board(board);
    ASSERT_NE(file, "") << hc_last_error();
    Arcade arcade(file);
    EXPECT_EQ(arcade.link().path, board);
    ASSERT_EQ(arcade.save(project), std::nullopt);
    EXPECT_EQ(arcade.link().path, board); // the member goes on with the whole path

    const auto stored = core::open(project, {});
    const auto &kept = std::get<core::Project>(stored).model;
    EXPECT_EQ(kept.layouts.at(0)->board.link->path, "pocket-arcade.kicad_pcb");

    // The folder is moved and the file of KiCad deleted.
    std::filesystem::remove(board);
    std::filesystem::rename(folder.path("one"), folder.path("two"));
    auto opened = core::Session::open(folder.path("two/case.hackcad"), {}, {});
    ASSERT_TRUE(std::holds_alternative<std::unique_ptr<core::Session>>(opened));
    auto &session = *std::get<std::unique_ptr<core::Session>>(opened);
    const auto model = session.document().snapshot();
    EXPECT_EQ(model->layouts.at(0)->board.link->path, folder.path("two/pocket-arcade.kicad_pcb"));
    const auto before = view(arcade, "board", R"({"layout":"layout-1"})"), after = view(session, "board", R"({"layout":"layout-1"})");
    EXPECT_EQ(json::write(*before.member("parts")), json::write(*after.member("parts")));
    const auto refused = session.execute(commands::make("place_on_board", R"({"layout":"layout-1","part":"U1","x":4,"y":0})"));
    ASSERT_TRUE(std::holds_alternative<core::Refusal>(refused));
    EXPECT_TRUE(std::get<core::Refusal>(refused).reason.starts_with("linked_read_only"));
}

TEST(LinkedFile, a_file_that_is_cut_off_names_the_line) {
    const Temporary folder;
    const auto text = kicad_board::pocket_arcade().text(), path = folder.path("half.kicad_pcb");
    put(path, text.substr(0, text.size() / 2));
    EXPECT_EQ(read_board(path), "");
    EXPECT_NE(std::string(hc_last_error()).find("line "), std::string::npos) << hc_last_error();
    EXPECT_EQ(read_board(folder.path("missing.kicad_pcb")), "");
    EXPECT_EQ(read_board(folder.path("")), "");
}

TEST(LinkedFile, a_board_is_no_import) {
    const Temporary folder;
    const auto path = folder.path("a.kicad_pcb");
    put(path, kicad_board::pocket_arcade().text());
    hc_import *read = nullptr;
    EXPECT_EQ(hc_read_board(path.c_str(), nullptr, nullptr, nullptr, &read), HC_BAD_ARGUMENT);
    ASSERT_EQ(hc_read_board(path.c_str(), "", nullptr, nullptr, &read), HC_OK);
    const Import owned(read, &hc_free_import);
    const char *text = nullptr;
    const hc_mesh *mesh = nullptr;
    EXPECT_EQ(hc_report_import(read, &text), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_import_mesh(read, 1, &mesh), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_import_command(read, 0, 1, &text), HC_BAD_ARGUMENT);
    hc_import *stopped = nullptr;
    EXPECT_EQ(hc_read_board(path.c_str(), "", [](void *, double) { return 1; }, nullptr, &stopped), HC_STOPPED);
    EXPECT_EQ(stopped, nullptr);
}

TEST(LinkedFile, the_views_tell_what_the_panel_shows) {
    auto board = kicad_board::pocket_arcade();
    Arcade arcade(kicad(board));
    board.part("J1").x += 4;
    board.copper = 4;
    arcade.reload(kicad(board));
    const auto shown = view(arcade, "board", R"({"layout":"layout-1"})");
    const auto &link = *shown.member("link");
    EXPECT_EQ(*link.member("file")->as<std::string>(), "pocket-arcade.kicad_pcb");
    EXPECT_EQ(link.member("parts")->as<json::Array>()->size(), 12u);
    EXPECT_EQ(*link.member("layers")->as<double>(), 4);
    EXPECT_NE(link.member("no_copy")->as<std::string>()->find("4 copper layers"), std::string::npos) << json::write(*link.member("no_copy"));
    EXPECT_EQ(link.member("changes")->as<json::Array>()->size(), 1u);
    const auto all = view(arcade, "linked_boards", "{}");
    ASSERT_EQ(all.member("boards")->as<json::Array>()->size(), 1u);
    EXPECT_EQ(*all.member("boards")->as<json::Array>()->front().member("part")->as<std::string>(), "part-1");
    EXPECT_TRUE(view(arcade, "board_check", R"({"layout":"layout-1"})").member("errors")->as<json::Array>()->empty());
    for (const auto &answer : {view(arcade, "trace_preview", R"({"layout":"layout-1","points":[[0,0],[5,0]],"layer":"top"})"), view(arcade, "spot_preview", R"({"layout":"layout-1","part":"U1","x":0,"y":0})")})
        EXPECT_NE(json::write(answer).find("linked_read_only"), std::string::npos) << json::write(answer);
}

} // namespace
