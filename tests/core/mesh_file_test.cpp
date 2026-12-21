// Triangles from files (R-XCH-008 TC-1): good files, and files that are cut off, damaged, wrongly named or too large.
#include "core/exchange/mesh_file.h"
#include "mesh_text.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <gtest/gtest.h>
#include <limits>
#include <random>
#include <string>
#include <string_view>
#include <variant>

namespace {

using core::exchange::MeshFile;
using core::exchange::MeshRead;

std::string reason_of(const MeshRead &read) {
    const auto *refusal = std::get_if<core::Refusal>(&read);
    return refusal ? refusal->reason : "(read)";
}

float longest(const MeshFile &mesh) {
    float low = std::numeric_limits<float>::max(), high = -low;
    for (const auto &point : mesh.points) {
        low = std::min(low, point[0]);
        high = std::max(high, point[0]);
    }
    return high - low;
}

void expect_cube(const MeshRead &read, float size) {
    ASSERT_TRUE(std::holds_alternative<MeshFile>(read)) << reason_of(read);
    const auto &mesh = std::get<MeshFile>(read);
    EXPECT_EQ(mesh.points.size(), 8U);
    EXPECT_EQ(mesh.triangles.size(), 12U);
    EXPECT_NEAR(longest(mesh), size, 1e-4F);
}

} // namespace

TEST(mesh_file, stl_binary_and_text_and_obj_give_the_same_cube_and_no_unit) {
    for (const auto &read : {core::exchange::read_stl(mesh_text::binary_stl(25.4F)), core::exchange::read_stl(mesh_text::text_stl(25.4F)),
                             core::exchange::read_obj(mesh_text::obj(25.4F))}) {
        expect_cube(read, 25.4F);
        EXPECT_FALSE(std::get<MeshFile>(read).unit);
    }
}

TEST(mesh_file, a_binary_stl_may_start_with_solid_and_may_have_bytes_behind) {
    expect_cube(core::exchange::read_stl(mesh_text::binary_stl(3, 1, "solid made by some program")), 3);
    expect_cube(core::exchange::read_stl(mesh_text::binary_stl(3) + "\n\n"), 3);
}

TEST(mesh_file, line_ends_capitals_and_faces_with_many_corners_are_read) {
    auto text = mesh_text::text_stl(2);
    for (std::size_t at = 0; (at = text.find('\n', at)) != std::string::npos; at += 2)
        text.insert(at, "\r");
    std::transform(text.begin(), text.end(), text.begin(), [](char c) { return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c; });
    expect_cube(core::exchange::read_stl(text), 2);
    const auto square = core::exchange::read_obj("v 0 0 0\r\nv 1 0 0\r\nv 1 1 0\r\nv 0 1e0 0\r\nf -4 -3 \\\r\n -2 -1 # a square\r\n");
    ASSERT_TRUE(std::holds_alternative<MeshFile>(square)) << reason_of(square);
    EXPECT_EQ(std::get<MeshFile>(square).triangles.size(), 2U);
}

TEST(mesh_file, a_3mf_says_its_unit) {
    const auto inches = core::exchange::read_3mf(mesh_text::cube_3mf(" unit=\"inch\"", 1));
    expect_cube(inches, 1);
    EXPECT_EQ(std::get<MeshFile>(inches).unit, 25.4);
    const auto plain = core::exchange::read_3mf(mesh_text::cube_3mf("", 1));
    expect_cube(plain, 1);
    EXPECT_EQ(std::get<MeshFile>(plain).unit, 1.0);
    EXPECT_EQ(reason_of(core::exchange::read_3mf(mesh_text::cube_3mf(" unit=\"parsec\"", 1))), "Its text is damaged.");
}

// Objects of objects, turned and moved, also from another file of the archive; what is not built is left out.
TEST(mesh_file, a_3mf_places_what_it_builds) {
    const std::string turned = R"(transform="0 1 0 -1 0 0 0 0 1 10 0 0")"; // a quarter turn about Z, then 10 along X
    const auto read = core::exchange::read_3mf(mesh_text::archive(
        {{"_rels/.rels", mesh_text::RELATIONS},
         {"3D/m.model", "<model><resources><object id=\"2\"><components><component objectid=\"1\" p:path=\"/3D/o.model\" " + turned +
                            "/><component objectid=\"1\" p:path=\"/3D/o.model\"/></components></object>" + mesh_text::mesh_object(900, "9") +
                            "</resources><build><item objectid=\"2\" transform=\"2 0 0 0 2 0 0 0 2 0 0 0\"/></build></model>"},
         {"3D/o.model", "<model><resources>" + mesh_text::mesh_object(4, "1") + "</resources><build/></model>"}}));
    ASSERT_TRUE(std::holds_alternative<MeshFile>(read)) << reason_of(read);
    const auto &mesh = std::get<MeshFile>(read);
    EXPECT_EQ(mesh.triangles.size(), 24U);
    float low = 0, high = 0;
    for (std::size_t i = 0; i < 8; ++i) {
        low = i ? std::min(low, mesh.points[i][0]) : mesh.points[i][0];
        high = i ? std::max(high, mesh.points[i][0]) : mesh.points[i][0];
    }
    EXPECT_FLOAT_EQ(low, 12); // x' = 10 - y, then doubled
    EXPECT_FLOAT_EQ(high, 20);
}

TEST(mesh_file, files_that_are_cut_off_or_not_what_their_name_says_give_a_reason) {
    const auto binary = mesh_text::binary_stl(5), text = mesh_text::text_stl(5), object = mesh_text::obj(5);
    const auto archive = mesh_text::cube_3mf("", 5);
    EXPECT_EQ(reason_of(core::exchange::read_stl(binary.substr(0, binary.size() / 2))).substr(0, 19), "Its end is missing.");
    EXPECT_EQ(reason_of(core::exchange::read_stl(text.substr(0, text.size() / 2))).substr(0, 19), "Its end is missing.");
    EXPECT_NE(reason_of(core::exchange::read_3mf(archive.substr(0, archive.size() / 2))), "(read)");
    for (const std::string &other : {std::string(), std::string("hello"), object, archive, std::string(200, '\0'), std::string(200, '\xff')})
        EXPECT_EQ(reason_of(core::exchange::read_stl(other)), "It isn't an STL file.") << other.substr(0, 20);
    for (const std::string &other : {std::string(), std::string("hello"), binary, archive})
        EXPECT_EQ(reason_of(core::exchange::read_obj(other)), "It isn't an OBJ file.");
    for (const std::string &other : {std::string(), std::string("hello"), binary, object})
        EXPECT_EQ(reason_of(core::exchange::read_3mf(other)), "It isn't a 3MF file.");
    EXPECT_NE(reason_of(core::exchange::read_3mf(mesh_text::archive({{"word/document.xml", "<w/>"}}))), "(read)");
    EXPECT_EQ(reason_of(core::exchange::read_stl("solid nothing\nendsolid nothing\n")), "It holds no triangles.");
}

TEST(mesh_file, numbers_that_make_no_shape_are_refused) {
    EXPECT_NE(reason_of(core::exchange::read_stl(mesh_text::binary_stl(std::numeric_limits<float>::quiet_NaN()))), "(read)");
    EXPECT_NE(reason_of(core::exchange::read_stl(mesh_text::binary_stl(std::numeric_limits<float>::infinity()))), "(read)");
    EXPECT_NE(reason_of(core::exchange::read_stl(mesh_text::binary_stl(5e6F))).find("larger than 1 km"), std::string::npos);
    EXPECT_NE(reason_of(core::exchange::read_stl(mesh_text::binary_stl(0))).find("no triangles"), std::string::npos);
    for (const char *face : {"f 1 2 9", "f 0 1 2", "f 1 2 x", "f -9 1 2", "f 1.5 2 3", "f 1e30 2 3"})
        EXPECT_NE(reason_of(core::exchange::read_obj(std::string("v 0 0 0\nv 1 0 0\nv 0 1 0\n") + face)), "(read)") << face;
    EXPECT_NE(reason_of(core::exchange::read_obj("v 0 0 nan\nf 1 1 1\n")), "(read)");
}

// R-XCH-008 TC-1: 2.1 million triangles.
TEST(mesh_file, too_many_triangles_are_refused_with_their_number_and_the_limit) {
    const auto reason = reason_of(core::exchange::read_stl(mesh_text::binary_stl(0.1F, 175000)));
    EXPECT_NE(reason.find("2,100,000 triangles"), std::string::npos) << reason;
    EXPECT_NE(reason.find("up to 2,000,000"), std::string::npos) << reason;
}

// Objects that hold each other, and objects that double at every level, which a few bytes can make endless.
TEST(mesh_file, a_3mf_that_grows_without_end_is_refused) {
    const auto circle = "<resources><object id=\"1\"><components><component objectid=\"1\"/></components></object></resources>"
                        "<build><item objectid=\"1\"/></build>";
    EXPECT_NE(reason_of(core::exchange::read_3mf(mesh_text::three_mf("", circle))).find("circle"), std::string::npos);
    std::string doubling = "<resources>" + mesh_text::mesh_object(1, "0");
    for (int i = 1; i < 20; ++i) {
        const auto below = "<component objectid=\"" + std::to_string(i - 1) + "\"/>";
        doubling += "<object id=\"" + std::to_string(i) + "\"><components>" + below + below + "</components></object>";
    }
    EXPECT_NE(reason_of(core::exchange::read_3mf(mesh_text::three_mf("", doubling + "</resources><build><item objectid=\"19\"/></build>"))), "(read)");
}

TEST(mesh_file, reading_stops_when_it_is_told_to) {
    const auto stop = [](double) { return true; };
    EXPECT_EQ(reason_of(core::exchange::read_stl(mesh_text::binary_stl(1), stop)), kernel::STEP_STOPPED);
    EXPECT_EQ(reason_of(core::exchange::read_3mf(mesh_text::cube_3mf("", 1), stop)), kernel::STEP_STOPPED);
}

TEST(mesh_file, numbers_are_read_as_written) {
    const auto number = [](std::string_view text) { return core::exchange::take_number(text).value_or(-12345); };
    EXPECT_DOUBLE_EQ(number("-1.25e2 7"), -125);
    EXPECT_DOUBLE_EQ(number("  +.5"), 0.5);
    EXPECT_DOUBLE_EQ(number("3."), 3);
    EXPECT_DOUBLE_EQ(number("0.000000000000000000000000000001234e30"), 1.234);
    EXPECT_NEAR(number("123456789012345678901234567890"), 1.2345678901234568e29, 1e14);
    EXPECT_DOUBLE_EQ(number("0e999999999999"), 0);
    for (const char *bad : {"", "-", ".", "e5", "1e", "1e+", "1e99", "nan", "inf", "x"})
        EXPECT_EQ(number(bad), -12345) << bad;
}

TEST(mesh_file, damaged_bytes_never_end_the_program) {
    std::mt19937 random(8);
    const std::string good[] = {mesh_text::binary_stl(5), mesh_text::text_stl(5), mesh_text::obj(5), mesh_text::cube_3mf("", 5)};
    for (int round = 0; round < 4000; ++round) {
        auto bytes = good[round % 4];
        for (auto changes = 1 + random() % 6; changes > 0; --changes) {
            const auto at = random() % bytes.size();
            switch (random() % 3) {
            case 0: bytes[at] = static_cast<char>(random() % 256); break;
            case 1: bytes.erase(at, random() % 40); break;
            default: bytes.insert(at, bytes.substr(random() % bytes.size(), random() % 60)); break;
            }
        }
        for (const auto &read : {core::exchange::read_stl(bytes), core::exchange::read_obj(bytes), core::exchange::read_3mf(bytes)})
            if (const auto *mesh = std::get_if<MeshFile>(&read))
                for (const auto &triangle : mesh->triangles)
                    for (const auto corner : triangle)
                        ASSERT_LT(corner, mesh->points.size());
    }
}
