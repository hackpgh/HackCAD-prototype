// The C interface as a shell sees it (R-FEAT-001 TC-4).
#include "hackcad/hc_api.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <string>

#include <gtest/gtest.h>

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

std::string command(const std::string &args, const std::string &type = "add_extrude") {
    return R"({"schema":1,"id":"c1","type":")" + type + R"(","args":)" + args + "}";
}

const char *const BLOCK = R"({"width":80,"depth":40,"distance":10})";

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

TEST(hc_api, every_extrude_is_a_body_of_its_own) {
    hc_context *context = hc_create();
    std::uint64_t revision = 0;
    EXPECT_EQ(hc_execute(context, command(BLOCK).c_str(), nullptr), HC_OK);
    EXPECT_EQ(hc_execute(context, command(R"({"width":1,"depth":2,"distance":3})").c_str(), &revision), HC_OK);
    EXPECT_EQ(revision, 2u);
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
        {command(BLOCK, "does_not_exist"), "type"},
        {command("3"), "args"},
        {command(R"({"depth":40,"distance":10})"), "width"},
        {command(R"({"width":80,"depth":-40,"distance":10})"), "depth"},
        {command(R"({"width":80,"depth":40,"distance":"abc"})"), "distance"},
        {command(R"({"width":80,"depth":40,"distance":0.001})"), "distance"},
        {command(R"({"width":80,"depth":40,"distance":1e30})"), "distance"},
        {command(R"({"width":80,"depth":40,"distance":10,"hight":5})"), "hight"},
    };
    hc_context *context = hc_create();
    std::uint64_t revision = 7;
    for (const auto &c : cases) {
        EXPECT_EQ(hc_execute(context, c.text.c_str(), &revision), HC_BAD_COMMAND) << c.text;
        EXPECT_NE(std::string(hc_last_error()).find(c.named), std::string::npos) << c.text << ": " << hc_last_error();
    }
    EXPECT_EQ(revision, 7u);
    EXPECT_EQ(hc_execute(context, command(BLOCK).c_str(), &revision), HC_OK);
    EXPECT_EQ(revision, 1u);
    hc_destroy(context);
}

TEST(hc_api, misuse_gives_errors) {
    hc_context *context = hc_create();
    ASSERT_EQ(hc_execute(context, command(BLOCK).c_str(), nullptr), HC_OK);
    const hc_mesh untouched{};
    const hc_mesh *mesh = &untouched;
    EXPECT_EQ(hc_execute(nullptr, command(BLOCK).c_str(), nullptr), HC_BAD_ARGUMENT);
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
