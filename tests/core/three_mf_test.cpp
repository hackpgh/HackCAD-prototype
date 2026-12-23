// 3MF files with slots, colours and plates (R-XCH-004, R-XCH-005), read back as a slicer would: the zip, the XML and its triangles.
#include "core/exchange/mesh_file.h"
#include "core/exchange/shapes.h"
#include "core/exchange/three_mf_plan.h"
#include "core/exchange/three_mf_write.h"
#include "core/exchange/xml_tags.h"

#include "core/bodies.h"
#include "core/eval/cache.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/print/plates.h"
#include "core/session.h"
#include "core/title.h"
#include "core/zip.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "slot_work.h"

namespace {

using namespace core::exchange;
using slot_work::choose;
using slot_work::run;
using slot_work::slot;

/** An object of a file as it reads back. */
struct Object {
    std::string id, name, pindex;
    std::vector<std::array<double, 3>> points;
    std::vector<std::array<std::size_t, 3>> triangles;
    std::vector<std::string> p1, paint; ///< Of each triangle; empty when it has none.
};

/** A copy on the bed. */
struct Item {
    std::string object;
    std::array<double, 12> at{};
};

/** A 3MF file as it reads back. */
struct Read {
    std::map<std::string, std::string> parts; ///< By the name in the archive.
    std::string unit;
    std::vector<std::string> colours, materials; ///< Of the base materials, in their order.
    std::vector<Object> objects;
    std::vector<Item> items;
};

double number_in(std::string_view text) {
    const auto value = take_number(text);
    EXPECT_TRUE(value.has_value()) << text;
    return value.value_or(std::numeric_limits<double>::quiet_NaN());
}

std::size_t corner_in(std::string_view text) { return static_cast<std::size_t>(number_in(text)); }

Read read_back(const std::string &bytes) {
    Read result;
    const auto entries = zip::read(bytes);
    EXPECT_TRUE(std::holds_alternative<std::vector<zip::Entry>>(entries));
    if (!std::holds_alternative<std::vector<zip::Entry>>(entries))
        return result;
    for (const auto &entry : std::get<std::vector<zip::Entry>>(entries)) {
        const auto data = zip::unpack(entry, MOST_UNPACKED);
        EXPECT_TRUE(std::holds_alternative<std::string>(data)) << entry.name;
        if (std::holds_alternative<std::string>(data))
            result.parts[entry.name] = std::get<std::string>(data);
    }
    Tags tags(result.parts["3D/3dmodel.model"]);
    while (tags.next()) {
        if (tags.closes())
            continue;
        const auto name = tags.name();
        if (name == "model") {
            result.unit = tags.value("unit");
        } else if (name == "base") {
            result.materials.emplace_back(tags.value("name"));
            result.colours.emplace_back(tags.value("displaycolor"));
        } else if (name == "object") {
            result.objects.push_back({.id = std::string(tags.value("id")), .name = std::string(tags.value("name")),
                                      .pindex = std::string(tags.value("pindex")), .points = {}, .triangles = {}, .p1 = {}, .paint = {}});
        } else if (name == "vertex") {
            result.objects.back().points.push_back({number_in(tags.value("x")), number_in(tags.value("y")), number_in(tags.value("z"))});
        } else if (name == "triangle") {
            auto &object = result.objects.back();
            object.triangles.push_back({corner_in(tags.value("v1")), corner_in(tags.value("v2")), corner_in(tags.value("v3"))});
            object.p1.emplace_back(tags.value("p1"));
            const auto bambu = tags.value("paint_color");
            object.paint.emplace_back(bambu.empty() ? tags.value("mmu_segmentation") : bambu);
        } else if (name == "item") {
            Item item{.object = std::string(tags.value("objectid")), .at = {}};
            auto numbers = tags.value("transform");
            for (auto &value : item.at)
                value = take_number(numbers).value_or(std::numeric_limits<double>::quiet_NaN());
            result.items.push_back(item);
        }
    }
    EXPECT_FALSE(tags.damaged());
    return result;
}

/** The low corner of an object where an item puts it. */
std::array<double, 3> low_corner(const Read &file, const Item &item) {
    std::array<double, 3> low{};
    low.fill(std::numeric_limits<double>::max());
    for (const auto &object : file.objects)
        if (object.id == item.object)
            for (const auto &p : object.points)
                for (std::size_t axis = 0; axis < 3; ++axis)
                    low[axis] = std::min(low[axis], p[0] * item.at[axis] + p[1] * item.at[3 + axis] + p[2] * item.at[6 + axis] + item.at[9 + axis]);
    return low;
}

/** The bodies of a session, made as an export makes them. */
std::vector<Ready> ready(const core::Session &session, const std::vector<std::pair<std::string, std::string>> &bodies) {
    std::vector<Ready> result;
    for (const auto &[id, name] : bodies) {
        const auto made = core::shape(*session.document().snapshot(), id);
        EXPECT_TRUE(made && *made) << id;
        Source source;
        source.id = id;
        source.name = name;
        if (made && *made)
            source.solid = std::make_shared<const eval::Solid>(
                eval::Solid{.shape = **made, .faces = {}, .tolerance = 0, .check = {}, .unnamed = 0, .mesh = {}});
        result.push_back(make_ready(source, *find_quality("normal")));
        EXPECT_TRUE(result.back().checked.open.empty()) << id;
    }
    return result;
}

ThreeMfPlan planned(const core::Session &session, const std::vector<Ready> &bodies, Slicer slicer) {
    return plan_3mf(print_marks(*session.document().snapshot()), closed(bodies), slicer, "toaster");
}

std::string config_of(const Read &file, Slicer slicer) {
    return file.parts.at(slicer == Slicer::bambu ? "Metadata/model_settings.config" : "Metadata/Slic3r_PE_model.config");
}

// Boxes as bodies of their own parts, `extrude-1` and on.
void boxes(core::Session &session, const std::vector<std::string> &names, double side) {
    for (std::size_t n = 1; n <= names.size(); ++n) {
        run(session, commands::part(names[n - 1]));
        run(session, commands::extrude("part-" + std::to_string(n), side, side, side));
    }
}

const std::vector<std::pair<std::string, std::string>> FOUR{{"extrude-1", "A"}, {"extrude-2", "B"}, {"extrude-3", "C"}, {"extrude-4", "D"}};

constexpr std::array SLICERS{Slicer::bambu, Slicer::prusa};

} // namespace

TEST(three_mf, slots_as_slicers_paint_them) {
    EXPECT_EQ(painted(1), "4");
    EXPECT_EQ(painted(2), "8");
    EXPECT_EQ(painted(3), "0C");
    EXPECT_EQ(painted(4), "1C");
    EXPECT_EQ(painted(16), "DC");
    EXPECT_EQ(painted(17), "");
    EXPECT_EQ(slicer_named("bambustudio"), Slicer::bambu);
    EXPECT_EQ(slicer_named("prusaslicer"), Slicer::prusa);
    EXPECT_FALSE(slicer_named("cura").has_value());
    EXPECT_EQ(bambu_plate_at(1, 2, 256, 256), (std::array<double, 2>{0, 0}));
    EXPECT_EQ(bambu_plate_at(2, 2, 256, 256), (std::array<double, 2>{256 * 1.2, 0}));
    EXPECT_EQ(bambu_plate_at(3, 3, 100, 100), (std::array<double, 2>{0, -120}));
}

// R-XCH-004 TC-1, C1, C2, C5, C6 and V1.
TEST(three_mf, bodies_slots_and_colours) {
    core::Session session;
    boxes(session, {"Shell", "Wing", "Pin"}, 20);
    run(session, choose("bambu-p1s-ams"));
    run(session, commands::make("set_filament", R"({"slot":1,"material":"PLA","colour":"#c0c0c0"})"));
    run(session, commands::make("set_filament", R"({"slot":2,"material":"PETG","colour":"#FFFFFF"})"));
    run(session, slot("extrude-1", 1));
    run(session, slot("extrude-2", 2));
    const auto bodies = ready(session, {{"extrude-1", "Shell"}, {"extrude-2", "Wing"}, {"extrude-3", "Pin"}});
    for (const auto slicer : SLICERS) {
        const auto plan = planned(session, bodies, slicer);
        ASSERT_EQ(plan.files.size(), 1u);
        EXPECT_EQ(plan.files[0].name, "toaster");
        ASSERT_EQ(plan.notes.size(), 1u) << "X2: one line for the bodies in slot 1, which is no choice";
        EXPECT_EQ(json::write(plan.notes[0]), R"({"id":"3mf slot 1","values":{"count":2,"names":"Shell and Pin"}})");
        const auto bytes = write_3mf(plan.files[0].content);
        EXPECT_EQ(bytes, write_3mf(planned(session, bodies, slicer).files[0].content)) << "the same bytes each time";
        const auto file = read_back(bytes);
        EXPECT_EQ(file.unit, "millimeter");
        ASSERT_EQ(file.objects.size(), 3u);
        EXPECT_EQ(file.objects[0].name, "Shell");
        EXPECT_EQ(file.objects[1].name, "Wing");
        EXPECT_EQ(file.objects[2].name, "Pin");
        EXPECT_EQ(file.colours, (std::vector<std::string>{"#C0C0C0FF", "#FFFFFFFF"}));
        EXPECT_EQ(file.materials, (std::vector<std::string>{"Slot 1 PLA", "Slot 2 PETG"}));
        EXPECT_EQ(file.objects[0].pindex, "0");
        EXPECT_EQ(file.objects[1].pindex, "1");
        EXPECT_EQ(file.objects[2].pindex, "0");
        for (const auto &object : file.objects)
            EXPECT_TRUE(std::all_of(object.paint.begin(), object.paint.end(), [](const std::string &paint) { return paint.empty(); }));
        const auto &model = file.parts.at("3D/3dmodel.model");
        EXPECT_NE(model.find(R"(<metadata name="Title">toaster</metadata>)"), std::string::npos);
        EXPECT_NE(model.find(R"(<metadata name="Application">)" + core::title() + " " + core::version() + "</metadata>"), std::string::npos);
        const auto config = config_of(file, slicer);
        const std::string extruder = R"(key="extruder" value=")";
        std::vector<std::string> slots;
        for (auto at = config.find(extruder); at != std::string::npos; at = config.find(extruder, at + 1))
            slots.push_back(config.substr(at + extruder.size(), 1));
        EXPECT_EQ(slots, (std::vector<std::string>{"1", "2", "1"})) << config;

        const auto again = read_3mf(bytes);
        ASSERT_TRUE(std::holds_alternative<MeshFile>(again)) << std::get<core::Refusal>(again).reason;
        EXPECT_EQ(std::get<MeshFile>(again).triangles.size(), 36u) << "V1: the three cubes";
    }
}

// R-XCH-004 TC-2, C3 and C4. HackCAD has no text yet, so a block raised 0.6 mm stands for the word.
TEST(three_mf, faces_of_their_own_slot) {
    core::Session session;
    run(session, commands::part("Toaster"));
    run(session, commands::extrude("part-1", 40, 40, 10));
    slot_work::raise_block(session);
    run(session, choose("bambu-p1s-ams"));
    run(session, commands::make("set_filament", R"({"slot":3,"material":"PLA","colour":"#000000"})"));
    const auto made = core::shape(*session.document().snapshot(), "extrude-1");
    ASSERT_TRUE(made && *made);
    std::set<std::uint32_t> word; // the faces of the block, which are smaller than those of the box
    for (std::uint32_t face = 1; face <= kernel::face_count(**made); ++face)
        if (const auto measures = kernel::measure_face(**made, face); measures && measures->area < 100) {
            word.insert(face);
            run(session, commands::make("set_slot", R"({"body":"extrude-1","face":)" + std::to_string(face) + R"(,"slot":3})"));
        }
    ASSERT_EQ(word.size(), 5u);
    const auto bodies = ready(session, {{"extrude-1", "Toaster"}});
    for (const auto slicer : SLICERS) {
        const auto plan = planned(session, bodies, slicer);
        ASSERT_EQ(plan.files.size(), 1u);
        const auto file = read_back(write_3mf(plan.files[0].content));
        ASSERT_EQ(file.objects.size(), 1u) << "C3: the word is not an object of its own";
        const auto &object = file.objects[0];
        EXPECT_EQ(object.pindex, "0");
        std::size_t painted_ones = 0;
        for (std::size_t t = 0; t < object.triangles.size(); ++t) {
            double z = 0;
            for (const auto corner : object.triangles[t])
                z += object.points[corner][2] / 3;
            const bool on_the_word = z > 10 + 1e-6;
            EXPECT_EQ(object.paint[t], on_the_word ? "0C" : "") << t;
            EXPECT_EQ(object.p1[t], on_the_word ? "1" : "") << t;
            painted_ones += on_the_word ? 1 : 0;
        }
        EXPECT_GE(painted_ones, 10u);
        EXPECT_EQ(file.colours, (std::vector<std::string>{"#FFFFFFFF", "#000000FF"}));
        EXPECT_NE(config_of(file, slicer).find(R"(key="extruder" value="1")"), std::string::npos);
        const auto &model = file.parts.at("3D/3dmodel.model");
        EXPECT_NE(model.find(slicer == Slicer::bambu ? "paint_color=" : "slic3rpe:mmu_segmentation="), std::string::npos);
    }
}

// R-XCH-005 TC-1 and C1, without plates: side by side, apart.
TEST(three_mf, side_by_side_without_plates) {
    core::Session session;
    boxes(session, {"A", "B", "C", "D"}, 20);
    const auto bodies = ready(session, FOUR);
    for (const auto slicer : SLICERS) {
        const auto plan = planned(session, bodies, slicer);
        ASSERT_EQ(plan.files.size(), 1u);
        const auto file = read_back(write_3mf(plan.files[0].content));
        ASSERT_EQ(file.items.size(), 4u);
        std::vector<double> starts;
        for (const auto &item : file.items) {
            const auto low = low_corner(file, item);
            EXPECT_NEAR(low[1], 0, 1e-9);
            EXPECT_NEAR(low[2], 0, 1e-9);
            starts.push_back(low[0]);
        }
        std::sort(starts.begin(), starts.end());
        for (std::size_t i = 1; i < starts.size(); ++i)
            EXPECT_GE(starts[i] - starts[i - 1], 20) << "no two overlap";
    }
}

// R-XCH-005 TC-1, C1, C2 and C7, on plates: two cubes on each, at (50, 50) and (100, 50); then out of date.
TEST(three_mf, plates_for_each_slicer) {
    core::Session session;
    boxes(session, {"A", "B", "C", "D"}, 20);
    run(session, choose("bambu-p1s-ams"));
    run(session, commands::make("set_filament", R"({"slot":1,"material":"PLA","colour":"#FFFFFF"})"));
    run(session, commands::make("set_filament", R"({"slot":2,"material":"PETG","colour":"#FF0000"})"));
    run(session, slot("extrude-3", 2));
    run(session, slot("extrude-4", 2));
    const auto pack = core::print::read_pack(*session.document().snapshot(), json::Value{json::Object{}}, {});
    run(session, commands::make("set_plates", json::write(json::Value{json::Object{{"packing", *pack.member("packing")}}})));
    for (const std::string body : {"extrude-2", "extrude-1", "extrude-4", "extrude-3"}) {
        const bool second = body == "extrude-2" || body == "extrude-4";
        run(session, commands::make("move_on_plate", R"({"body":")" + body + R"(","copy":1,"x":)" + (second ? "100" : "50") + R"(,"y":50})"));
    }
    ASSERT_EQ(core::print::plates_of(*session.document().snapshot()).member("plates")->as<json::Array>()->size(), 2u);
    const auto bodies = ready(session, FOUR);
    for (const auto slicer : SLICERS) {
        const auto plan = planned(session, bodies, slicer);
        ASSERT_EQ(plan.notes.size(), 1u) << json::write(json::Value{plan.notes});
        EXPECT_EQ(*plan.notes[0].member("id")->as<std::string>(), "3mf slot 1") << "A and B";
        const auto names = slicer == Slicer::bambu ? std::vector<std::string>{"toaster"}
                                                   : std::vector<std::string>{"toaster-plate-1", "toaster-plate-2"};
        ASSERT_EQ(plan.files.size(), names.size());
        std::multiset<std::pair<double, double>> places;
        for (std::size_t n = 0; n < names.size(); ++n) {
            EXPECT_EQ(plan.files[n].name, names[n]);
            const auto file = read_back(write_3mf(plan.files[n].content));
            EXPECT_EQ(file.objects.size(), 4u / names.size());
            for (const auto &item : file.items) {
                const auto corner = low_corner(file, item);
                EXPECT_NEAR(corner[2], 0, 1e-6);
                places.insert({std::round(corner[0]), std::round(corner[1])});
            }
            const auto config = config_of(file, slicer);
            if (slicer == Slicer::bambu) {
                EXPECT_NE(config.find(R"(<metadata key="plater_id" value="2"/>)"), std::string::npos) << config;
                EXPECT_EQ(config.find(R"(<metadata key="plater_id" value="3"/>)"), std::string::npos) << config;
            }
        }
        const double two = slicer == Slicer::bambu ? std::round(bambu_plate_at(2, 2, 256, 256)[0]) : 0;
        EXPECT_EQ(places, (std::multiset<std::pair<double, double>>{{50, 50}, {100, 50}, {50 + two, 50}, {100 + two, 50}}));
    }

    // A change makes the plates out of date: side by side again, and the sheet says why.
    run(session, commands::distance("extrude-1", 25));
    const auto changed = ready(session, FOUR);
    const auto plan = planned(session, changed, Slicer::prusa);
    ASSERT_EQ(plan.files.size(), 1u);
    EXPECT_EQ(plan.files[0].name, "toaster");
    ASSERT_FALSE(plan.notes.empty());
    EXPECT_EQ(*plan.notes.back().member("id")->as<std::string>(), "3mf plates out of date");
}

// R-XCH-004 TC-3 and C7: slicers paint 16 slots, so a face in a higher one keeps its body's slot, and the sheet says so.
TEST(three_mf, faces_over_slot_16_keep_the_body_slot) {
    core::Session session;
    run(session, commands::part("Toaster"));
    run(session, commands::extrude("part-1", 40, 40, 10));
    slot_work::raise_block(session);
    run(session, slot("extrude-1", 2));
    const auto made = core::shape(*session.document().snapshot(), "extrude-1");
    ASSERT_TRUE(made && *made);
    for (std::uint32_t face = 1; face <= kernel::face_count(**made); ++face)
        if (const auto measures = kernel::measure_face(**made, face); measures && measures->area < 100)
            run(session, commands::make("set_slot", R"({"body":"extrude-1","face":)" + std::to_string(face) + R"(,"slot":20})"));
    const auto bodies = ready(session, {{"extrude-1", "Toaster"}});
    for (const auto slicer : SLICERS) {
        const auto plan = planned(session, bodies, slicer);
        ASSERT_EQ(plan.notes.size(), 1u);
        EXPECT_EQ(json::write(plan.notes[0]), R"({"id":"3mf slot over 16","values":{"count":1,"names":"Toaster","slot":20}})");
        const auto file = read_back(write_3mf(plan.files[0].content));
        ASSERT_EQ(file.objects.size(), 1u);
        const auto &paint = file.objects[0].paint;
        EXPECT_TRUE(std::all_of(paint.begin(), paint.end(), [](const std::string &one) { return one.empty(); }));
        EXPECT_NE(config_of(file, slicer).find(R"(key="extruder" value="2")"), std::string::npos);
    }
}
