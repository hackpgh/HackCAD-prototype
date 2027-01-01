// STEP files read and written by the kernel adapter (R-XCH-006, R-XCH-007). A STEP file is untrusted: any bytes give bodies or a reason.
#include "core/kernel/step.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "small_stack.h"
#include "step_text.h"

namespace {

using namespace step_text;

std::string reason_of(const std::string &bytes) {
    const auto read = kernel::read_step(bytes);
    return read ? "(read)" : read.failure().reason;
}

kernel::Measures measured(const kernel::Shape &shape) {
    const auto measures = kernel::measure(shape);
    if (!measures)
        throw std::runtime_error(measures.failure().reason);
    return *measures;
}

void expect_box(const kernel::Shape &shape, double x, double y, double z) {
    const auto size = measured(shape);
    EXPECT_NEAR(size.high.x - size.low.x, x, 1e-3);
    EXPECT_NEAR(size.high.y - size.low.y, y, 1e-3);
    EXPECT_NEAR(size.high.z - size.low.z, z, 1e-3);
    EXPECT_NEAR(size.volume, x * y * z, x * y * z * 1e-5);
}

std::vector<kernel::StepOut> bracket_assembly() {
    const auto plate = made(kernel::box(40, 30, 5)), screw = cylinder(1.5, 10);
    std::vector<kernel::StepOut> bodies{{.part = "Plate", .name = "Plate", .colour = "#1f6fd6", .shape = plate, .source = "plate", .at = {}}};
    for (int i = 0; i < 4; ++i) {
        const auto at = kernel::shifted({5.0 + 30 * (i % 2), 5.0 + 20 * (i / 2), 2});
        bodies.push_back({.part = "M3 screw", .name = "Screw " + std::to_string(i + 1), .colour = {}, .shape = moved(screw, at), .source = "screw", .at = at});
    }
    return bodies;
}

} // namespace

// R-XCH-007 C1: both forms, in millimetres; and the same bytes each time (V1 of R-XCH-006).
TEST(step_file, a_block_goes_out_and_comes_back) {
    for (const auto form : {kernel::StepForm::ap242, kernel::StepForm::ap214}) {
        const auto bytes = written({alone(made(kernel::box(10, 20, 30)))}, form);
        EXPECT_EQ(bytes, written({alone(made(kernel::box(10, 20, 30)))}, form));
        EXPECT_NE(bytes.find(form == kernel::StepForm::ap242 ? "AP242" : "AUTOMOTIVE_DESIGN"), std::string::npos) << bytes.substr(0, 800);
        EXPECT_NE(bytes.find("SI_UNIT(.MILLI.,.METRE.)"), std::string::npos);
        const auto file = kernel::read_step(bytes);
        ASSERT_TRUE(file) << file.failure().reason;
        ASSERT_EQ(file->bodies.size(), 1u);
        ASSERT_EQ(file->places.size(), 1u);
        EXPECT_EQ(file->products, std::vector<std::string>{"Block"});
        EXPECT_TRUE(file->bodies[0].closed);
        EXPECT_EQ(file->faces, 6u);
        EXPECT_EQ(file->failed, 0u);
        expect_box(file->bodies[0].shape, 10, 20, 30);
    }
}

// R-XCH-006 TC-1: a file in inches.
TEST(step_file, inches_become_millimetres) {
    const auto file = kernel::read_step(in_inches(written({alone(made(kernel::box(1, 2, 3)))})));
    ASSERT_TRUE(file) << file.failure().reason;
    ASSERT_EQ(file->bodies.size(), 1u);
    expect_box(file->bodies[0].shape, 25.4, 50.8, 76.2);
}

// Files of connector makers write a `*` where a unit made from another one has to name its dimensions. Its factor says all that is needed.
TEST(step_file, a_unit_without_its_dimensions_is_read) {
    const auto good = written({alone(made(kernel::box(1, 2, 3)))});
    const auto inches = replaced(in_inches(good), R"(NAMED_UNIT\(#900003\))", "NAMED_UNIT(*)");
    const auto degrees = added(replaced(good, R"(\( NAMED_UNIT\(\*\) PLANE_ANGLE_UNIT\(\) SI_UNIT\(\$,\.RADIAN\.\) \))", "( CONVERSION_BASED_UNIT('DEGREE',#900001) NAMED_UNIT(*) PLANE_ANGLE_UNIT() )"),
                               "#900001=PLANE_ANGLE_MEASURE_WITH_UNIT(PLANE_ANGLE_MEASURE(0.0174532925199433),#900002);\n"
                               "#900002=( NAMED_UNIT(*) PLANE_ANGLE_UNIT() SI_UNIT($,.RADIAN.) );\n");
    for (const auto &[bytes, size] : {std::pair(inches, 25.4), std::pair(degrees, 1.0)}) {
        const auto file = kernel::read_step(bytes);
        ASSERT_TRUE(file) << file.failure().reason;
        ASSERT_EQ(file->bodies.size(), 1u);
        EXPECT_TRUE(file->bodies[0].closed);
        expect_box(file->bodies[0].shape, size, 2 * size, 3 * size);
    }
    EXPECT_NE(reason_of(replaced(inches, R"('INCH',#900001)", "'INCH',$")), "(read)") << "without its factor the size is not known";
}

// R-XCH-006 TC-2, R-XCH-007 C3: a part once, at each of its places, with names and colours.
TEST(step_file, an_assembly_keeps_its_parts_names_colours_and_places) {
    const auto bytes = written(bracket_assembly(), kernel::StepForm::ap242, "Bracket assy");
    EXPECT_EQ(bytes, written(bracket_assembly(), kernel::StepForm::ap242, "Bracket assy"));
    const auto file = kernel::read_step(bytes);
    ASSERT_TRUE(file) << file.failure().reason;
    EXPECT_EQ(file->products, (std::vector<std::string>{"Plate", "M3 screw"}));
    ASSERT_EQ(file->bodies.size(), 2u);
    ASSERT_EQ(file->places.size(), 5u);
    EXPECT_EQ(file->bodies[0].colour, "#1f6fd6");
    EXPECT_EQ(file->bodies[1].colour, "");
    for (std::size_t i = 0; i < 4; ++i) {
        const auto &place = file->places[i + 1];
        EXPECT_EQ(place.name, "Screw " + std::to_string(i + 1));
        const auto size = measured(moved(file->bodies[place.body].shape, place.at));
        EXPECT_NEAR(size.low.x, 5.0 + 30 * (i % 2) - 1.5, 1e-3);
        EXPECT_NEAR(size.low.y, 5.0 + 20 * (i / 2) - 1.5, 1e-3);
        EXPECT_NEAR(size.low.z, 2, 1e-3);
    }
}

TEST(step_file, names_outside_ascii_survive) {
    const std::string name = "H\xC3\xBClse \xE2\x8C\x80 6 'x' \xE6\x9D\xBF";
    auto body = alone(made(kernel::box(1, 1, 1)));
    body.part = name;
    const auto file = kernel::read_step(written({body}));
    ASSERT_TRUE(file) << file.failure().reason;
    EXPECT_EQ(file->products, std::vector<std::string>{name});
}

// R-XCH-006 TC-3 and C5.
TEST(step_file, what_is_no_whole_step_file_says_so) {
    const auto good = written({alone(made(kernel::box(10, 10, 10)))});
    EXPECT_NE(reason_of("Dear Anna, the bracket is ready.").find("isn't a STEP file"), std::string::npos);
    EXPECT_NE(reason_of("").find("isn't a STEP file"), std::string::npos);
    EXPECT_NE(reason_of(std::string(100000, '\0')).find("isn't a STEP file"), std::string::npos);
    EXPECT_NE(reason_of("solid cube\nendsolid\n").find("isn't a STEP file"), std::string::npos);
    EXPECT_NE(reason_of(good.substr(0, good.size() / 2)).find("end is missing"), std::string::npos);
    EXPECT_NE(reason_of("ISO-10303-21;\nHEADER;\nENDSEC;\nDATA;\nENDSEC;\nEND-ISO-10303-21;\n"), "(read)");
    EXPECT_NE(reason_of("ISO-10303-21;\n\nEND-ISO-10303-21;\n"), "(read)");
    const auto middle = good.substr(0, good.size() / 3) + "\nEND-ISO-10303-21;\n";
    EXPECT_NE(reason_of(middle), "(read)");
}

// One face of a cube lies on a surface that the reader does not know.
TEST(step_file, a_face_that_cannot_be_read_is_counted) {
    const auto file = kernel::read_step(with_unknown_surface(written({alone(made(kernel::box(10, 10, 10)))})));
    ASSERT_TRUE(file) << file.failure().reason;
    EXPECT_EQ(file->faces, 6u);
    EXPECT_EQ(file->failed, 1u);
    ASSERT_EQ(file->bodies.size(), 1u);
    EXPECT_FALSE(file->bodies[0].closed);
    EXPECT_EQ(file->bodies[0].faces, 5u);
}

// C7: a shell with a face missing is a surface body; one with a small gap becomes a solid.
TEST(step_file, open_shells_stay_surfaces_and_small_gaps_close) {
    const auto open = kernel::read_step(without_a_face(written({alone(made(kernel::box(10, 10, 10)))})));
    ASSERT_TRUE(open) << open.failure().reason;
    ASSERT_EQ(open->bodies.size(), 1u);
    EXPECT_FALSE(open->bodies[0].closed);
    EXPECT_EQ(open->bodies[0].faces, 5u);
    EXPECT_EQ(open->failed, 0u);

    const auto gap = kernel::read_step(faces_text(0.005));
    ASSERT_TRUE(gap) << gap.failure().reason;
    ASSERT_EQ(gap->bodies.size(), 1u);
    EXPECT_TRUE(gap->bodies[0].closed);
    EXPECT_NEAR(measured(gap->bodies[0].shape).volume, 1000, 1);

    const auto wide = kernel::read_step(faces_text(0.5));
    ASSERT_TRUE(wide) << wide.failure().reason;
    EXPECT_FALSE(wide->bodies[0].closed);
}

TEST(step_file, a_file_that_names_other_files_opens_none) {
    const auto reason = reason_of(with_external_part(written({alone(made(kernel::box(10, 10, 10)))})));
    EXPECT_NE(reason.find("in other files"), std::string::npos) << reason;
}

// Each would make the kernel call itself without end or too deeply, or make more bodies than anything could hold.
TEST(step_file, circles_and_depths_end_in_a_reason) {
    on_small_stack([] {
        const auto good = written({alone(made(kernel::box(10, 10, 10)))});
        EXPECT_NE(reason_of(added(good, "#900001=OFFSET_SURFACE('',#900001,1.,.F.);\n")), "(read)");
        EXPECT_NE(reason_of(added(good, "#900001=OFFSET_SURFACE('',#900002,1.,.F.);\n#900002=OFFSET_SURFACE('',#900001,1.,.F.);\n")), "(read)");
        std::string deep = "#900000=PLANE('',$);\n";
        for (int i = 1; i <= 20000; ++i)
            deep += "#" + std::to_string(900000 + i) + "=OFFSET_SURFACE('',#" + std::to_string(899999 + i) + ",1.,.F.);\n";
        EXPECT_NE(reason_of(added(good, deep)), "(read)");
        reason_of(added(good, "#900001=CARTESIAN_POINT(" + std::string(200000, '(') + std::string(200000, ')') + ");\n"));
        EXPECT_NE(reason_of(assembly_in_itself()).find("circle"), std::string::npos) << reason_of(assembly_in_itself());
    });
    const auto before = std::chrono::steady_clock::now();
    EXPECT_NE(reason_of(doubling_assembly(40)), "(read)");
    EXPECT_LT(std::chrono::steady_clock::now() - before, std::chrono::seconds(30));
}

// Bytes changed at random: a reason or bodies, never an end of the program.
TEST(step_file, damaged_bytes_never_end_the_program) {
    const auto good = written(bracket_assembly(), kernel::StepForm::ap214, "A");
    std::mt19937 random(53);
    for (int round = 0; round < 300; ++round) {
        auto bytes = good;
        const int changes = 1 + static_cast<int>(random() % 20);
        for (int i = 0; i < changes; ++i) {
            const auto at = random() % bytes.size();
            switch (random() % 4) {
            case 0: bytes[at] = static_cast<char>(random() % 256); break;
            case 1: bytes[at] = static_cast<char>('0' + random() % 10); break;
            case 2: bytes.erase(at, random() % 40); break;
            default: bytes.insert(at, bytes.substr(random() % bytes.size(), random() % 60)); break;
            }
        }
        const auto file = kernel::read_step(bytes);
        if (file)
            for (const auto &place : file->places)
                ASSERT_LT(place.body, file->bodies.size());
    }
}

// C6: a watch that says stop ends the work at once.
TEST(step_file, stops_when_told_to) {
    const auto good = written(bracket_assembly(), kernel::StepForm::ap242, "A");
    const auto file = kernel::read_step(good, [](double) { return true; });
    ASSERT_FALSE(file);
    EXPECT_EQ(file.failure().reason, kernel::STEP_STOPPED);
    double last = 0;
    const auto whole = kernel::read_step(good, [&](double done) {
        EXPECT_GE(done, last - 1e-9);
        EXPECT_LE(done, 1);
        last = done;
        return false;
    });
    EXPECT_TRUE(whole);
    EXPECT_GT(last, 0.9);
}

TEST(step_file, a_kept_shape_comes_back_open_or_closed) {
    const auto open = kernel::read_step(without_a_face(written({alone(made(kernel::box(10, 10, 10)))})));
    ASSERT_TRUE(open);
    const auto text = kernel::shape_text(open->bodies[0].shape);
    ASSERT_TRUE(text);
    const auto back = kernel::kept_shape(*text);
    ASSERT_TRUE(back) << back.failure().reason;
    EXPECT_FALSE(back->closed);
    EXPECT_EQ(kernel::face_count(back->shape), 5u);
    EXPECT_FALSE(kernel::kept_shape(""));
    EXPECT_FALSE(kernel::kept_shape("no shape"));
    EXPECT_FALSE(kernel::kept_shape(text->substr(0, text->size() / 2))); // the kernel alone would go on for minutes
}
