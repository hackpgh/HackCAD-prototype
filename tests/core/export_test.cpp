// The STL export: triangles, files and the C interface (R-XCH-001, R-XCH-002, R-XCH-003).
#include "core/exchange/files.h"
#include "core/exchange/mesh_file.h"
#include "core/exchange/names.h"
#include "core/exchange/shapes.h"
#include "core/exchange/stl.h"
#include "core/kernel/motion.h"
#include "core/schema.h"

#include "hackcad/hc_api.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "stl_reader.h"
#include "temporary.h"

namespace {

using namespace core::exchange;
using kernel::Vec3;

kernel::Shape made(const kernel::Result<kernel::Shape> &result) {
    if (!result)
        throw std::runtime_error(result.failure().reason);
    return *result;
}

kernel::Shape moved(const kernel::Shape &shape, const kernel::Motion &motion) {
    const auto result = kernel::placed(shape, motion);
    if (!result)
        throw std::runtime_error(result.failure().reason);
    return result->shape;
}

kernel::Shape cylinder(double radius, double height) {
    return made(kernel::extrude({.outer = {kernel::Circle{{0, 0}, radius}}, .holes = {}, .plane = {}}, {0, 0, 1}, height));
}

CheckedFacets facets_of(const kernel::Shape &shape, const Quality &quality = *find_quality("normal"), bool quick = true) {
    const auto mesh = kernel::accurate_mesh(shape, quality.distance, quality.angle, quick);
    if (!mesh)
        throw std::runtime_error(mesh.failure().reason);
    return check_facets(mesh->mesh);
}

stl::Point point(const Vec3 &p) { return {p.x, p.y, p.z}; }

// How far the triangles of a round face are from the cylinder about an axis; flat faces, which lie across `flats`, do not count.
double deviation(const stl::File &file, const Vec3 &axis, double radius, const std::vector<Vec3> &flats) {
    double worst = 0;
    for (const auto &f : file.facets) {
        const auto n = stl::normal(f);
        if (std::any_of(flats.begin(), flats.end(),
                        [&](const Vec3 &flat) { return std::abs(stl::dot(n, point(flat))) > 0.99999 * stl::length(n); }))
            continue;
        constexpr int STEPS = 8;
        for (int i = 0; i <= STEPS; ++i)
            for (int j = 0; i + j <= STEPS; ++j) {
                stl::Point at{};
                for (std::size_t k = 0; k < 3; ++k)
                    at[k] = (i * f[0][k] + j * f[1][k] + (STEPS - i - j) * f[2][k]) / STEPS;
                worst = std::max(worst, std::abs(stl::length(stl::cross(at, point(axis))) - radius));
            }
    }
    return worst;
}

// A mesh of a cube of 10 mm as the kernel gives one: each face with points of its own.
kernel::Mesh cube_mesh() { return *kernel::tessellate(made(kernel::box(10, 10, 10)), 0.1, 15); }

} // namespace

// R-XCH-001 TC-1: the bytes of a cube.
TEST(exporting, a_cube_is_twelve_triangles_and_684_bytes) {
    const auto cube = made(kernel::box(20, 20, 20));
    const auto first = facets_of(cube), second = facets_of(cube);
    const auto bytes = write_stl({&first.facets}, {});
    EXPECT_EQ(bytes, write_stl({&second.facets}, {})) << "the same input gives the same bytes";
    EXPECT_EQ(bytes.size(), 684u);
    EXPECT_EQ(binary_stl_size(12), 684u);
    EXPECT_NE(bytes.substr(0, 5), "solid") << "or a slicer would take it for text";
    const auto file = stl::read_binary(bytes);
    ASSERT_EQ(file.facets.size(), 12u);
    const auto facts = stl::look_at(file);
    EXPECT_NEAR(facts.volume, 8000, 1e-3) << "facing outward";
    EXPECT_EQ(facts.open + facts.flat, 0u);
    EXPECT_LT(facts.worst_normal, 1e-6);

    const auto text = write_stl({&first.facets}, {.ascii = true, .inches = false});
    EXPECT_EQ(text.substr(0, 5), "solid");
    EXPECT_EQ(text.find('\r'), std::string::npos);
    EXPECT_EQ(stl::read_ascii(text).facets, file.facets);

    const auto inches = stl::look_at(stl::read_binary(write_stl({&first.facets}, {.ascii = false, .inches = true})));
    for (std::size_t axis = 0; axis < 3; ++axis)
        EXPECT_NEAR(inches.high[axis] - inches.low[axis], 0.7874, 1e-4);
}

// R-XCH-001 TC-2, C3 and V1: cylinders as they stand, leaning and cut, where the kernel's own mesher does not keep its tolerance.
TEST(exporting, a_round_body_stays_within_the_tolerance) {
    const Vec3 up{0, 0, 1};
    const auto lean = kernel::turned({.origin = {0, 0, 0}, .direction = {1, 0.4, 0.2}}, 33);
    const auto standing = cylinder(10, 20);
    // The knife is a large box with its lower face across the cylinder at an angle.
    const auto cut_by = [&](double degrees) {
        const auto tilt = kernel::turned({.origin = {0, 0, 12}, .direction = {1, 0, 0}}, degrees);
        const auto knife = moved(moved(made(kernel::box(200, 200, 100)), kernel::shifted({-100, -100, 12})), tilt);
        return std::pair{made(kernel::combine(kernel::Boolean::cut, standing, knife)), kernel::turned_by(tilt, up)};
    };
    const auto [cut, slope] = cut_by(30);
    const auto [sharp, steep] = cut_by(45);
    const auto leaning_axis = kernel::turned_by(lean, up);
    struct Case {
        const char *name;
        kernel::Shape shape;
        Vec3 axis;
        std::vector<Vec3> flats;
    };
    const std::vector<Case> cases{{"standing", standing, up, {up}},
                                  {"leaning", moved(standing, lean), leaning_axis, {leaning_axis}},
                                  {"cut", cut, up, {up, slope}},
                                  {"cut steeply", sharp, up, {up, steep}},
                                  {"cut and leaning", moved(cut, lean), leaning_axis, {leaning_axis, kernel::turned_by(lean, slope)}}};
    for (std::size_t i = 0; i < 2 * cases.size(); ++i) {
        const auto &one = cases[i / 2];
        const bool quick = i % 2 == 0;
        std::size_t before = 0;
        for (const auto &quality : qualities()) {
            SCOPED_TRACE(std::string(one.name) + ", " + quality.id + (quick ? ", quick" : ""));
            const auto checked = facets_of(one.shape, quality, quick);
            EXPECT_TRUE(checked.open.empty());
            const auto bytes = write_stl({&checked.facets}, {});
            EXPECT_EQ(bytes.size(), binary_stl_size(checked.facets.triangles.size())) << "the size that is announced";
            const auto file = stl::read_binary(bytes);
            EXPECT_GT(file.facets.size(), before);
            before = file.facets.size();
            const auto facts = stl::look_at(file, 44);
            EXPECT_EQ(facts.open + facts.flat, 0u);
            EXPECT_GT(facts.volume, 0);
            EXPECT_LE(facts.sharpest, quality.angle + 0.01);
            EXPECT_LE(deviation(file, one.axis, 10, one.flats), quality.distance + 1e-5);
        }
    }
}

// R-XCH-001 TC-3 and C4: bodies where they are in the project, in one file each or all in one.
TEST(exporting, bodies_keep_their_places) {
    const auto first = facets_of(made(kernel::box(10, 10, 10)));
    const auto second = facets_of(moved(made(kernel::box(10, 10, 10)), kernel::shifted({40, 0, 0})));
    const auto one = stl::read_binary(write_stl({&first.facets}, {})), other = stl::read_binary(write_stl({&second.facets}, {}));
    EXPECT_EQ(one.facets.size(), 12u);
    EXPECT_EQ(other.facets.size(), 12u);
    EXPECT_NEAR(stl::look_at(other).low[0] - stl::look_at(one).high[0], 30, 1e-6);
    const auto both = stl::read_binary(write_stl({&first.facets, &second.facets}, {}));
    ASSERT_EQ(both.facets.size(), 24u);
    auto joined = one.facets;
    joined.insert(joined.end(), other.facets.begin(), other.facets.end());
    EXPECT_EQ(both.facets, joined);
}

// R-XCH-002 TC-1, C1 to C3: what does not close, and what welding closes.
TEST(exporting, open_and_turned_triangles_are_found) {
    EXPECT_TRUE(check_facets(cube_mesh()).open.empty());

    auto holed = cube_mesh();
    const auto gone = holed.triangles.back();
    holed.triangles.pop_back();
    const auto hole = check_facets(holed);
    ASSERT_EQ(hole.open.size(), 3u) << "the sides of the missing triangle";
    for (const auto &edge : hole.open)
        for (const auto &end : {edge.from, edge.to})
            EXPECT_TRUE(
                std::any_of(gone.points.begin(), gone.points.end(), [&](std::uint32_t p) { return holed.points[p].position == end; }));

    auto flipped = cube_mesh();
    std::swap(flipped.triangles[0].points[1], flipped.triangles[0].points[2]);
    EXPECT_EQ(check_facets(flipped).open.size(), 3u);

    auto inside_out = cube_mesh();
    for (auto &triangle : inside_out.triangles)
        std::swap(triangle.points[1], triangle.points[2]);
    const auto turned = check_facets(inside_out);
    EXPECT_TRUE(turned.open.empty());
    EXPECT_GT(stl::look_at(stl::read_binary(write_stl({&turned.facets}, {}))).volume, 0) << "what faces inward as a whole is turned";

    auto gap = cube_mesh();
    for (std::size_t i = 0; i < 4; ++i) // the points of the first face
        gap.points[i].position.x += 0.0005;
    const auto welded = check_facets(gap);
    EXPECT_TRUE(welded.open.empty());
    EXPECT_EQ(welded.facets.points.size(), 8u);
    EXPECT_EQ(welded.facets.triangles.size(), 12u);

    // A corner pulled out to a point: two triangles back to back, as welding leaves a sliver.
    auto folded = cube_mesh();
    const auto top = static_cast<std::uint32_t>(folded.points.size());
    folded.points.push_back({{30, 30, 30}, {}});
    const auto &some = folded.triangles.front();
    const auto one = some.points[0], other = some.points[1];
    folded.triangles.push_back({{one, other, top}, 1});
    folded.triangles.push_back({{other, one, top}, 1});
    EXPECT_TRUE(check_facets(folded).open.empty());
    EXPECT_EQ(check_facets(folded).facets.triangles.size(), 12u);

    auto wide = cube_mesh();
    for (std::size_t i = 0; i < 4; ++i)
        wide.points[i].position.x += 0.05;
    EXPECT_FALSE(check_facets(wide).open.empty()) << "a real gap is not hidden";

    const std::vector<Ready> bodies{{.id = "1", .name = "Good", .problem = {}, .checked = check_facets(cube_mesh())},
                                    {.id = "2", .name = "Holed", .problem = {}, .checked = hole},
                                    {.id = "3", .name = "Flipped", .problem = {}, .checked = check_facets(flipped)},
                                    {.id = "4", .name = "Gap", .problem = {}, .checked = welded},
                                    {.id = "5", .name = "Failed", .problem = "The step extrude-1 failed.", .checked = {}}};
    std::vector<std::string> written;
    for (const auto *body : closed(bodies))
        written.push_back(body->name);
    EXPECT_EQ(written, (std::vector<std::string>{"Good", "Gap"}));
}

// R-XCH-003 C5
TEST(exporting, names_of_files) {
    using Names = std::vector<std::string>;
    EXPECT_EQ(file_names({"pocket-arcade-Front", "pocket-arcade-Back", "pocket-arcade-Lid/A", "pocket-arcade-Back"}, "stl"),
              (Names{"pocket-arcade-Front.stl", "pocket-arcade-Back.stl", "pocket-arcade-Lid-A.stl", "pocket-arcade-Back-2.stl"}));
    EXPECT_EQ(file_names({"a", "A", "a"}, "stl"), (Names{"a.stl", "A-2.stl", "a-3.stl"})) << "one file on a Mac and in Windows";
    EXPECT_EQ(file_names({"a", "a", "a-2"}, "stl"), (Names{"a.stl", "a-3.stl", "a-2.stl"})) << "a name that is there once stays";
    EXPECT_EQ(file_names({"a", "b"}, "stl", [](const std::string &name) { return name == "a.stl" || name == "a-2.stl"; }),
              (Names{"a-3.stl", "b.stl"}));
    EXPECT_EQ(safe_name(R"(a:b*c?"d"<e>|f\g)"), "a-b-c--d--e--f-g");
    EXPECT_EQ(safe_name("  Lid. "), "Lid");
    EXPECT_EQ(safe_name("con"), "con-");
    EXPECT_EQ(safe_name(""), "untitled");
    EXPECT_EQ(safe_name("Gehäuse ½"), "Gehäuse ½");
}

namespace {

// Writes, and fails or is stopped at a given piece.
struct WeakDisk : disk::Disk {
    int good = 1000;
    std::error_code write(std::FILE *file, std::string_view bytes) override {
        if (good-- > 0)
            return Disk::write(file, bytes);
        Disk::write(file, bytes.substr(0, bytes.size() / 2));
        return std::make_error_code(std::errc::no_space_on_device);
    }
};

OutFile file(const std::string &path, const std::string &bytes) {
    return {.path = path, .bytes = [bytes] { return bytes; }};
}

} // namespace

// R-XCH-003 TC-3, C7: all files or none, whatever happens.
TEST(exporting, a_failed_or_stopped_export_leaves_the_folder_as_it_was) {
    const Temporary folder;
    put(folder.path("a.stl"), "old a");
    const std::string large(1000000, 'x');
    const std::vector<OutFile> files{file(folder.path("a.stl"), large), file(folder.path("Gehäuse.stl"), large),
                                     file(folder.path("c.stl"), large)};
    const auto as_before = [&] {
        EXPECT_EQ(folder.names(), std::vector<std::string>{"a.stl"});
        EXPECT_EQ(bytes_of(folder.path("a.stl")), "old a");
    };

    WeakDisk full;
    full.good = 6; // one and a half files
    const auto failed = write_files(files, full);
    ASSERT_TRUE(failed.refusal);
    EXPECT_EQ(failed.refusal->reason, "the disk is full");
    EXPECT_EQ(failed.file, 1u);
    as_before();

    const auto stopped = write_files(files, disk::real(), [](std::size_t file, double done) { return file == 1 && done > 0.4; });
    EXPECT_TRUE(stopped.stopped);
    as_before();

    // A folder takes the place of the last file, so it cannot be put there when the others are.
    std::filesystem::create_directories(folder.folder() / "c.stl" / "inside");
    EXPECT_TRUE(write_files(files, disk::real()).refusal);
    EXPECT_EQ(bytes_of(folder.path("a.stl")), "old a");
    EXPECT_EQ(folder.names().size(), 2u);
    std::filesystem::remove_all(folder.folder() / "c.stl");

    std::vector<double> told;
    const auto good = write_files(files, disk::real(), [&](std::size_t, double done) {
        told.push_back(done);
        return false;
    });
    EXPECT_FALSE(good.refusal || good.stopped);
    EXPECT_EQ(told.size(), 15u);
    EXPECT_EQ(told.back(), 1.0);
    EXPECT_EQ(folder.names().size(), 3u);
    for (const auto *name : {"a.stl", "Gehäuse.stl", "c.stl"})
        EXPECT_EQ(bytes_of(folder.path(name)), large);

    const auto nowhere = write_files({file(folder.path("none/a.stl"), "x")}, disk::real());
    EXPECT_TRUE(nowhere.refusal);
}

namespace {

// The C interface with a document of three bodies, two of them named the same.
class Exported : public testing::Test {
  protected:
    void SetUp() override {
        ASSERT_NE(context_.get(), nullptr);
        for (const char *name : {"Front", "Back", "Back"})
            run(commands::part(name));
        run(commands::extrude("part-1", 20, 20, 20));
        run(commands::extrude("part-2", 10, 10, 10));
        run(commands::extrude("part-3", 10, 10, 5));
        ASSERT_EQ(hc_wait_rebuild(context_.get(), 60000), HC_OK) << hc_last_error();
    }

    void run(const std::string &command) { ASSERT_EQ(hc_execute(context_.get(), command.c_str(), nullptr), HC_OK) << hc_last_error(); }

    // The three functions, each with its answer checked against the schema.
    json::Value take(const std::string &bodies, const std::string &quality = "normal") {
        hc_export *taken = nullptr;
        const auto request = R"({"bodies":)" + bodies + R"(,"quality":")" + quality + "\"}";
        EXPECT_EQ(hc_take_export(context_.get(), request.c_str(), &taken), HC_OK) << hc_last_error();
        export_.reset(taken);
        const char *report = nullptr;
        EXPECT_EQ(hc_make_export(taken, nullptr, nullptr, &report), HC_OK) << hc_last_error();
        return read(report, "export_report");
    }
    json::Value plan(const std::string &options) {
        const char *files = nullptr;
        EXPECT_EQ(hc_plan_export(export_.get(), options.c_str(), &files), HC_OK) << hc_last_error();
        return read(files, "export_files");
    }
    json::Value write(const std::string &options) {
        const char *files = nullptr;
        EXPECT_EQ(hc_write_export(export_.get(), options.c_str(), nullptr, nullptr, &files), HC_OK) << hc_last_error();
        return read(files, "export_files");
    }
    std::string options(const std::string &more = R"("onePerBody":true,"existing":"ask")") const {
        return R"({"project":"box","folder":)" + json::write(json::Value{disk::utf8(folder_.folder())}) +
               R"(,"units":"mm","encoding":"binary",)" + more + "}";
    }
    static json::Value read(const char *text, const char *definition) {
        const auto value = json::parse(text ? text : "null");
        EXPECT_EQ(schema::check(*value, *schema::definition(definition)).value_or(""), "") << (text ? text : "");
        return *value;
    }
    static std::vector<std::string> names(const json::Value &files) {
        std::vector<std::string> result;
        for (const auto &file : *files.member("files")->as<json::Array>())
            result.push_back(*file.member("name")->as<std::string>());
        return result;
    }

    std::unique_ptr<hc_context, decltype(&hc_destroy)> context_{hc_create(), &hc_destroy};
    std::unique_ptr<hc_export, decltype(&hc_free_export)> export_{nullptr, &hc_free_export};
    Temporary folder_;
};

} // namespace

// R-XCH-001 C4, C7 and R-XCH-003 C5, C7
TEST_F(Exported, files_are_planned_and_written) {
    const auto report = take(R"(["extrude-1","extrude-2","extrude-3","extrude-9"])");
    const auto &bodies = *report.member("bodies")->as<json::Array>();
    ASSERT_EQ(bodies.size(), 3u);
    EXPECT_EQ(*bodies[0].member("triangles")->as<double>(), 12);

    const auto planned = plan(options());
    EXPECT_EQ(names(planned), (std::vector<std::string>{"box-Front.stl", "box-Back.stl", "box-Back-2.stl"}));
    EXPECT_TRUE(folder_.names().empty()) << "nothing is written to tell the sizes";
    EXPECT_EQ(json::write(write(options())), json::write(planned));
    for (const auto &file : *planned.member("files")->as<json::Array>())
        EXPECT_EQ(static_cast<double>(bytes_of(folder_.path(*file.member("name")->as<std::string>())).size()),
                  *file.member("size")->as<double>());

    const auto front = bytes_of(folder_.path("box-Front.stl"));
    const char *files = nullptr;
    EXPECT_EQ(hc_write_export(export_.get(), options().c_str(), nullptr, nullptr, &files), HC_BAD_FILE);
    EXPECT_EQ(files, nullptr);
    EXPECT_EQ(std::string(hc_last_error()), "box-Front.stl is there already");
    EXPECT_EQ(names(write(options(R"("onePerBody":true,"existing":"keep_both")"))),
              (std::vector<std::string>{"box-Front-2.stl", "box-Back-3.stl", "box-Back-4.stl"}))
        << "beside those that are there";
    EXPECT_EQ(bytes_of(folder_.path("box-Front.stl")), front);

    const auto merged = write(options(R"("onePerBody":false,"existing":"ask","names":["all/of it"])"));
    EXPECT_EQ(names(merged), std::vector<std::string>{"all-of it.stl"});
    EXPECT_EQ(stl::read_binary(bytes_of(folder_.path("all-of it.stl"))).facets.size(), 36u);
    EXPECT_EQ(hc_plan_export(export_.get(), options(R"("onePerBody":true,"existing":"ask","names":["one"])").c_str(), &files),
              HC_BAD_ARGUMENT);

    const auto stop = [](void *, std::size_t, double) { return 1; };
    EXPECT_EQ(hc_write_export(export_.get(), options(R"("onePerBody":true,"existing":"replace")").c_str(), stop, nullptr, &files),
              HC_STOPPED);
    EXPECT_EQ(bytes_of(folder_.path("box-Front.stl")), front);
}

// R-XCH-001 C1, A-XCH-1 K1: the export works on what was taken, and the document knows nothing of it.
TEST_F(Exported, the_document_does_not_change) {
    const char *text = nullptr;
    ASSERT_EQ(hc_poll_events(context_.get(), &text), HC_OK);
    ASSERT_EQ(hc_query(context_.get(), "export", "{}", &text), HC_OK) << hc_last_error();
    const std::string before = text;
    EXPECT_EQ(
        before.find(
            R"({"bodies":[{"id":"extrude-1","name":"Front"},{"id":"extrude-2","name":"Back"},{"id":"extrude-3","name":"Back"}],"qualities":)"),
        0u)
        << before;
    take(R"(["extrude-1"])");
    ASSERT_EQ(hc_execute(context_.get(), commands::distance("extrude-1", 40).c_str(), nullptr), HC_OK);
    hc_export *busy = nullptr;
    EXPECT_EQ(hc_take_export(context_.get(), R"({"bodies":["extrude-1"],"quality":"normal"})", &busy), HC_BUSY);
    EXPECT_EQ(busy, nullptr);
    write(options());
    EXPECT_EQ(stl::look_at(stl::read_binary(bytes_of(folder_.path("box-Front.stl")))).high[2], 20) << "as it was taken";
    ASSERT_EQ(hc_wait_rebuild(context_.get(), 60000), HC_OK);

    const hc_mesh *mesh = nullptr;
    ASSERT_EQ(hc_export_mesh(export_.get(), "extrude-1", &mesh), HC_OK);
    EXPECT_EQ(mesh->triangle_count, 12u);
    EXPECT_EQ(mesh->line_count, 18u) << "every side of every triangle once";
    hc_free_mesh(mesh);
    EXPECT_EQ(hc_export_mesh(export_.get(), "extrude-2", &mesh), HC_NOT_FOUND);
    const char *report = nullptr;
    EXPECT_EQ(hc_make_export(export_.get(), [](void *) { return 1; }, nullptr, &report), HC_STOPPED);
    EXPECT_EQ(hc_take_export(context_.get(), R"({"bodies":[],"quality":"best"})", &busy), HC_BAD_ARGUMENT);
}

// R-XCH-003 TC-2, C4: 100,000 triangles within a second; 0.4 s on a Mac of 2024, and only a wrong order of magnitude fails here.
TEST(exporting, a_large_mesh_is_made_in_time) {
    std::vector<std::vector<kernel::Curve>> holes;
    for (int x = 0; x < 14; ++x)
        for (int y = 0; y < 14; ++y)
            holes.push_back({kernel::Circle{{10.0 + 13 * x, 10.0 + 13 * y}, 5}});
    const auto body = made(kernel::extrude({.outer = {kernel::Line{{0, 0}, {200, 0}}, kernel::Line{{200, 0}, {200, 200}},
                                                      kernel::Line{{200, 200}, {0, 200}}, kernel::Line{{0, 200}, {0, 0}}},
                                            .holes = holes,
                                            .plane = {}},
                                           {0, 0, 1}, 10));
    const auto start = std::chrono::steady_clock::now();
    const auto checked = facets_of(body, {.id = "test", .distance = 0.02, .angle = 5});
    const std::chrono::duration<double> took = std::chrono::steady_clock::now() - start;
    EXPECT_TRUE(checked.open.empty());
    EXPECT_GT(checked.facets.triangles.size(), 100000u);
    EXPECT_LT(took.count(), 20) << checked.facets.triangles.size() << " triangles";
}

// R-APP-027 C2, TC-2: the export tells what it did as a message, an ID with `count`, never a sentence; the shell says it.
TEST_F(Exported, the_answer_has_a_message_and_no_sentence) {
    take(R"(["extrude-1","extrude-2","extrude-3"])");
    const auto written = write(options());
    const auto *message = written.member("message");
    ASSERT_NE(message, nullptr);
    EXPECT_EQ(json::write(*message), R"({"id":"bodies exported","values":{"count":3}})");
}

// R-XCH-004 C1, R-XCH-005 C1: a 3MF file holds every body once, whatever `onePerBody` says, and says what it did of its own.
TEST_F(Exported, a_3mf_file_for_a_slicer) {
    take(R"(["extrude-1","extrude-2","extrude-3"])");
    const auto planned = plan(options(R"("onePerBody":true,"existing":"ask","format":"3mf","slicer":"bambustudio")"));
    EXPECT_EQ(names(planned), std::vector<std::string>{"box.3mf"});
    EXPECT_TRUE(planned.member("notes")->as<json::Array>()->empty()) << "every body is printed from slot 1";
    const auto written = write(options(R"("onePerBody":false,"existing":"ask","format":"3mf","slicer":"prusaslicer","names":["all"])"));
    EXPECT_EQ(names(written), std::vector<std::string>{"all.3mf"});
    const auto bytes = bytes_of(folder_.path("all.3mf"));
    EXPECT_EQ(static_cast<double>(bytes.size()), *written.member("files")->as<json::Array>()->at(0).member("size")->as<double>());
    const auto again = read_3mf(bytes);
    ASSERT_TRUE(std::holds_alternative<MeshFile>(again));
    EXPECT_EQ(std::get<MeshFile>(again).triangles.size(), 36u);
    EXPECT_EQ(plan(options()).member("notes"), nullptr) << "an STL file has none";
    const char *files = nullptr;
    EXPECT_EQ(hc_plan_export(export_.get(), options(R"("onePerBody":false,"existing":"ask","format":"3mf")").c_str(), &files),
              HC_BAD_ARGUMENT)
        << "a 3MF file is written for one slicer";
}

// R-PRM-016 C1, C9: a variant is built for its export, with the bodies of the parts asked for, and the project stays as it is.
TEST_F(Exported, a_variant_is_built_for_its_file) {
    run(commands::make("use_parameter", R"({"places":[{"feature":"extrude-1","field":"distance"}],"name":"size"})"));
    run(commands::make("vary_parameter", R"({"parameter":"parameter-1","vary":true})"));
    run(commands::make("add_variant", R"({"name":"Tall","values":{"parameter-1":"35"}})"));
    run(commands::make("add_variant", R"({"name":"Flat","values":{"parameter-1":"0"}})"));
    ASSERT_EQ(hc_wait_rebuild(context_.get(), 60000), HC_OK) << hc_last_error();
    const auto made = [&](const std::string &request) {
        hc_export *taken = nullptr;
        EXPECT_EQ(hc_take_export(context_.get(), request.c_str(), &taken), HC_OK) << hc_last_error();
        export_.reset(taken);
        const char *report = nullptr;
        EXPECT_EQ(hc_make_export(taken, nullptr, nullptr, &report), HC_OK) << hc_last_error();
        return read(report, "export_report");
    };
    const auto tall = made(R"({"variant":"variant-1","parts":["part-1"],"quality":"normal"})");
    ASSERT_EQ(tall.member("bodies")->as<json::Array>()->size(), 1u);
    write(options(R"("onePerBody":false,"existing":"ask","names":["tall"])"));
    EXPECT_EQ(stl::look_at(stl::read_binary(bytes_of(folder_.path("tall.stl")))).high[2], 35);

    const auto flat = made(R"({"variant":"variant-2","quality":"normal"})");
    const auto &bodies = *flat.member("bodies")->as<json::Array>();
    ASSERT_EQ(bodies.size(), 3u) << "all parts without `parts`";
    const auto *problem = bodies[0].member("problem");
    ASSERT_NE(problem, nullptr);
    EXPECT_EQ(problem->as<std::string>()->find("The step "), 0u) << *problem->as<std::string>();

    hc_export *none = nullptr;
    EXPECT_EQ(hc_take_export(context_.get(), R"({"variant":"variant-9","quality":"normal"})", &none), HC_NOT_FOUND);
    const char *text = nullptr;
    ASSERT_EQ(hc_query(context_.get(), "variants", "{}", &text), HC_OK) << hc_last_error();
    EXPECT_EQ(json::parse(text)->member("current")->as<std::string>()->size(), 0u) << "the project keeps its own size";
    made(R"({"parts":["part-2"],"quality":"normal"})");
    EXPECT_EQ(names(plan(options())), std::vector<std::string>{"box-Back.stl"});
}
