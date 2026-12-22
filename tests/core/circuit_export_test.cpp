// The circuit file for HackBench (R-ELEC-002): its keys, the night light in it, the same bytes after saving and opening again, and
// nothing written when there is nothing to export.
#include "core/electronics/circuit_export.h"
#include "core/files.h"
#include "core/json.h"
#include "core/model.h"
#include "hackcad/hc_api.h"

#include <filesystem>
#include <memory>
#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "night_light.h"
#include "temporary.h"

namespace {

using commands::make;
using commands::Work;

/** The night light on a half breadboard with its nine wires, as a model read from its document. */
core::Model wired_night_light() {
    Work work;
    work.good(make("add_layout", R"({"type":"breadboard-half"})"));
    for (const auto &command : night_light::circuit())
        work.good(command);
    auto read = core::from_json(night_light::wired(work.model()));
    if (const auto *refused = std::get_if<core::Refusal>(&read))
        ADD_FAILURE() << refused->reason;
    return std::get<core::Model>(read);
}

std::string exported(const core::Model &model) {
    const auto file = core::electronics::circuit_file(model);
    if (const auto *refused = std::get_if<core::Refusal>(&file))
        ADD_FAILURE() << refused->reason;
    return std::holds_alternative<std::string>(file) ? std::get<std::string>(file) : "";
}

const json::Value *net_called(const json::Value &file, const std::string &name) {
    for (const auto &net : *file.member("nets")->as<json::Array>())
        if (*net.member("name")->as<std::string>() == name)
            return &net;
    return nullptr;
}

using Context = std::unique_ptr<hc_context, decltype(&hc_destroy)>;

} // namespace

// R-ELEC-002 TC-1
TEST(circuit_export, night_light) {
    const auto text = exported(wired_night_light());
    const auto file = json::parse(text);
    ASSERT_TRUE(file);
    EXPECT_EQ(text.find("{\n  \"format\""), 0u) << "the file starts with format";
    EXPECT_EQ(*file->member("format")->as<std::string>(), "hackcad-circuit");
    EXPECT_EQ(*file->member("version")->as<double>(), 1);
    EXPECT_EQ(file->member("parts")->as<json::Array>()->size(), 6u);
    EXPECT_EQ(file->member("nets")->as<json::Array>()->size(), 6u);
    const auto &layouts = *file->member("layouts")->as<json::Array>();
    ASSERT_EQ(layouts.size(), 1u);
    EXPECT_EQ(*layouts[0].member("type")->as<std::string>(), "breadboard-half");
    EXPECT_EQ(*layouts[0].member("columns")->as<double>(), 30);
    EXPECT_EQ(layouts[0].member("wires")->as<json::Array>()->size(), 9u);
    EXPECT_EQ(layouts[0].member("placements")->as<json::Array>()->size(), 6u);
    const auto &wire = layouts[0].member("wires")->as<json::Array>()->front();
    for (const char *key : {"from", "to", "bends", "style", "colour", "net"})
        EXPECT_TRUE(wire.member(key)) << key;

    const auto *a0 = net_called(*file, "A0");
    ASSERT_TRUE(a0);
    const auto &pins = *a0->member("pins")->as<json::Array>();
    ASSERT_EQ(pins.size(), 3u);
    EXPECT_EQ(*pins[0].as<std::string>(), "U1.A0");
    EXPECT_EQ(*pins[1].as<std::string>(), "LDR1.2");
    EXPECT_EQ(*pins[2].as<std::string>(), "R2.1");

    for (const auto &part : *file->member("parts")->as<json::Array>())
        if (*part.member("designator")->as<std::string>() == "R2") {
            const auto *forward = part.member("ratings")->member("forward_voltage");
            ASSERT_TRUE(forward) << "an unknown rating keeps its key (C4)";
            EXPECT_TRUE(std::holds_alternative<std::monostate>(forward->content));
        }
}

// R-ELEC-002 TC-2, in the core: saved as a project file, opened again, exported again.
TEST(circuit_export, same_bytes_after_saving_and_opening) {
    const auto model = wired_night_light();
    const auto first = exported(model);
    const auto opened = core::open_bytes(core::pack(model, nullptr), "night light.hackcad");
    ASSERT_TRUE(std::holds_alternative<core::Project>(opened));
    EXPECT_EQ(exported(std::get<core::Project>(opened).model), first);
    EXPECT_EQ(exported(model), first);
}

// R-ELEC-002 TC-2, through the C interface: an empty netlist exports nothing and writes no file; a circuit is written, saved,
// opened again and written again with the same bytes.
TEST(circuit_export, through_the_interface) {
    Temporary folder;
    Context context(hc_create(), &hc_destroy);
    const hc_start start{"electronics", nullptr, "Night light", nullptr, 0};
    ASSERT_EQ(hc_new_project(context.get(), nullptr, &start), HC_OK) << hc_last_error();
    const auto target = folder.path("night light.json");
    EXPECT_EQ(hc_export_circuit(context.get(), target.c_str()), HC_NOTHING_TO_DO);
    EXPECT_EQ(std::string(hc_last_error()).rfind("nothing_to_export", 0), 0u) << hc_last_error();
    ASSERT_EQ(hc_execute(context.get(), make("add_layout", R"({"type":"breadboard-half"})").c_str(), nullptr), HC_OK) << hc_last_error();
    EXPECT_EQ(hc_export_circuit(context.get(), target.c_str()), HC_NOTHING_TO_DO);
    EXPECT_FALSE(std::filesystem::exists(folder.folder() / "night light.json"));

    for (const auto &command : night_light::circuit())
        ASSERT_EQ(hc_execute(context.get(), command.c_str(), nullptr), HC_OK) << hc_last_error();
    ASSERT_EQ(hc_export_circuit(context.get(), target.c_str()), HC_OK) << hc_last_error();
    const auto first = bytes_of(target);
    EXPECT_NE(first.find("\"hackcad-circuit\""), std::string::npos);
    ASSERT_EQ(hc_save(context.get(), folder.path("night light.hackcad").c_str()), HC_OK) << hc_last_error();
    ASSERT_EQ(hc_open(context.get(), folder.path("night light.hackcad").c_str()), HC_OK) << hc_last_error();
    const auto again = folder.path("again.json");
    ASSERT_EQ(hc_export_circuit(context.get(), again.c_str()), HC_OK) << hc_last_error();
    EXPECT_EQ(bytes_of(again), first);
    EXPECT_EQ(hc_export_circuit(nullptr, again.c_str()), HC_BAD_ARGUMENT);
}
