// The C interface as a shell sees it (R-FEAT-001 TC-4, R-APP-003).
#include "hackcad/hc_api.h"

#include "core/context.h"
#include "core/schema.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>
#include <set>
#include <stdexcept>
#include <string>

#include <gtest/gtest.h>

#include "commands.h"
#include "hc_contract.h"
#include "mesh_checks.h"

namespace {

// The mesh as the adapter would give it, read only through the pointers of the interface.
kernel::Mesh read(const hc_mesh &mesh) {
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

// A file in the folder for temporary files, as UTF-8.
std::string temporary(const std::string &name) {
    const auto path = (std::filesystem::temp_directory_path() / name).u8string();
    return {path.begin(), path.end()};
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

    const auto mesh = read(*fetched);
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
    const auto path = temporary("hackcad_contract.json");
    char events[4096] = "";
    const hc_mesh *mesh = nullptr;
    ASSERT_EQ(box_in_c(path.c_str(), events, sizeof events, &mesh), HC_OK) << hc_last_error();
    ASSERT_NE(mesh, nullptr);
    EXPECT_EQ(mesh->triangle_count, 12u);
    EXPECT_EQ(mesh->line_count, 12u);
    EXPECT_EQ(std::set<std::uint32_t>(mesh->triangle_faces, mesh->triangle_faces + 12).size(), 6u);
    EXPECT_EQ(std::set<std::uint32_t>(mesh->line_edges, mesh->line_edges + 12).size(), 12u);
    const auto facts = checks::look_at(read(*mesh));
    hc_free_mesh(mesh);
    EXPECT_NEAR(facts.volume, 8000, 0.001);
    EXPECT_LT(facts.worst_normal_length, 1e-6);
    const auto list = json::parse(events);
    ASSERT_TRUE(list);
    EXPECT_EQ(list->as<json::Array>()->size(), 3u);
    EXPECT_FALSE(schema::check(*list, *schema::definition("events")));

    hc_context *context = hc_create();
    poll(context);
    ASSERT_EQ(hc_open(context, path.c_str()), HC_OK) << hc_last_error();
    std::filesystem::remove(path);
    const auto opened = poll(context);
    ASSERT_EQ(opened.size(), 1u);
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
    EXPECT_EQ(hc_fetch_mesh(context, "extrude-1", 0.1, 15, &mesh), HC_NOT_FOUND);
    EXPECT_EQ(hc_redo(context, &revision), HC_OK);
    EXPECT_EQ(revision, 4u);
    EXPECT_EQ(hc_fetch_mesh(context, "extrude-1", 0.1, 15, &mesh), HC_OK);
    hc_free_mesh(mesh);
    EXPECT_EQ(hc_redo(context, &revision), HC_NOTHING_TO_DO);
    EXPECT_NE(std::string(hc_last_error()).find("nothing to redo"), std::string::npos);
    EXPECT_EQ(revision, 4u);
    hc_destroy(context);
}

// R-APP-003 TC-3
TEST(hc_api, a_closed_document_and_a_command_that_throws_give_errors) {
    hc_context *closed = hc_create(), *open = with_part();
    ASSERT_EQ(hc_close(closed), HC_OK);
    const auto path = temporary("hackcad_closed.json");
    const hc_mesh *mesh = nullptr;
    const char *events = "";

    core::Registry commands = core::builtin_commands();
    const json::Value any{json::Object{}};
    commands["fail"] = {
        &any, [](const core::Model &, const json::Value &) -> std::variant<core::Applied, core::Refusal> {
            throw std::runtime_error("The kernel gave up.");
        }};
    open->document.emplace(*open->document->snapshot(), commands);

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
        {hc_save(open, temporary("hackcad_no_such_folder/a").c_str()), HC_BAD_FILE},
        {hc_open(open, temporary("hackcad_no_such_file").c_str()), HC_BAD_FILE},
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
    const hc_mesh *mesh = nullptr;
    ASSERT_EQ(hc_fetch_mesh(context, "extrude-2", 0.1, 15, &mesh), HC_OK);
    EXPECT_NEAR(checks::look_at(read(*mesh)).volume, 6, 1e-6);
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
