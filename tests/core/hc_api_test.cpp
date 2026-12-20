// The C interface as a shell sees it (R-FEAT-001 TC-4, R-APP-003).
#include "hackcad/hc_api.h"

#include "core/context.h"
#include "core/schema.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>

#include <gtest/gtest.h>

#include "commands.h"
#include "hc_contract.h"
#include "mesh_checks.h"
#include "temporary.h"

namespace {

// The mesh as the adapter would give it, read only through the pointers of the interface.
kernel::Mesh mesh_of(const hc_mesh &mesh) {
    const auto at = [](const float *numbers, std::size_t i) {
        return kernel::Vec3{numbers[3 * i], numbers[3 * i + 1], numbers[3 * i + 2]};
    };
    kernel::Mesh result;
    for (std::size_t i = 0; i < mesh.point_count; ++i)
        result.points.push_back({at(mesh.positions, i), at(mesh.normals, i)});
    for (std::size_t i = 0; i < mesh.triangle_count; ++i)
        result.triangles.push_back({{mesh.triangles[3 * i], mesh.triangles[3 * i + 1], mesh.triangles[3 * i + 2]},
                                    mesh.triangle_faces[i]});
    for (std::size_t i = 0; i < mesh.line_count; ++i) {
        kernel::Polyline line{{}, mesh.line_edges[i]};
        for (auto p = mesh.line_starts[i]; p < mesh.line_starts[i + 1]; ++p)
            line.points.push_back(at(mesh.line_positions, p));
        result.edges.push_back(line);
    }
    return result;
}

// A context with one empty part, `part-1`.
hc_context *with_part() {
    hc_context *context = hc_create();
    EXPECT_EQ(hc_execute(context, commands::part("Box").c_str(), nullptr), HC_OK);
    return context;
}

std::string block() { return commands::extrude("part-1", 80, 40, 10); }

// Takes over the bodies of the document as it is now.
void wait(hc_context *context) { EXPECT_EQ(hc_wait_rebuild(context, 60000), HC_OK) << hc_last_error(); }

// The types of events, in their order, with the steps of rebuilds left out.
std::vector<std::string> types(const json::Array &events) {
    std::vector<std::string> result;
    for (const auto &event : events)
        if (const auto type = *event.member("type")->as<std::string>(); type != "rebuild_step")
            result.push_back(type);
    return result;
}

// The events since the last call.
json::Array poll(hc_context *context) {
    const char *text = nullptr;
    EXPECT_EQ(hc_poll_events(context, &text), HC_OK) << hc_last_error();
    const auto events = json::parse(text ? text : "");
    EXPECT_TRUE(events && events->as<json::Array>());
    return events ? *events->as<json::Array>() : json::Array{};
}

} // namespace

TEST(hc_api, gives_the_app_name) { EXPECT_STREQ(hc_app_name(), "HackCAD"); }

TEST(hc_api, a_box_from_plain_c) {
    hc_context *context = nullptr;
    const hc_mesh *fetched = nullptr;
    ASSERT_EQ(extrude_in_c(&context, &fetched), HC_OK) << hc_last_error();
    ASSERT_NE(fetched, nullptr);
    EXPECT_EQ(fetched->triangle_count, 12u);
    EXPECT_EQ(fetched->line_count, 12u);
    hc_destroy(context); // the mesh outlives it

    const auto mesh = mesh_of(*fetched);
    hc_free_mesh(fetched);
    const auto facts = checks::look_at(mesh);
    EXPECT_NEAR(facts.volume, 32000, 0.001);
    EXPECT_NEAR(facts.surface, 8800, 0.001);
    EXPECT_TRUE(facts.closed);
    EXPECT_LT(facts.worst_normal_length, 1e-6);
    EXPECT_NEAR(facts.least_agreement, 1, 1e-6);

    kernel::Vec3 high;
    std::set<std::uint32_t> faces, edges;
    for (const auto &point : mesh.points) {
        EXPECT_GE(std::min({point.position.x, point.position.y, point.position.z}), 0);
        high = {std::max(high.x, point.position.x), std::max(high.y, point.position.y),
                std::max(high.z, point.position.z)};
    }
    EXPECT_EQ(high.x, 80);
    EXPECT_EQ(high.y, 40);
    EXPECT_EQ(high.z, 10);
    for (const auto &triangle : mesh.triangles)
        faces.insert(triangle.face);
    for (const auto &line : mesh.edges)
        edges.insert(line.edge);
    EXPECT_EQ(faces, (std::set<std::uint32_t>{1, 2, 3, 4, 5, 6}));
    EXPECT_EQ(edges.size(), 12u);
}

// R-APP-003 TC-1
TEST(hc_api, the_life_of_a_document_from_plain_c) {
    Temporary folder;
    const auto path = folder.path("contract.hackcad");
    char events[4096] = "";
    const hc_mesh *mesh = nullptr;
    ASSERT_EQ(box_in_c(path.c_str(), events, sizeof events, &mesh), HC_OK) << hc_last_error();
    ASSERT_NE(mesh, nullptr);
    EXPECT_EQ(mesh->triangle_count, 12u);
    EXPECT_EQ(mesh->line_count, 12u);
    EXPECT_EQ(std::set<std::uint32_t>(mesh->triangle_faces, mesh->triangle_faces + 12).size(), 6u);
    EXPECT_EQ(std::set<std::uint32_t>(mesh->line_edges, mesh->line_edges + 12).size(), 12u);
    const auto facts = checks::look_at(mesh_of(*mesh));
    hc_free_mesh(mesh);
    EXPECT_NEAR(facts.volume, 8000, 0.001);
    EXPECT_LT(facts.worst_normal_length, 1e-6);
    const auto list = json::parse(events);
    ASSERT_TRUE(list);
    EXPECT_EQ(types(*list->as<json::Array>()), (std::vector<std::string>{"document_changed", "document_changed", "document_changed", "rebuild_started", "rebuild_ended"}));
    EXPECT_FALSE(schema::check(*list, *schema::definition("events")));

    hc_context *context = hc_create();
    poll(context);
    ASSERT_EQ(hc_open(context, path.c_str()), HC_OK) << hc_last_error();
    wait(context);
    const auto opened = poll(context);
    ASSERT_EQ(types(opened), (std::vector<std::string>{"document_changed", "rebuild_started", "rebuild_ended"}));
    EXPECT_EQ(*opened[0].member("cause")->as<std::string>(), "opened");
    EXPECT_EQ(opened[0].member("added")->as<json::Array>()->size(), 2u);
    EXPECT_TRUE(poll(context).empty());
    EXPECT_EQ(hc_fetch_mesh(context, "extrude-1", 0.1, 15, &mesh), HC_OK);
    hc_free_mesh(mesh);
    EXPECT_EQ(hc_undo(context, nullptr), HC_NOTHING_TO_DO);
    hc_destroy(context);
}

TEST(hc_api, undo_and_redo) {
    hc_context *context = with_part();
    std::uint64_t revision = 0;
    const hc_mesh *mesh = nullptr;
    ASSERT_EQ(hc_execute(context, block().c_str(), nullptr), HC_OK);
    EXPECT_EQ(hc_undo(context, &revision), HC_OK);
    EXPECT_EQ(revision, 3u);
    wait(context);
    EXPECT_EQ(hc_fetch_mesh(context, "extrude-1", 0.1, 15, &mesh), HC_NOT_FOUND);
    EXPECT_EQ(hc_redo(context, &revision), HC_OK);
    EXPECT_EQ(revision, 4u);
    wait(context);
    EXPECT_EQ(hc_fetch_mesh(context, "extrude-1", 0.1, 15, &mesh), HC_OK);
    hc_free_mesh(mesh);
    EXPECT_EQ(hc_redo(context, &revision), HC_NOTHING_TO_DO);
    EXPECT_NE(std::string(hc_last_error()).find("nothing to redo"), std::string::npos);
    EXPECT_EQ(revision, 4u);
    hc_destroy(context);
}

// R-HIST-016 C3: the moves of a drag change the document at once, and the model is rebuilt only when that is asked for.
TEST(hc_api, a_rebuild_that_waits) {
    hc_context *context = with_part();
    wait(context);
    poll(context);
    const hc_mesh *mesh = nullptr;
    ASSERT_EQ(hc_execute_later(context, block().c_str(), nullptr), HC_OK) << hc_last_error();
    ASSERT_TRUE(context->worker.wait(std::chrono::seconds(60)));
    EXPECT_EQ(types(poll(context)), std::vector<std::string>{"document_changed"}); // nothing was rebuilt
    EXPECT_EQ(hc_fetch_mesh(context, "extrude-1", 0.1, 15, &mesh), HC_NO_SHAPE); // in the document, not built yet
    ASSERT_EQ(hc_request_rebuild(context), HC_OK) << hc_last_error();
    wait(context);
    EXPECT_EQ(types(poll(context)), (std::vector<std::string>{"rebuild_started", "rebuild_ended"}));
    ASSERT_EQ(hc_fetch_mesh(context, "extrude-1", 0.1, 15, &mesh), HC_OK);
    hc_free_mesh(mesh);
    EXPECT_EQ(hc_request_rebuild(context), HC_OK); // none waits: nothing happens
    ASSERT_TRUE(context->worker.wait(std::chrono::seconds(60)));
    EXPECT_TRUE(poll(context).empty());

    // Waiting for the bodies, and an ordinary command, rebuild what waits.
    ASSERT_EQ(hc_execute_later(context, commands::extrude("part-1", 10, 10, 5).c_str(), nullptr), HC_OK) << hc_last_error();
    wait(context);
    EXPECT_EQ(hc_fetch_mesh(context, "extrude-2", 0.1, 15, &mesh), HC_OK);
    hc_free_mesh(mesh);
    ASSERT_EQ(hc_execute_later(context, commands::extrude("part-1", 10, 10, 6).c_str(), nullptr), HC_OK);
    ASSERT_EQ(hc_undo(context, nullptr), HC_OK);
    wait(context);
    EXPECT_EQ(hc_fetch_mesh(context, "extrude-3", 0.1, 15, &mesh), HC_NOT_FOUND);
    EXPECT_EQ(hc_request_rebuild(nullptr), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_execute_later(context, nullptr, nullptr), HC_BAD_ARGUMENT);
    hc_destroy(context);
}

// R-APP-003 TC-3
TEST(hc_api, a_closed_document_and_a_command_that_throws_give_errors) {
    hc_context *closed = hc_create(), *open = with_part();
    ASSERT_EQ(hc_close(closed), HC_OK);
    Temporary folder;
    const auto path = folder.path("closed.hackcad");
    const hc_mesh *mesh = nullptr;
    const char *events = "";

    core::Registry commands = core::builtin_commands();
    const json::Value any{json::Object{}};
    commands["fail"] = {
        &any, [](const core::Model &, const json::Value &) -> std::variant<core::Applied, core::Refusal> {
            throw std::runtime_error("The kernel gave up.");
        }};
    open->session = std::make_unique<core::Session>(core::Project{*open->session->document().snapshot(), {}}, "",
                                                    core::Recovery(), commands);

    const hc_status statuses[][2] = {
        {hc_execute(nullptr, block().c_str(), nullptr), HC_BAD_ARGUMENT},
        {hc_execute(closed, block().c_str(), nullptr), HC_NO_DOCUMENT},
        {hc_execute(open, nullptr, nullptr), HC_BAD_ARGUMENT},
        {hc_execute(open, R"({"type":)", nullptr), HC_BAD_COMMAND},
        {hc_execute(open, commands::make("fail", "{}").c_str(), nullptr), HC_INTERNAL},
        {hc_undo(closed, nullptr), HC_NO_DOCUMENT},
        {hc_redo(nullptr, nullptr), HC_BAD_ARGUMENT},
        {hc_save(closed, path.c_str()), HC_NO_DOCUMENT},
        {hc_save(open, nullptr), HC_BAD_ARGUMENT},
        {hc_save(open, folder.path("no_such_folder/a").c_str()), HC_BAD_FILE},
        {hc_open(open, folder.path("no_such_file").c_str()), HC_BAD_FILE},
        {hc_open(nullptr, path.c_str()), HC_BAD_ARGUMENT},
        {hc_close(closed), HC_NO_DOCUMENT},
        {hc_close(nullptr), HC_BAD_ARGUMENT},
        {hc_new(nullptr), HC_BAD_ARGUMENT},
        {hc_fetch_mesh(closed, "extrude-1", 0.1, 15, &mesh), HC_NO_DOCUMENT},
        {hc_poll_events(closed, &events), HC_NO_DOCUMENT},
        {hc_poll_events(open, nullptr), HC_BAD_ARGUMENT},
        {hc_poll_events(nullptr, &events), HC_BAD_ARGUMENT},
    };
    for (std::size_t i = 0; i < std::size(statuses); ++i)
        EXPECT_EQ(statuses[i][0], statuses[i][1]) << "call " << i;
    EXPECT_EQ(events, nullptr);

    EXPECT_EQ(hc_execute(open, commands::make("fail", "{}").c_str(), nullptr), HC_INTERNAL);
    EXPECT_STREQ(hc_last_error(), "The kernel gave up.");
    EXPECT_EQ(hc_execute(open, block().c_str(), nullptr), HC_OK) << hc_last_error();
    EXPECT_EQ(hc_new(closed), HC_OK);
    EXPECT_EQ(hc_execute(closed, commands::part("Box").c_str(), nullptr), HC_OK);
    hc_destroy(open);
    hc_destroy(closed);
}

TEST(hc_api, every_extrude_is_a_body_of_its_own) {
    hc_context *context = with_part();
    std::uint64_t revision = 0;
    EXPECT_EQ(hc_execute(context, block().c_str(), nullptr), HC_OK);
    EXPECT_EQ(hc_execute(context, commands::extrude("part-1", 1, 2, 3).c_str(), &revision), HC_OK);
    EXPECT_EQ(revision, 3u);
    wait(context);
    const hc_mesh *mesh = nullptr;
    ASSERT_EQ(hc_fetch_mesh(context, "extrude-2", 0.1, 15, &mesh), HC_OK);
    EXPECT_NEAR(checks::look_at(mesh_of(*mesh)).volume, 6, 1e-6);
    hc_free_mesh(mesh);
    hc_destroy(context);
}

TEST(hc_api, a_faulty_command_names_the_field_and_changes_nothing) {
    const struct {
        std::string text;
        const char *named;
    } cases[] = {
        {"not json", "JSON"},
        {R"({"type":)", "JSON"},
        {"[]", "object"},
        {R"({"id":"c1","type":"add_extrude","args":{}})", "schema"},
        {R"({"schema":999,"id":"c1","type":"add_extrude","args":{}})", "schema"},
        {R"({"schema":1,"type":"add_extrude","args":{}})", "id"},
        {R"({"schema":1,"id":"","type":"add_extrude","args":{}})", "id"},
        {R"({"schema":1,"id":"c1","args":{}})", "type"},
        {commands::make("does_not_exist", "{}"), "type"},
        {commands::make("add_extrude", "3"), "args"},
        {commands::make("add_extrude", R"({"part":"part-1","depth":40,"distance":10})"), "width"},
        {commands::make("add_extrude", R"({"part":"part-1","width":80,"depth":-40,"distance":10})"), "depth"},
        {commands::make("add_extrude", R"({"part":"part-1","width":80,"depth":40,"distance":"abc"})"), "distance"},
        {commands::make("add_extrude", R"({"part":"part-1","width":80,"depth":40,"distance":0.001})"), "distance"},
        {commands::make("add_extrude", R"({"part":"part-1","width":80,"depth":40,"distance":1e30})"), "distance"},
        {commands::make("add_extrude", R"({"part":"part-1","width":80,"depth":40,"distance":10,"hight":5})"), "hight"},
    };
    hc_context *context = with_part();
    std::uint64_t revision = 7;
    for (const auto &c : cases) {
        EXPECT_EQ(hc_execute(context, c.text.c_str(), &revision), HC_BAD_COMMAND) << c.text;
        EXPECT_NE(std::string(hc_last_error()).find(c.named), std::string::npos) << c.text << ": " << hc_last_error();
    }
    EXPECT_EQ(revision, 7u);
    EXPECT_EQ(hc_execute(context, block().c_str(), &revision), HC_OK);
    EXPECT_EQ(revision, 2u);
    hc_destroy(context);
}

TEST(hc_api, misuse_gives_errors) {
    hc_context *context = with_part();
    ASSERT_EQ(hc_execute(context, block().c_str(), nullptr), HC_OK);
    wait(context);
    const hc_mesh untouched{};
    const hc_mesh *mesh = &untouched;
    EXPECT_EQ(hc_execute(nullptr, block().c_str(), nullptr), HC_BAD_ARGUMENT);
    EXPECT_STRNE(hc_last_error(), "");
    EXPECT_EQ(hc_execute(context, nullptr, nullptr), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_fetch_mesh(context, "extrude-1", 0.1, 15, nullptr), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_fetch_mesh(nullptr, "extrude-1", 0.1, 15, &mesh), HC_BAD_ARGUMENT);
    EXPECT_EQ(mesh, nullptr);
    EXPECT_EQ(hc_fetch_mesh(context, nullptr, 0.1, 15, &mesh), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_fetch_mesh(context, "extrude-1", 0, 15, &mesh), HC_BAD_ARGUMENT);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_EQ(hc_fetch_mesh(context, "extrude-1", 0.1, nan, &mesh), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_fetch_mesh(context, "extrude-2", 0.1, 15, &mesh), HC_NOT_FOUND);
    EXPECT_NE(std::string(hc_last_error()).find("extrude-2"), std::string::npos);
    EXPECT_EQ(mesh, nullptr);
    hc_destroy(nullptr);
    hc_free_mesh(nullptr);
    hc_destroy(context);
}

// Recovery through the interface (R-APP-007, R-APP-008), and files from a newer HackCAD (R-APP-006 C4)
TEST(hc_api, a_project_that_was_left_behind) {
    Temporary folder;
    const auto path = folder.path("bracket.hackcad"), recovery = folder.path("recovery");
    std::int64_t now = 1'800'000'000'000;
    const auto clock = [](void *user) { return *static_cast<std::int64_t *>(user); };
    const auto list = [&](hc_context *context) {
        const char *text = nullptr;
        EXPECT_EQ(hc_list_recoverable(context, &text), HC_OK) << hc_last_error();
        const auto projects = json::parse(text ? text : "").value();
        EXPECT_EQ(schema::check(projects, *schema::definition("recoverable")).value_or(""), "");
        return *projects.as<json::Array>();
    };
    hc_context *context = hc_create();
    EXPECT_TRUE(list(context).empty()) << "without a folder";
    ASSERT_EQ(hc_use_recovery(context, recovery.c_str(), clock, &now), HC_OK);
    hc_save_state state;
    ASSERT_EQ(hc_get_save_state(context, &state), HC_OK);
    EXPECT_FALSE(state.unsaved);
    EXPECT_EQ(state.path, nullptr);
    EXPECT_EQ(state.copy_time, 0);
    ASSERT_EQ(hc_execute(context, commands::part("Box").c_str(), nullptr), HC_OK);
    EXPECT_EQ(hc_use_recovery(context, recovery.c_str(), clock, &now), HC_BAD_ARGUMENT);
    ASSERT_EQ(hc_save(context, path.c_str()), HC_OK) << hc_last_error();

    // The lock is let go, but the data stays, as if the program had ended.
    const auto left_behind = [&] {
        EXPECT_EQ(hc_execute(context, commands::part("New").c_str(), nullptr), HC_OK);
        EXPECT_EQ(hc_get_save_state(context, &state), HC_OK);
        EXPECT_TRUE(state.unsaved);
        EXPECT_EQ(state.path, path);
        EXPECT_TRUE(list(context).empty());
        const auto place = (*std::filesystem::directory_iterator(disk::native(recovery))).path();
        const auto journal = bytes_of(disk::utf8(place / "journal.jsonl"));
        EXPECT_EQ(hc_open(context, path.c_str()), HC_OK);
        std::filesystem::create_directories(place);
        put(disk::utf8(place / "lock"), "");
        put(disk::utf8(place / "journal.jsonl"), journal);
    };
    left_behind();
    auto projects = list(context);
    ASSERT_EQ(projects.size(), 1u);
    EXPECT_EQ(*projects[0].member("name")->as<std::string>(), "bracket");
    EXPECT_EQ(*projects[0].member("path")->as<std::string>(), path);
    EXPECT_EQ(*projects[0].member("lastChange")->as<double>(), static_cast<double>(now));
    auto id = *projects[0].member("id")->as<std::string>();
    hc_restored restored;
    now += 60000;
    ASSERT_EQ(hc_restore(context, id.c_str(), &restored), HC_OK) << hc_last_error();
    EXPECT_EQ(restored.left_out, 0u);
    EXPECT_EQ(restored.last_change, now - 60000);
    EXPECT_EQ(hc_restore(context, id.c_str(), nullptr), HC_BAD_FILE) << "it is open";
    const auto events = poll(context);
    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(schema::check(events[0], *schema::definition("event")).value_or(""), "");
    EXPECT_EQ(*events[0].member("undo")->member("name")->as<std::string>(), "New");
    now += 60000;
    EXPECT_EQ(hc_tick(context), HC_OK);
    for (int i = 0; i < 200 && !state.copy_time; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        EXPECT_EQ(hc_tick(context), HC_OK);
        EXPECT_EQ(hc_get_save_state(context, &state), HC_OK);
    }
    EXPECT_EQ(state.copy_time, now);
    EXPECT_EQ(state.problem, nullptr);
    ASSERT_EQ(hc_undo(context, nullptr), HC_OK);
    ASSERT_EQ(hc_save(context, path.c_str()), HC_OK);

    left_behind();
    projects = list(context);
    ASSERT_EQ(projects.size(), 1u);
    id = *projects[0].member("id")->as<std::string>();
    EXPECT_EQ(hc_discard_recovery(context, id.c_str()), HC_OK);
    EXPECT_EQ(hc_discard_recovery(context, id.c_str()), HC_NOT_FOUND);
    EXPECT_TRUE(list(context).empty());
    hc_destroy(context);
    EXPECT_TRUE(std::filesystem::is_empty(disk::native(recovery)));
}

// Project types, and lengths in the units of a project (R-TYPE-002, R-APP-009, R-APP-010)
TEST(hc_api, project_types_and_units) {
    Temporary folder;
    std::filesystem::create_directories(folder.folder() / "profiles");
    put(folder.path("profiles/jewelry.json"), R"({"id":"jewelry","basedOn":"machining"})");
    const auto path = folder.path("ring.hackcad");
    hc_profiles *profiles = hc_load_profiles(disk::utf8(folder.folder()).c_str());
    ASSERT_NE(profiles, nullptr);
    const auto text = json::parse(hc_profiles_text(profiles)).value();
    EXPECT_EQ(schema::check(text, *schema::definition("profiles")).value_or(""), "");
    EXPECT_EQ(text.member("types")->as<json::Array>()->size(), 5u);

    hc_context *context = hc_create();
    EXPECT_EQ(hc_new_of_type(context, nullptr, "jewelry", nullptr), HC_NOT_FOUND);
    EXPECT_NE(std::string(hc_last_error()).find("`jewelry`"), std::string::npos);
    EXPECT_EQ(hc_new_of_type(context, profiles, "jewelry", "yd"), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_new_of_type(context, nullptr, "woodworking", nullptr), HC_OK);
    hc_project project;
    ASSERT_EQ(hc_get_project(context, nullptr, &project), HC_OK);
    EXPECT_STREQ(project.units, "in_fractions");
    EXPECT_STREQ(project.precision, "1/32");
    ASSERT_EQ(hc_new_of_type(context, profiles, "jewelry", "mm"), HC_OK) << hc_last_error();
    ASSERT_EQ(hc_save(context, path.c_str()), HC_OK);
    ASSERT_EQ(hc_open(context, path.c_str()), HC_OK);
    ASSERT_EQ(hc_get_project(context, nullptr, &project), HC_OK);
    EXPECT_STREQ(project.type, "jewelry");
    EXPECT_STREQ(project.used_type, "machining");
    EXPECT_STREQ(project.units, "mm");
    EXPECT_STREQ(project.precision, "0.001") << "as in machining";
    ASSERT_EQ(hc_get_project(context, profiles, &project), HC_OK);
    EXPECT_STREQ(project.used_type, "jewelry");
    hc_free_profiles(profiles);

    hc_length shown;
    ASSERT_EQ(hc_show_length(context, 25, &shown), HC_OK);
    EXPECT_STREQ(shown.text, "25");
    EXPECT_FALSE(shown.rounded);
    ASSERT_EQ(hc_execute(context, commands::make("set_units", R"({"units":"in_fractions"})").c_str(), nullptr), HC_OK);
    ASSERT_EQ(hc_show_length(context, 25, &shown), HC_OK);
    EXPECT_STREQ(shown.text, "31/32");
    EXPECT_STREQ(shown.other, "25 mm");
    EXPECT_TRUE(shown.rounded);
    double length = 10;
    EXPECT_EQ(hc_read_length(context, "12 furlongs", &length), HC_BAD_LENGTH);
    EXPECT_NE(std::string(hc_last_error()).find("furlongs"), std::string::npos);
    EXPECT_EQ(hc_read_length(context, "1 - 3/8", &length), HC_FORMULA);
    EXPECT_EQ(length, 10);
    EXPECT_EQ(hc_read_length(context, "1 3/8", &length), HC_OK);
    EXPECT_NEAR(length, 34.925, 1e-9);

    const double nan = std::numeric_limits<double>::quiet_NaN();
    for (const auto status : {hc_new_of_type(nullptr, nullptr, "print3d", nullptr), hc_new_of_type(context, nullptr, nullptr, nullptr),
                              hc_get_project(nullptr, nullptr, &project), hc_get_project(context, nullptr, nullptr),
                              hc_show_length(nullptr, 1, &shown), hc_show_length(context, 1, nullptr),
                              hc_show_length(context, nan, &shown), hc_read_length(nullptr, "1", &length),
                              hc_read_length(context, nullptr, &length), hc_read_length(context, "1", nullptr)})
        EXPECT_EQ(status, HC_BAD_ARGUMENT);
    ASSERT_EQ(hc_close(context), HC_OK);
    EXPECT_EQ(hc_get_project(context, nullptr, &project), HC_NO_DOCUMENT);
    EXPECT_EQ(hc_show_length(context, 1, &shown), HC_NO_DOCUMENT);
    EXPECT_EQ(hc_read_length(context, "1", &length), HC_NO_DOCUMENT);
    EXPECT_EQ(hc_new_of_type(context, nullptr, "print3d", nullptr), HC_OK) << "as hc_new()";
    hc_destroy(context);
    profiles = hc_load_profiles(nullptr);
    EXPECT_NE(hc_profiles_text(profiles)[0], 0);
    hc_free_profiles(profiles);
    hc_free_profiles(nullptr);
    EXPECT_STREQ(hc_profiles_text(nullptr), "");
}

TEST(hc_api, a_file_from_a_newer_hackcad) {
    Temporary folder;
    const auto path = folder.path("new.hackcad");
    core::Extras extras;
    extras.manifest = {{"formatVersion", {99.0}}, {"appVersion", {"9.9"}}};
    extras.entries = {zip::pack("manifest.json", ""), zip::pack("document.json", "")};
    put(path, core::pack({}, &extras));
    hc_context *context = with_part();
    EXPECT_EQ(hc_open(context, path.c_str()), HC_NEWER_FILE);
    EXPECT_STREQ(hc_newer_app_version(), "9.9");
    EXPECT_EQ(hc_execute(context, block().c_str(), nullptr), HC_OK) << "the open document stays";
    EXPECT_EQ(hc_open_newer(context, path.c_str()), HC_OK) << hc_last_error();
    EXPECT_EQ(hc_undo(context, nullptr), HC_NOTHING_TO_DO);
    ASSERT_EQ(hc_close(context), HC_OK);
    hc_save_state state;
    const char *text = "";
    EXPECT_EQ(hc_get_save_state(context, &state), HC_NO_DOCUMENT);
    EXPECT_EQ(hc_tick(context), HC_OK);
    for (const auto status : {hc_get_save_state(context, nullptr), hc_get_save_state(nullptr, &state), hc_tick(nullptr),
                              hc_use_recovery(nullptr, "", nullptr, nullptr), hc_use_recovery(context, nullptr, nullptr, nullptr),
                              hc_list_recoverable(nullptr, &text), hc_list_recoverable(context, nullptr),
                              hc_restore(nullptr, "a", nullptr), hc_restore(context, nullptr, nullptr),
                              hc_discard_recovery(nullptr, "a"), hc_discard_recovery(context, nullptr),
                              hc_open_newer(context, nullptr)})
        EXPECT_EQ(status, HC_BAD_ARGUMENT);
    EXPECT_EQ(text, nullptr);
    hc_destroy(context);
}

// R-TYPE-003 TC-2: the name, units and tool sets that were chosen; they come back from a file and after a crash.
TEST(hc_api, a_new_project_with_a_name_and_tool_sets) {
    Temporary folder;
    const auto outline = [](hc_context *context) {
        const char *text = nullptr;
        EXPECT_EQ(hc_get_outline(context, &text), HC_OK) << hc_last_error();
        const auto result = json::parse(text ? text : "");
        EXPECT_FALSE(schema::check(*result, *schema::definition("outline")));
        return std::string(text);
    };
    const char *sets[] = {"motion", "electronics", "motion"};
    hc_start start{"print3d", "in_decimals", "flying-toaster", sets, 3};
    hc_context *context = hc_create();
    ASSERT_EQ(hc_use_recovery(context, folder.path("recovery").c_str(), nullptr, nullptr), HC_OK);
    ASSERT_EQ(hc_new_project(context, nullptr, &start), HC_OK) << hc_last_error();
    const std::string empty = R"({"name":"flying-toaster","parts":[],"toolSets":["motion","electronics"]})";
    EXPECT_EQ(outline(context), empty);
    hc_project project;
    ASSERT_EQ(hc_get_project(context, nullptr, &project), HC_OK);
    EXPECT_STREQ(project.type, "print3d");
    EXPECT_STREQ(project.units, "in_decimals");
    hc_save_state state;
    ASSERT_EQ(hc_get_save_state(context, &state), HC_OK);
    EXPECT_FALSE(state.unsaved) << "there is nothing to lose yet";

    const char *of_the_type[] = {"print3d"}, *unknown[] = {"looms"};
    for (const auto *list : {of_the_type, unknown}) {
        start.tool_sets = list;
        start.tool_set_count = 1;
        EXPECT_EQ(hc_new_project(context, nullptr, &start), HC_NOT_FOUND);
    }
    EXPECT_EQ(outline(context), empty) << "the open project stays";

    // Another HackCAD finds what this one leaves behind.
    ASSERT_EQ(hc_execute(context, commands::part("Wing").c_str(), nullptr), HC_OK);
    ASSERT_EQ(hc_execute(context, block().c_str(), nullptr), HC_OK);
    const std::string changed = R"({"name":"flying-toaster","parts":[{"features":[{"id":"extrude-1","name":"Extrude 1",)"
                                R"("type":"extrude"}],"id":"part-1","name":"Wing"}],"toolSets":["motion","electronics"]})";
    EXPECT_EQ(outline(context), changed);
    const auto left = folder.path("left");
    for (const auto &file : std::filesystem::recursive_directory_iterator(folder.path("recovery"))) {
        const auto copy = disk::native(left) / std::filesystem::relative(file, folder.path("recovery"));
        if (file.is_directory())
            std::filesystem::create_directories(copy);
        else if (file.path().filename() == "lock") // which Windows lets nobody read
            std::ofstream(copy).close();
        else
            std::filesystem::copy(file, copy);
    }
    hc_context *second = hc_create();
    ASSERT_EQ(hc_use_recovery(second, left.c_str(), nullptr, nullptr), HC_OK);
    const char *found = nullptr;
    ASSERT_EQ(hc_list_recoverable(second, &found), HC_OK);
    const auto list = json::parse(found);
    const auto &first = list->as<json::Array>()->at(0);
    EXPECT_EQ(*first.member("name")->as<std::string>(), "flying-toaster");
    ASSERT_EQ(hc_restore(second, first.member("id")->as<std::string>()->c_str(), nullptr), HC_OK) << hc_last_error();
    EXPECT_EQ(outline(second), changed);

    // A file names the project.
    ASSERT_EQ(hc_save(second, folder.path("toaster 2.hackcad").c_str()), HC_OK) << hc_last_error();
    ASSERT_EQ(hc_open(context, folder.path("toaster 2.hackcad").c_str()), HC_OK) << hc_last_error();
    auto saved = changed;
    EXPECT_EQ(outline(context), saved.replace(saved.find("flying-toaster"), 14, "toaster 2"));

    const char *text = "";
    ASSERT_EQ(hc_close(context), HC_OK);
    EXPECT_EQ(hc_get_outline(context, &text), HC_NO_DOCUMENT);
    EXPECT_EQ(text, nullptr);
    EXPECT_EQ(hc_get_outline(context, nullptr), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_new_project(context, nullptr, nullptr), HC_BAD_ARGUMENT);
    hc_destroy(context);
    hc_destroy(second);
}

// R-APP-011.C2: what the status bar says about faces and edges.
TEST(hc_api, measures_faces_and_edges) {
    hc_context *context = with_part();
    ASSERT_EQ(hc_execute(context, commands::extrude("part-1", 40, 40, 10).c_str(), nullptr), HC_OK);
    wait(context);
    double area = 0, length = 0;
    for (uint32_t i = 1; i <= 6; ++i) {
        hc_face face;
        ASSERT_EQ(hc_measure_face(context, "extrude-1", i, &face), HC_OK) << hc_last_error();
        EXPECT_TRUE(face.flat);
        EXPECT_TRUE(std::abs(face.area - 1600) < 1e-6 || std::abs(face.area - 400) < 1e-6) << face.area;
        area += face.area;
    }
    EXPECT_NEAR(area, 4800, 1e-6);
    for (uint32_t i = 1; i <= 12; ++i) {
        double edge = 0;
        ASSERT_EQ(hc_measure_edge(context, "extrude-1", i, &edge), HC_OK) << hc_last_error();
        length += edge;
    }
    EXPECT_NEAR(length, 8 * 40 + 4 * 10, 1e-6);

    hc_face face;
    for (const uint32_t none : {0u, 7u, 4000000000u})
        EXPECT_EQ(hc_measure_face(context, "extrude-1", none, &face), HC_NOT_FOUND);
    EXPECT_EQ(hc_measure_edge(context, "extrude-1", 13, &length), HC_NOT_FOUND);
    EXPECT_EQ(hc_measure_edge(context, "extrude-9", 1, &length), HC_NOT_FOUND);
    EXPECT_EQ(hc_measure_face(context, "extrude-1", 1, nullptr), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_measure_edge(context, nullptr, 1, &length), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_measure_edge(context, "extrude-1", 1, nullptr), HC_BAD_ARGUMENT);

    const auto shown = [&](double square_millimetres) {
        const char *text = nullptr;
        EXPECT_EQ(hc_show_area(context, square_millimetres, &text), HC_OK);
        return std::string(text);
    };
    EXPECT_EQ(shown(1600), "1,600 mm\xC2\xB2");
    EXPECT_EQ(shown(999.996), "1,000 mm\xC2\xB2");
    EXPECT_EQ(shown(1234567.891), "1,234,567.89 mm\xC2\xB2");
    EXPECT_EQ(shown(0.5), "0.5 mm\xC2\xB2");
    ASSERT_EQ(hc_execute(context, commands::make("set_units", R"({"units":"in_fractions"})").c_str(), nullptr), HC_OK);
    EXPECT_EQ(shown(1600), "2.48 in\xC2\xB2");
    const char *text = nullptr;
    EXPECT_EQ(hc_show_area(context, std::numeric_limits<double>::infinity(), &text), HC_BAD_ARGUMENT);
    hc_destroy(context);
}
