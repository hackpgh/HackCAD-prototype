// Files that are brought in (R-XCH-006, R-XCH-008): from bytes to steps, what the project keeps of them, and what a reference refuses.
// Imported files are untrusted: any bytes give an import or a reason, and the document changes only by the command `import`.
#include "core/bodies.h"
#include "core/disk.h"
#include "core/eval/kept_mesh.h"
#include "core/exchange/import_file.h"
#include "core/exchange/mesh_file.h"
#include "core/exchange/references.h"
#include "core/schema.h"
#include "core/session.h"
#include "hackcad/hc_api.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "import_work.h"
#include "mesh_text.h"
#include "step_text.h"
#include "temporary.h"

namespace {

using commands::make;
using commands::Work;
using core::exchange::read_import_file;

constexpr double CLOSE = 1e-3;

std::string reason_of(const std::string &name, std::string_view bytes) {
    const auto read = read_import_file(name, bytes);
    const auto *refusal = std::get_if<core::Refusal>(&read);
    return refusal ? refusal->reason : "(read)";
}

kernel::Measures measured(const core::Model &model, const std::string &body) {
    const auto shape = core::shape(model, body);
    if (!shape || !*shape)
        throw std::runtime_error(shape ? shape->failure().reason : "no body " + body);
    const auto measures = kernel::measure(**shape);
    if (!measures)
        throw std::runtime_error(measures.failure().reason);
    return *measures;
}

std::string block_step(double x, double y, double z) {
    return step_text::written({step_text::alone(step_text::made(kernel::box(x, y, z)))});
}

std::string step_assembly() {
    const auto plate = step_text::made(kernel::box(40, 30, 5)), screw = step_text::cylinder(1.5, 10);
    std::vector<kernel::StepOut> bodies{{.part = "Plate", .name = "Plate", .colour = "#1f6fd6", .shape = plate, .source = "plate", .at = {}}};
    for (int i = 0; i < 4; ++i) {
        const auto at = kernel::shifted({5.0 + 30 * (i % 2), 5.0 + 20 * (i / 2), 2});
        bodies.push_back({.part = "M3 screw", .name = "Screw " + std::to_string(i + 1), .colour = {}, .shape = step_text::moved(screw, at), .source = "screw", .at = at});
    }
    return step_text::written(bodies, kernel::StepForm::ap242, "Bracket assy");
}

// A hole of 5 mm through the shortest side of the block import-1; the volume before and after.
std::pair<double, double> with_a_hole(Work &work) {
    const auto before = measured(work.model(), "import-1").volume;
    const auto revision = work.document.revision();
    for (int face = 1; face <= 6; ++face)
        for (const auto *at : {R"({"x":10,"y":10})", R"({"x":-10,"y":10})", R"({"x":10,"y":-10})", R"({"x":-10,"y":-10})"}) {
            const auto hole = make("add_hole", R"({"part":"part-1","kind":"simple","size":"custom","diameter":5,"face":{"feature":"import-1","path":"import-1/face-)" +
                                                   std::to_string(face) + R"("},"through":true,"positions":[)" + at + "]}");
            if (work.run(hole) != "ok")
                continue;
            const auto shape = core::shape(work.model(), "import-1");
            if (shape && *shape)
                if (const auto after = kernel::measure(**shape); after && std::abs(before - after->volume - 498.7) < 0.1)
                    return {before, after->volume};
            work.document.undo();
        }
    ADD_FAILURE() << "no face took the hole, from revision " << revision;
    return {before, before};
}

} // namespace

TEST(kept_mesh, is_read_back_and_damage_is_seen) {
    const eval::KeptMesh mesh{.points = mesh_text::cube_corners(1.1f), .triangles = {{0, 2, 3}, {0, 3, 1}, {4, 5, 7}}};
    const auto text = eval::mesh_text(mesh);
    const auto back = eval::mesh_from_text(text);
    ASSERT_TRUE(back);
    EXPECT_EQ(back->points, mesh.points);
    EXPECT_EQ(back->triangles, mesh.triangles);
    for (std::size_t length = 0; length < text.size(); ++length)
        EXPECT_FALSE(eval::mesh_from_text(std::string_view(text).substr(0, length))) << length;
    for (std::size_t i = 0; i < text.size(); ++i)
        for (const char wrong : {'\0', '~', 'A', '9'}) {
            auto damaged = text;
            damaged[i] = wrong;
            if (const auto read = eval::mesh_from_text(damaged))
                for (const auto &triangle : read->triangles)
                    for (const auto corner : triangle)
                        ASSERT_LT(corner, read->points.size()) << i;
        }
    EXPECT_FALSE(eval::mesh_from_text(eval::mesh_text({.points = {{0, 0, 0}}, .triangles = {{0, 0, 1}}}))) << "a corner that is not there";
}

// R-XCH-008 C6 needs the corners where the file has them; the lines are the edges of the cube and not the diagonals.
TEST(kept_mesh, is_drawn_with_its_edges) {
    eval::KeptMesh cube{.points = mesh_text::cube_corners(2), .triangles = {}};
    for (const auto &side : mesh_text::CUBE)
        cube.triangles.push_back({static_cast<std::uint32_t>(side[0]), static_cast<std::uint32_t>(side[1]), static_cast<std::uint32_t>(side[2])});
    const auto drawn = eval::drawn_mesh(cube, 10, kernel::shifted({1, 2, 3}));
    EXPECT_EQ(drawn.triangles.size(), 12u);
    kernel::Vec3 high{-1e9, -1e9, -1e9};
    for (const auto &point : drawn.points)
        high = {std::max(high.x, point.position.x), std::max(high.y, point.position.y), std::max(high.z, point.position.z)};
    EXPECT_NEAR(high.x, 21, 1e-9);
    EXPECT_NEAR(high.y, 22, 1e-9);
    EXPECT_NEAR(high.z, 23, 1e-9);
    EXPECT_EQ(drawn.edges.size(), 12u);
}

// R-XCH-006 TC-1: volume, one part, one step, one undo; the project has the copy, and the file is not needed.
TEST(importing, a_step_file_in_inches_becomes_a_part) {
    const auto bytes = step_text::in_inches(block_step(1, 2, 3));
    Work work;
    const auto empty = json::write(core::to_json(work.model()));
    work.good(imports::command("block.step", bytes, "part"));
    ASSERT_EQ(work.model().parts.size(), 1u);
    EXPECT_EQ(work.model().parts[0]->name, "Block");
    ASSERT_EQ(work.model().parts[0]->features.size(), 1u);
    EXPECT_EQ(work.model().parts[0]->features[0]->type, "import");
    const auto [before, after] = with_a_hole(work);
    EXPECT_NEAR(before, 25.4 * 50.8 * 76.2, 1);
    EXPECT_NEAR(before - after, 498.7, 0.1);

    const auto saved = core::from_json(*json::parse(json::write(core::to_json(work.model()))));
    ASSERT_TRUE(std::holds_alternative<core::Model>(saved)) << std::get<core::Refusal>(saved).reason;
    EXPECT_NEAR(measured(std::get<core::Model>(saved), "import-1").volume, after, 1e-6);

    work.document.undo();
    EXPECT_NEAR(measured(work.model(), "import-1").volume, before, 1e-6);
    work.document.undo();
    EXPECT_EQ(json::write(*core::to_json(work.model()).member("parts")), json::write(*json::parse(empty)->member("parts")));
    EXPECT_EQ(core::to_json(work.model()).member("geometry"), nullptr) << "a shape that no step uses is not saved";
}

// R-XCH-006 TC-2, C2, C3.
TEST(importing, an_assembly_gives_a_part_for_each_product) {
    Work work;
    work.good(commands::part("Plate"));
    work.good(imports::command("Bracket.STP", step_assembly(), "part"));
    ASSERT_EQ(work.model().parts.size(), 3u);
    EXPECT_EQ(work.model().parts[1]->name, "Plate 2") << "the project has a Plate";
    EXPECT_EQ(work.model().parts[2]->name, "M3 screw");
    EXPECT_EQ(work.model().parts[2]->features.size(), 4u);
    EXPECT_EQ(work.model().geometry.size(), 2u) << "the screw is kept once";
    EXPECT_EQ(*work.model().parts[1]->features[0]->params.at("colour").as<std::string>(), "#1f6fd6");
    for (std::size_t i = 0; i < 4; ++i) {
        const auto size = measured(work.model(), "import-" + std::to_string(i + 2));
        EXPECT_NEAR(size.low.x, 5.0 + 30 * static_cast<double>(i % 2) - 1.5, CLOSE);
        EXPECT_NEAR(size.low.y, 5.0 + 20 * static_cast<double>(i / 2) - 1.5, CLOSE);
        EXPECT_NEAR(size.low.z, 2, CLOSE);
    }
    work.document.undo();
    EXPECT_EQ(work.model().parts.size(), 1u) << "one step to undo";
}

// R-XCH-006 TC-3, C5: what is wrong is said before anything changes.
TEST(importing, what_cannot_be_read_says_why) {
    const auto step = block_step(10, 10, 10), stl = mesh_text::binary_stl(10);
    EXPECT_EQ(reason_of("notes.txt", "x"), "HackCAD reads STEP, STL, OBJ and 3MF files.");
    EXPECT_EQ(reason_of("step", step), "HackCAD reads STEP, STL, OBJ and 3MF files.");
    EXPECT_EQ(reason_of("empty.stl", ""), "The file is empty.");
    for (const auto *name : {"a.step", "a.stl", "a.obj", "a.3mf"}) {
        EXPECT_NE(reason_of(name, "Dear Anna, the bracket is ready."), "(read)") << name;
        EXPECT_NE(reason_of(name, std::string(5000, '\0')), "(read)") << name;
        EXPECT_NE(reason_of(name, std::string(5000, '\xFF')), "(read)") << name;
    }
    // Each under the names of the others.
    for (const auto *name : {"a.stl", "a.obj", "a.3mf"})
        EXPECT_NE(reason_of(name, step), "(read)") << name;
    for (const auto *name : {"a.step", "a.obj", "a.3mf"})
        EXPECT_NE(reason_of(name, stl), "(read)") << name;
    EXPECT_NE(reason_of("a.step", step.substr(0, step.size() / 2)), "(read)");
    EXPECT_NE(reason_of("a.stl", stl.substr(0, stl.size() / 2)), "(read)");
}

TEST(importing, a_stop_ends_the_reading) {
    for (const auto &[name, bytes] : {std::pair{"a.step", block_step(10, 10, 10)}, {"a.stl", mesh_text::binary_stl(1, 5000)}}) {
        const auto read = read_import_file(name, bytes, [](double) { return true; });
        ASSERT_TRUE(std::holds_alternative<core::Refusal>(read));
        EXPECT_EQ(std::get<core::Refusal>(read).reason, "");
    }
}

// C5, C7: the report counts the faces that failed; a body that does not close says so.
TEST(importing, damaged_faces_are_counted_and_open_bodies_are_marked) {
    const auto import = imports::taken("cube.step", step_text::with_unknown_surface(block_step(10, 10, 10)));
    const auto report = core::exchange::report_of(import);
    EXPECT_EQ(*report.member("failed")->as<double>(), 1);
    EXPECT_EQ(*report.member("faces")->as<double>(), 6);
    EXPECT_EQ(*report.member("surfaces")->as<double>(), 1);
    Work work;
    work.good(make("import", json::write(core::exchange::command_of(import, "part", 1))));
    const auto solid = core::solid(work.model(), "import-1");
    ASSERT_TRUE(solid && *solid);
    EXPECT_NE((**solid)->check.find("surface body"), std::string::npos) << (**solid)->check;
}

// R-XCH-008 TC-1, C3: the unit is chosen for STL and OBJ, and comes from the file for 3MF.
TEST(importing, a_mesh_has_the_size_of_its_unit) {
    const auto in_mm = mesh_text::cube_3mf(R"( unit="inch")", 1);
    for (const auto &[name, bytes, unit] : {std::tuple<std::string, std::string, bool>{"c.stl", mesh_text::binary_stl(25.4f), false},
                                            {"c.stl", mesh_text::text_stl(25.4f), false},
                                            {"c.obj", mesh_text::obj(25.4f), false},
                                            {"c.3mf", in_mm, true}}) {
        const auto import = imports::taken(name, bytes);
        const auto report = core::exchange::report_of(import);
        ASSERT_EQ(report.member("unit") != nullptr, unit) << name;
        const double scale = unit ? *report.member("unit")->as<double>() : 1;
        EXPECT_NEAR(*report.member("size")->member("x")->as<double>() * scale, 25.4, 1e-4) << name;
        EXPECT_EQ(*report.member("triangles")->as<double>(), 12) << name;
        for (const double more : {1.0, 25.4}) {
            const auto drawn = core::exchange::preview_of(import, scale * more);
            double high = 0;
            for (const auto &point : std::get<kernel::Mesh>(drawn).points)
                high = std::max(high, point.position.z);
            EXPECT_NEAR(high, 25.4 * more, 1e-3) << name;
        }
        Work work;
        EXPECT_NE(work.run(make("import", json::write(core::exchange::command_of(import, "part", scale)))), "ok") << "a mesh is only a reference";
        work.good(make("import", json::write(core::exchange::command_of(import, "reference", scale))));
        EXPECT_EQ(core::exchange::references(work.model()), std::vector<std::string>{"import-1"});
        EXPECT_EQ(work.model().parts[0]->name, "c");
    }
}

// The limit of R-XCH-008 C1.
TEST(importing, a_mesh_that_is_too_large_says_the_limit) {
    const auto reason = reason_of("large.stl", mesh_text::binary_stl(1, 175000));
    EXPECT_NE(reason.find("2,100,000"), std::string::npos) << reason;
    EXPECT_NE(reason.find("2,000,000"), std::string::npos) << reason;
}

TEST(importing, the_command_refuses_what_no_reader_makes) {
    auto import = imports::taken("c.stl", mesh_text::binary_stl(10));
    const auto good = imports::arguments("c.stl", mesh_text::binary_stl(10), "reference");
    Work work;
    const auto refused = [&](const std::string &pattern, const std::string &by) {
        EXPECT_NE(work.run(make("import", step_text::replaced(good, pattern, by))), "ok") << by;
        EXPECT_TRUE(work.model().parts.empty());
    };
    refused(R"("at":\[1,0,0,0,1,0,0,0,1,0,0,0\])", R"("at":[1,0,0])");
    refused(R"("at":\[1,0,0,0,1,0,0,0,1,0,0,0\])", R"("at":[2,0,0,0,1,0,0,0,1,0,0,0])");
    refused(R"("at":\[1,0,0,0,1,0,0,0,1,0,0,0\])", R"("at":[-1,0,0,0,1,0,0,0,1,0,0,0])");
    refused(R"("at":\[1,0,0,0,1,0,0,0,1,0,0,0\])", R"("at":[1,0,0,0,1,0,0,0,1,1e9,0,0])");
    refused(R"("data":")", R"("data":"0)");
    refused(R"("parts":\[.*\],"shapes")", R"("parts":[],"shapes")");
    refused(R"("bodies":\[.*\],"name")", R"("bodies":[],"name")");
    work.good(make("import", good));
}

// A project file whose kept shape was changed: the step fails with a reason (with a checksum that fits: kept_shape_test).
TEST(importing, a_changed_shape_in_a_project_is_not_read) {
    for (const auto &[name, bytes, as] : {std::tuple<std::string, std::string, std::string>{"b.step", block_step(1, 2, 3), "part"},
                                          {"c.stl", mesh_text::binary_stl(10), "reference"}}) {
        Work work;
        work.good(imports::command(name, bytes, as));
        auto model = work.model();
        const auto hash = model.geometry.begin()->first;
        auto text = *model.geometry.begin()->second;
        text[text.size() / 2] ^= 1;
        model.geometry[hash] = std::make_shared<const std::string>(text);
        const auto damaged = core::solid(model, "import-1");
        ASSERT_TRUE(damaged);
        ASSERT_FALSE(*damaged);
        EXPECT_NE(damaged->failure().reason.find("damaged"), std::string::npos) << damaged->failure().reason;
        const auto good = core::solid(work.model(), "import-1");
        ASSERT_TRUE(good);
        // The damaged one is forgotten; a sound mesh is refused only for having no exact faces.
        EXPECT_EQ(*good ? std::string() : good->failure().reason, as == "part" ? std::string() : std::string(core::NO_EXACT_FACES));
        model.geometry.clear();
        const auto missing = core::solid(model, "import-1");
        ASSERT_TRUE(missing);
        ASSERT_FALSE(*missing);
        EXPECT_NE(missing->failure().reason.find("missing"), std::string::npos) << missing->failure().reason;
    }
}

// R-XCH-008 C5, TC-2: moved and removed, but not cut, joined, rounded or copied.
TEST(importing, a_reference_stays_as_it_is) {
    Work work;
    work.good(imports::command("b.step", block_step(10, 10, 10), "reference"));
    work.good(commands::extrude("part-1", 20, 20, 20));
    const auto before = json::write(core::to_json(work.model()));
    const std::string face = R"({"feature":"import-1","path":"import-1/face-1"})", stay{core::exchange::REFERENCES_STAY};
    const auto refused = [&](const std::string &type, const std::string &args) {
        const auto said = work.run(make(type, args));
        EXPECT_EQ(said.substr(0, stay.size()), stay) << type << ": " << said;
        EXPECT_EQ(json::write(core::to_json(work.model())), before);
    };
    refused("add_hole", R"({"part":"part-1","kind":"simple","size":"custom","diameter":2,"face":)" + face + R"(,"through":true,"positions":[{"x":5,"y":5}]})");
    refused("add_mirror", R"({"part":"part-1","body":"import-1","plane":{"plane":"right","offset":0}})");
    refused("add_combine", R"({"part":"part-1","body":"extrude-1","others":["import-1"]})");
    refused("add_combine", R"({"part":"part-1","body":"extrude-1","others":["import-1"],"operation":"cut","keep":true})");
    refused("add_combine", R"({"part":"part-1","body":"import-1","others":["extrude-1"]})");

    work.good(make("move_reference", imports::shifted("import-1", 10, 0, 0)));
    EXPECT_NEAR(measured(work.model(), "import-1").low.x, 10, CLOSE);
    EXPECT_NE(work.run(make("move_reference", imports::shifted("extrude-1", 10, 0, 0))), "ok");
    work.good(make("delete_feature", R"({"feature":"import-1"})"));
    EXPECT_TRUE(core::exchange::references(work.model()).empty());
    work.good(imports::command("b.step", block_step(10, 10, 10), "part"));
    EXPECT_NE(work.run(make("move_reference", imports::shifted("import-2", 10, 0, 0))), "ok") << "a part is no reference";
}

namespace {

class Imported : public testing::Test {
  protected:
    void SetUp() override { ASSERT_NE(context_.get(), nullptr); }
    hc_status read(const std::string &path, hc_import_progress progress = nullptr) {
        hc_import *made = nullptr;
        const auto status = hc_read_import(path.c_str(), progress, nullptr, &made);
        EXPECT_EQ(made != nullptr, status == HC_OK);
        import_.reset(made);
        return status;
    }
    // As the application does it: what another process packed is opened, and gives the command.
    void bring_in(bool reference, double scale = 1) {
        const char *text = nullptr;
        ASSERT_EQ(hc_pack_import(import_.get(), &text), HC_OK) << hc_last_error();
        hc_import *made = nullptr;
        ASSERT_EQ(hc_open_import(std::string(text).c_str(), &made), HC_OK) << hc_last_error();
        import_.reset(made);
        ASSERT_EQ(hc_import_command(made, reference ? 1 : 0, scale, &text), HC_OK) << hc_last_error();
        run(make("import", text));
    }
    void run(const std::string &command) {
        ASSERT_EQ(hc_execute(context_.get(), command.c_str(), nullptr), HC_OK) << hc_last_error();
        ASSERT_EQ(hc_wait_rebuild(context_.get(), 60000), HC_OK) << hc_last_error();
    }
    std::string query(const char *view, const char *args = "{}") {
        const char *text = nullptr;
        EXPECT_EQ(hc_query(context_.get(), view, args, &text), HC_OK) << hc_last_error();
        return text ? text : "";
    }

    std::unique_ptr<hc_context, decltype(&hc_destroy)> context_{hc_create(), &hc_destroy};
    std::unique_ptr<hc_import, decltype(&hc_free_import)> import_{nullptr, &hc_free_import};
    Temporary folder_;
};

} // namespace

TEST_F(Imported, a_file_goes_through_the_interface_and_the_project) {
    put(folder_.path("Gehäuse.stp"), step_assembly());
    ASSERT_EQ(read(folder_.path("Gehäuse.stp")), HC_OK) << hc_last_error();
    const char *text = nullptr;
    ASSERT_EQ(hc_report_import(import_.get(), &text), HC_OK);
    const auto report = json::parse(text);
    EXPECT_EQ(schema::check(*report, *schema::definition("import_report")).value_or(""), "") << text;
    EXPECT_EQ(*report->member("file")->as<std::string>(), "Gehäuse.stp");
    EXPECT_EQ(*report->member("parts")->as<double>(), 2);
    EXPECT_EQ(*report->member("bodies")->as<double>(), 5);
    const hc_mesh *mesh = nullptr;
    ASSERT_EQ(hc_import_mesh(import_.get(), 1, &mesh), HC_OK) << hc_last_error();
    EXPECT_GT(mesh->triangle_count, 100u);
    hc_free_mesh(mesh);
    bring_in(false);
    std::filesystem::remove(folder_.folder() / disk::native("Gehäuse.stp"));
    const auto view = query("imports");
    EXPECT_NE(view.find(R"("colour":"#1f6fd6")"), std::string::npos) << view;

    const auto project = folder_.path("p.hackcad");
    ASSERT_EQ(hc_save(context_.get(), project.c_str()), HC_OK) << hc_last_error();
    ASSERT_EQ(hc_open(context_.get(), project.c_str()), HC_OK) << hc_last_error();
    ASSERT_EQ(hc_wait_rebuild(context_.get(), 60000), HC_OK) << hc_last_error();
    EXPECT_EQ(query("imports"), view);
    ASSERT_EQ(hc_fetch_mesh(context_.get(), "import-5", 0.05, 12, &mesh), HC_OK) << hc_last_error();
    hc_free_mesh(mesh);
}

// Older programs write their letters as they are, against the standard: such a name is not UTF-8.
TEST_F(Imported, names_in_latin_1_are_read) {
    put(folder_.path("old.step"), step_text::replaced(block_step(20, 10, 5), "PRODUCT\\('Block','Block'", "PRODUCT('Geh\xE4use','Geh\xE4use'"));
    ASSERT_EQ(read(folder_.path("old.step")), HC_OK) << hc_last_error();
    bring_in(false);
    const auto parts = json::parse(query("outline"));
    ASSERT_TRUE(parts) << "still text that can be read";
    const auto project = folder_.path("p.hackcad");
    ASSERT_EQ(hc_save(context_.get(), project.c_str()), HC_OK) << hc_last_error();
    ASSERT_EQ(hc_open(context_.get(), project.c_str()), HC_OK) << hc_last_error();
    const auto name = *parts->member("parts")->as<json::Array>()->at(0).member("name")->as<std::string>();
    EXPECT_EQ(name, "Geh\xC3\xA4use");
}

// R-XCH-008 TC-3, C7, and the tools that need a true face.
TEST_F(Imported, a_mesh_is_drawn_and_left_out_of_exports) {
    put(folder_.path("c.stl"), mesh_text::binary_stl(10));
    ASSERT_EQ(read(folder_.path("c.stl")), HC_OK) << hc_last_error();
    run(commands::part("Box"));
    run(commands::extrude("part-1", 20, 20, 20));
    bring_in(true, 25.4);
    const hc_mesh *mesh = nullptr;
    ASSERT_EQ(hc_fetch_mesh(context_.get(), "import-1", 0.05, 12, &mesh), HC_OK) << hc_last_error();
    EXPECT_EQ(mesh->triangle_count, 12u);
    hc_free_mesh(mesh);
    hc_face face{};
    EXPECT_NE(hc_measure_face(context_.get(), "import-1", 1, &face), HC_OK);
    double length = 0;
    EXPECT_NE(hc_measure_edge(context_.get(), "import-1", 1, &length), HC_OK);

    // What needs an exact face says so; nothing trips over the shape that is not there.
    for (const auto &[view, args] : std::vector<std::pair<const char *, const char *>>{
             {"face_name", R"({"body":"import-1","face":1})"},
             {"sketch_face", R"({"body":"import-1","face":1,"at":[0,0,0],"viewer":[0,0,9]})"},
             {"measure", R"({"picks":[{"body":"import-1","kind":"face","number":1}]})"}})
        EXPECT_NE(query(view, args).find("A mesh has no exact faces"), std::string::npos) << view << query(view, args);
    EXPECT_NE(query("step_shapes", R"({"part":"part-2"})").find("import-1"), std::string::npos);
    run(make("move_reference", imports::shifted("import-1", 10, 0, 0)));
    const char *planned = nullptr;
    std::uint64_t number = 0;
    ASSERT_EQ(hc_request_preview(context_.get(), make("move_reference", imports::shifted("import-1", 20, 0, 0)).c_str(), &number), HC_OK) << hc_last_error();
    const hc_mesh *ghost = nullptr;
    for (int i = 0; i < 1000 && hc_take_preview(context_.get(), &planned, &ghost) != HC_OK; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    ASSERT_NE(planned, nullptr);
    EXPECT_NE(std::string(planned).find(R"("state":"built")"), std::string::npos) << planned;
    ASSERT_NE(ghost, nullptr);
    EXPECT_EQ(ghost->triangle_count, 12u);
    hc_free_mesh(ghost);

    EXPECT_NE(query("export").find(R"({"bodies":[{"id":"extrude-1","name":"Box"}],"byHand":[{"id":"import-1",)"), std::string::npos) << query("export");
    hc_export *taken = nullptr;
    ASSERT_EQ(hc_take_export(context_.get(), R"({"bodies":["extrude-1","import-1"],"quality":"normal"})", &taken), HC_OK) << hc_last_error();
    const char *text = nullptr;
    ASSERT_EQ(hc_make_export(taken, nullptr, nullptr, &text), HC_OK) << hc_last_error();
    EXPECT_EQ(std::string(text).find("import-1"), std::string::npos) << text;
    hc_free_export(taken);
}

TEST_F(Imported, wrong_files_and_wrong_calls_are_refused) {
    EXPECT_EQ(read(folder_.path("none.step")), HC_BAD_FILE);
    EXPECT_EQ(read(disk::utf8(folder_.folder())), HC_BAD_FILE);
    put(folder_.path("a.step"), "Dear Anna");
    EXPECT_EQ(read(folder_.path("a.step")), HC_BAD_FILE);
    EXPECT_NE(std::string(hc_last_error()).find("STEP"), std::string::npos);
    put(folder_.path("b.step"), block_step(1, 1, 1));
    EXPECT_EQ(read(folder_.path("b.step"), [](void *, double) { return 1; }), HC_STOPPED);
    hc_import *made = nullptr;
    for (const auto *text : {"", "{}", "null", R"({"file":"a"})"})
        EXPECT_EQ(hc_open_import(text, &made), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_open_import(nullptr, &made), HC_BAD_ARGUMENT);
    ASSERT_EQ(read(folder_.path("b.step")), HC_OK);
    const char *args = nullptr;
    const hc_mesh *mesh = nullptr;
    for (const double scale : {0.0, -1.0, std::nan(""), 1e300}) {
        EXPECT_EQ(hc_import_command(import_.get(), 0, scale, &args), HC_BAD_ARGUMENT);
        EXPECT_EQ(hc_import_mesh(import_.get(), scale, &mesh), HC_BAD_ARGUMENT);
    }
}
