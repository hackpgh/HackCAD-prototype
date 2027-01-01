// R-ELEC-020 C3 and C5: 3D models of parts, and a board from a STEP file.
#include "core/disk.h"
#include "core/electronics/linked.h"
#include "core/electronics/linked_files.h"
#include "core/electronics/step_board.h"
#include "core/kernel/motion.h"
#include "core/kicad/kicad_board.h"
#include "core/step_text.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <string>
#include <variant>
#include <vector>

namespace {

namespace fs = std::filesystem;
using namespace core::electronics;
using kernel::Shape;
using kernel::Vec3;

kernel::StepOut body(const std::string &name, const Shape &shape) { return {.part = name, .name = name, .colour = {}, .shape = shape, .source = {}, .at = {}}; }

Shape box(double x, double y, double z, const Vec3 &low) {
    return step_text::moved(step_text::made(kernel::extrude({.outer = {kernel::Line{{0, 0}, {x, 0}}, kernel::Line{{x, 0}, {x, y}}, kernel::Line{{x, y}, {0, y}}, kernel::Line{{0, y}, {0, 0}}},
                                                             .holes = {},
                                                             .plane = {}},
                                                            {0, 0, 1}, z)),
                            kernel::shifted(low));
}

// 100 x 70 x 1.6 from 0,0,0 with a hole of 3.2 mm 5 mm from each corner.
Shape plate(double blind = 0) {
    auto shape = box(100, 70, 1.6, {0, 0, 0});
    const auto drill = [&](double x, double y, double low) {
        shape = step_text::made(kernel::combine(kernel::Boolean::cut, shape, step_text::moved(step_text::cylinder(1.6, 4), kernel::shifted({x, y, low}))));
    };
    for (const double x : {5.0, 95.0})
        for (const double y : {5.0, 65.0})
            drill(x, y, -1);
    if (blind > 0)
        drill(50, 60, 1.6 - blind);
    return shape;
}

std::vector<kernel::StepOut> sample(double blind = 0) {
    return {body("PCB", plate(blind)), body("U1", box(20, 10, 3, {20, 30, 1.6})), body("J1", box(9, 7, 3.2, {45, -1, 1.6})), body("C1", box(3, 2, 1.5, {70, 40, -1.5}))};
}

Linked linked(const std::string &bytes) {
    auto read = read_step_board("board.step", bytes);
    if (const auto *refused = std::get_if<core::Refusal>(&read)) {
        ADD_FAILURE() << refused->reason;
        return {};
    }
    return std::get<BoardRead>(std::move(read)).link;
}

const LinkedPart &named(const Linked &link, const std::string &name) {
    for (const auto &one : link.parts)
        if (one.name == name)
            return one;
    throw std::runtime_error("no part " + name);
}

void expect_at(kernel::Point2 point, double x, double y) {
    EXPECT_NEAR(point.x, x, 1e-3);
    EXPECT_NEAR(point.y, y, 1e-3);
}

// TC-2: 4 holes and 3 parts.
TEST(StepBoard, the_plate_is_the_board_and_the_boxes_are_parts) {
    const auto link = linked(step_text::written(sample()));
    EXPECT_NEAR(link.width, 100, 1e-3);
    EXPECT_NEAR(link.height, 70, 1e-3);
    EXPECT_NEAR(link.thickness, 1.6, 1e-3);
    EXPECT_EQ(link.copper, 0);
    EXPECT_TRUE(link.left_out.empty());
    ASSERT_EQ(link.holes.size(), 4u);
    for (const auto &hole : link.holes) {
        EXPECT_NEAR(hole.diameter, 3.2, 1e-3);
        expect_at({std::abs(hole.at.x), std::abs(hole.at.y)}, 45, 30);
    }
    ASSERT_EQ(link.parts.size(), 3u);
    expect_at(named(link, "U1").at, -20, 0); // its middle is at 30,35 in the file, that of the board at 50,35
    EXPECT_NEAR(named(link, "U1").height, 3, 1e-3);
    EXPECT_TRUE(named(link, "U1").top);
    EXPECT_FALSE(named(link, "U1").estimated);
    expect_at(named(link, "J1").at, -0.5, -32.5);
    EXPECT_TRUE(named(link, "J1").connector);
    expect_at(named(link, "C1").at, 21.5, 6);
    EXPECT_FALSE(named(link, "C1").top);
    EXPECT_NEAR(named(link, "C1").height, 1.5, 1e-3);
}

// The same board standing on its edge, as another program may write it.
TEST(StepBoard, a_board_that_stands_is_laid_down) {
    auto bodies = sample();
    const auto stand = kernel::turned({{0, 0, 0}, {1, 0, 0}}, 90);
    for (auto &one : bodies)
        one.shape = step_text::moved(one.shape, stand);
    const auto link = linked(step_text::written(bodies));
    EXPECT_NEAR(std::max(link.width, link.height), 100, 1e-3);
    EXPECT_NEAR(link.thickness, 1.6, 1e-3);
    EXPECT_EQ(link.holes.size(), 4u);
    ASSERT_EQ(link.parts.size(), 3u);
    EXPECT_NE(named(link, "U1").top, named(link, "C1").top);
    EXPECT_NEAR(named(link, "U1").height, 3, 1e-3);
}

// Equal parts at several places and turns are one shape.
TEST(StepBoard, equal_parts_share_their_shape) {
    const auto source = box(6, 2, 1, {0, 0, 0});
    std::vector<kernel::StepOut> bodies{body("PCB", plate())};
    for (const double turn : {0.0, 90.0, 30.0}) {
        const auto at = kernel::then(kernel::turned({{0, 0, 0}, {0, 0, 1}}, turn), kernel::shifted({20 + turn / 2, 30, 1.6}));
        bodies.push_back({.part = "R", .name = "R" + std::to_string(int(turn)), .colour = {}, .shape = step_text::moved(source, at), .source = "r", .at = at});
    }
    const auto link = linked(step_text::written(bodies));
    ASSERT_EQ(link.parts.size(), 3u);
    EXPECT_EQ(link.parts[0].shape, link.parts[1].shape);
    EXPECT_EQ(link.parts[0].shape, link.parts[2].shape);
    EXPECT_NEAR(named(link, "R90").rotation, 90, 1e-3);
    EXPECT_NEAR(named(link, "R30").rotation, 30, 1e-3);
    // Turned by 90 degrees about its corner at 65,30, the middle is 1 mm to the left and 3 mm up.
    expect_at(named(link, "R90").at, 65 - 1 - 50, 30 + 3 - 35);
}

TEST(StepBoard, a_hole_that_does_not_go_through_is_named) {
    const auto link = linked(step_text::written(sample(0.8)));
    EXPECT_EQ(link.holes.size(), 4u);
    ASSERT_EQ(link.left_out.size(), 1u);
    EXPECT_EQ(sentence(link.left_out[0], link), "A hole that does not go through the board was left out at x 0, y 25 mm.");
}

TEST(StepBoard, a_file_without_a_flat_solid_is_refused) {
    const auto read = read_step_board("cube.step", step_text::written({body("Cube", box(10, 10, 10, {0, 0, 0}))}));
    ASSERT_TRUE(std::holds_alternative<core::Refusal>(read));
    EXPECT_EQ(std::get<core::Refusal>(read).reason, "No flat board was found in this STEP file.");
    const auto whole = step_text::written(sample());
    EXPECT_TRUE(std::holds_alternative<core::Refusal>(read_step_board("half.step", whole.substr(0, whole.size() / 2))));
    EXPECT_TRUE(std::holds_alternative<core::Refusal>(read_step_board("empty.step", "")));
}

// A folder of its own that is gone afterwards.
class Folder {
  public:
    Folder() : path_(fs::temp_directory_path() / disk::native("hackcad " + disk::unique_name())) { fs::create_directories(path_ / "board"); }
    Folder(const Folder &) = delete;
    Folder &operator=(const Folder &) = delete;
    ~Folder() {
        std::error_code problem;
        fs::remove_all(path_, problem);
    }
    std::string write(const std::string &name, const std::string &bytes) const {
        const auto file = path_ / disk::native(name);
        fs::create_directories(file.parent_path());
        std::ofstream(file, std::ios::binary) << bytes;
        return disk::utf8(file);
    }

  private:
    fs::path path_;
};

Linked board_with(const Folder &folder, const std::string &model) {
    auto board = kicad_board::pocket_arcade();
    board.part("U1").model = model;
    auto read = read_board_file(folder.write("board/board.kicad_pcb", board.text()));
    if (const auto *refused = std::get_if<core::Refusal>(&read)) {
        ADD_FAILURE() << refused->reason;
        return {};
    }
    auto &made = std::get<BoardRead>(read);
    if (const auto &hash = named(made.link, "U1").shape; !hash.empty()) {
        const auto kept = kernel::kept_shape(made.shapes.at(hash));
        EXPECT_TRUE(kept);
        EXPECT_NEAR(kernel::volume_and_box(kept->shape)->volume, 12 * 8 * 2.5, 0.01);
    }
    return std::move(made.link);
}

// TC-2: the body of a part has the volume of its model; without it the height is 2 mm and estimated.
TEST(LinkedFiles, a_part_has_the_body_of_its_model) {
    const Folder folder;
    const auto model = step_text::written({body("Chip", box(12, 8, 2.5, {-6, -4, 0}))});
    folder.write("board/models/chip.step", model);
    folder.write("elsewhere/chip.step", model);
    for (const std::string path : {"${KIPRJMOD}/models/chip.step", "models/chip.step", "${KIPRJMOD}/models/chip.wrl"}) {
        SCOPED_TRACE(path);
        const auto link = board_with(folder, path);
        EXPECT_FALSE(named(link, "U1").estimated);
        EXPECT_NEAR(named(link, "U1").height, 2.5, 1e-6);
        EXPECT_TRUE(named(link, "U2").estimated);
        EXPECT_EQ(named(link, "U2").height, 2);
    }
    const std::vector<std::pair<std::string, std::string>> others = {{"${KIPRJMOD}/models/none.step", "was not found"},
                                                                     {"${KIPRJMOD}/../elsewhere/chip.step", "outside the folder"},
                                                                     {"../elsewhere/chip.step", "outside the folder"},
                                                                     {"/etc/passwd", "outside the folder"},
                                                                     {"${HOME}/chip.step", "outside the folder"},
                                                                     {"kicad-embed://chip.step", "inside the board file"}};
    for (const auto &[path, words] : others) {
        SCOPED_TRACE(path);
        const auto link = board_with(folder, path);
        EXPECT_TRUE(named(link, "U1").estimated);
        EXPECT_EQ(named(link, "U1").height, 2);
        EXPECT_TRUE(std::ranges::any_of(link.left_out, [&](const LeftOut &one) {
            const auto text = sentence(one, link);
            return text.find("U1") != std::string::npos && text.find(words) != std::string::npos;
        }));
    }
}

// The model is turned clockwise about x, then about y, then about z. By hand: the corner at 1, 2, 3 goes to 1, 3, -2, to -1, 3, 2 and to
// -3, -1, 2. Each other order or direction puts the block somewhere else.
TEST(LinkedFiles, a_model_is_turned_about_x_then_y_then_z) {
    const Folder folder;
    folder.write("board/block.step", step_text::written({body("Block", box(1, 2, 3, {0, 0, 0}))}));
    auto board = kicad_board::pocket_arcade();
    board.part("U1").more = "\t\t(model \"block.step\" (offset (xyz 10 20 30)) (scale (xyz 1 1 1)) (rotate (xyz 90 -180 -90)))\n";
    auto read = read_board_file(folder.write("board/board.kicad_pcb", board.text()));
    ASSERT_TRUE(std::holds_alternative<BoardRead>(read));
    const auto &made = std::get<BoardRead>(read);
    const auto kept = kernel::kept_shape(made.shapes.at(named(made.link, "U1").shape));
    ASSERT_TRUE(kept);
    const auto size = kernel::volume_and_box(kept->shape);
    ASSERT_TRUE(size);
    const std::array<double, 6> found{size->low.x, size->low.y, size->low.z, size->high.x, size->high.y, size->high.z}, expected{7, 19, 30, 10, 20, 32};
    for (std::size_t i = 0; i < 6; ++i)
        EXPECT_NEAR(found.at(i), expected.at(i), 1e-3) << i;
}

// The folder of KiCad comes from its variable.
TEST(LinkedFiles, models_of_kicad_are_found_by_its_variable) {
    const Folder folder;
    const auto board = folder.write("board/board.kicad_pcb", "");
    const auto model = folder.write("library/Package_SO.3dshapes/chip.step", "bytes");
    const auto root = disk::utf8(disk::native(model).parent_path().parent_path());
    // KISYS3DMOD is its name in boards that were begun with KiCad 5 or before.
    for (const std::string variable : {"KICAD10_3DMODEL_DIR", "KISYS3DMOD"}) {
        const auto find = models_of(board, [&](const std::string &name) { return name == variable ? std::optional(root) : std::nullopt; });
        const auto found = find("${" + variable + "}/Package_SO.3dshapes/chip.wrl");
        ASSERT_TRUE(std::holds_alternative<std::string>(found)) << variable << ": " << std::get<core::Refusal>(found).reason;
        EXPECT_EQ(std::get<std::string>(found), "bytes");
    }
    const auto find = models_of(board, [&](const std::string &name) { return name == "KICAD10_3DMODEL_DIR" ? std::optional(root) : std::nullopt; });
    EXPECT_TRUE(std::holds_alternative<core::Refusal>(find("${KICAD10_3DMODEL_DIR}/../../board/board.kicad_pcb")));
}

TEST(LinkedFiles, other_files_are_refused) {
    const Folder folder;
    for (const auto *name : {"board/board.brd", "board/board"})
        EXPECT_TRUE(std::holds_alternative<core::Refusal>(read_board_file(folder.write(name, "x"))));
    EXPECT_TRUE(std::holds_alternative<core::Refusal>(read_board_file(folder.write("board/board.kicad_pcb", "") + "x")));
}

} // namespace
