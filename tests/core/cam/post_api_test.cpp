// The files of a job through the C interface (R-CAM-023, R-CAM-024): whatever is asked, nothing is saved while a reason is in the way.
#include "../temporary.h"
#include "block_api.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

using namespace cam_work;

namespace {

using Post = std::unique_ptr<hc_post, Freed>;

struct Asked {
    bool dry_run = false;
    std::optional<std::string> folder = {}, existing = {};
    cam::Machine machine = known_machine();
};

std::string request(const Asked &asked) {
    json::Object all{{"job", text("job-1")}, {"machines", {json::Array{cam::to_json(asked.machine)}}}, {"project", text("Block")}, {"date", text("2026-12-31")}, {"dryRun", {asked.dry_run}}};
    if (asked.folder)
        all.emplace("folder", text(*asked.folder));
    if (asked.existing)
        all.emplace("existing", text(*asked.existing));
    return json::write({std::move(all)});
}
json::Value posted(Block &block, const Asked &asked, const hc_simulation *simulation, hc_stop stop = nullptr) {
    hc_post *taken = nullptr;
    EXPECT_EQ(hc_take_post(block.context(), request(asked).c_str(), simulation, &taken), HC_OK) << hc_last_error();
    const Post freed(taken);
    const char *report = nullptr;
    EXPECT_EQ(hc_run_post(taken, stop, nullptr, &report), HC_OK) << hc_last_error();
    return checked(report, "post_report");
}
std::set<std::string> codes(const json::Value &report) {
    std::set<std::string> result;
    for (const auto &one : list(report, "reasons"))
        result.insert(word(one, "code"));
    return result;
}

} // namespace

// trace: R-CAM-023/TC-6, R-CAM-023.C8, R-CAM-023.C9, R-CAM-023.C10, R-CAM-023.C11
TEST(post_api, no_request_gets_past_a_reason) {
    Block block;
    // Three things are wrong: no simulation, nothing said of what holds the blank, and a machine whose travel is not known.
    auto machine = known_machine();
    machine.travel = {};
    const Temporary folder;
    const auto preview = posted(block, {.machine = machine}, nullptr);
    ASSERT_EQ(word(preview, "state"), "blocked");
    const auto expected = codes(preview);
    EXPECT_EQ(expected, (std::set<std::string>{"grip", "machine_not_ready", "no_simulation"})) << json::write(preview);

    // A file of an earlier day with the name that this one would have.
    const auto marker = folder.folder() / "Block-S1.nc";
    std::ofstream(marker) << "of an earlier day";
    std::filesystem::permissions(marker, std::filesystem::perms::owner_read);
    const auto written = std::filesystem::last_write_time(marker);
    for (const bool dry_run : {false, true})
        for (const auto &where : std::vector<std::optional<std::string>>{{}, disk::utf8(folder.folder())})
            for (const auto &existing : std::vector<std::optional<std::string>>{{}, "ask", "replace", "rename"}) {
                const auto report = posted(block, {.dry_run = dry_run, .folder = where, .existing = existing, .machine = machine}, nullptr);
                EXPECT_EQ(word(report, "state"), "blocked");
                EXPECT_EQ(codes(report), expected);
                EXPECT_TRUE(list(report, "files").empty());
                EXPECT_FALSE(report.member("saved"));
                for (const auto &reason : list(report, "reasons"))
                    EXPECT_FALSE(word(reason, "text").empty());
            }
    EXPECT_EQ(bytes_of(folder.path("Block-S1.nc")), "of an earlier day");
    EXPECT_EQ(std::filesystem::last_write_time(marker), written);
    EXPECT_EQ(folder.names().size(), 1U);
    std::filesystem::permissions(marker, std::filesystem::perms::owner_all);
}

// trace: R-CAM-023.C1, R-CAM-023.C9, R-CAM-024.C20
TEST(post_api, files_are_saved_after_a_simulation_and_not_after_a_change) {
    Block block;
    block.run(command("change_setup", {{"setup", text("setup-1")}, {"confirmGrip", {true}}}));
    const auto simulation = block.take();
    const Temporary folder;
    const Asked asked{.folder = disk::utf8(folder.folder())};
    EXPECT_TRUE(codes(posted(block, asked, simulation.get())).contains("no_simulation"));
    const auto report = simulated(simulation.get());
    ASSERT_EQ(word(report, "outcome"), "passed");

    const auto looked = posted(block, {}, simulation.get());
    ASSERT_EQ(word(looked, "state"), "ready") << json::write(looked);
    EXPECT_TRUE(std::filesystem::is_empty(folder.folder()));
    EXPECT_FALSE(list(looked, "notes").empty());

    const auto saved = posted(block, asked, simulation.get());
    ASSERT_EQ(word(saved, "state"), "saved") << json::write(saved);
    const auto name = *list(saved, "saved").at(0).as<std::string>();
    const auto first = bytes_of(folder.path(name));
    EXPECT_NE(first.find("G90"), std::string::npos);

    // The same name again: asked, then under another one.
    const auto again = posted(block, asked, simulation.get());
    EXPECT_EQ(word(again, "state"), "exists");
    EXPECT_EQ(*list(again, "existing").at(0).as<std::string>(), name);
    const auto other = posted(block, {.folder = asked.folder, .existing = "rename"}, simulation.get());
    ASSERT_EQ(word(other, "state"), "saved");
    EXPECT_NE(*list(other, "saved").at(0).as<std::string>(), name);

    // The view knows the key of the files, and that they are old after a change.
    const auto shown = [&] {
        const json::Value args{json::Object{{"machines", {json::Array{cam::to_json(known_machine())}}}, {"simulated", {json::Object{{"job-1", text(word(report, "key"))}}}}, {"posted", {json::Object{{"job-1", text(word(saved, "postKey"))}}}}}};
        const char *answer = nullptr;
        EXPECT_EQ(hc_query(block.context(), "jobs", json::write(args).c_str(), &answer), HC_OK) << hc_last_error();
        return word(list(checked(answer, "view:jobs"), "jobs").at(0), "postKey");
    };
    EXPECT_EQ(shown(), word(saved, "postKey"));
    block.run(command("change_operation", {{"operation", text("operation-1")}, {"settings", {json::Object{{"feed", num(1100)}}}}}));
    EXPECT_NE(shown(), word(saved, "postKey"));
    const auto refused = posted(block, {.folder = asked.folder, .existing = "replace"}, simulation.get());
    EXPECT_EQ(codes(refused), std::set<std::string>{"old_simulation"}) << json::write(refused);
    EXPECT_EQ(bytes_of(folder.path(name)), first);
}

// trace: R-CAM-027.C9
TEST(post_api, the_key_of_a_trial_changes_with_what_moves_the_machine) {
    Block block;
    const auto key = [&](const cam::Machine &machine) { return word(posted(block, {.machine = machine}, nullptr), "trialKey"); };
    const auto first = key(known_machine());
    ASSERT_FALSE(first.empty());
    const auto after = [&](auto change) {
        auto machine = known_machine();
        change(machine);
        return key(machine);
    };
    // What no file shows takes nothing back.
    EXPECT_EQ(after([](cam::Machine &one) { one.name = "Our router"; }), first);
    EXPECT_EQ(after([](cam::Machine &one) { one.acceleration = 300; }), first);
    EXPECT_EQ(after([](cam::Machine &one) { one.air_cut = one.air_cut == "confirmed" ? "outstanding" : "confirmed"; }), first);
    const std::vector<std::pair<std::string, std::function<void(cam::Machine &)>>> changes{
        {"travel", [](cam::Machine &one) { one.travel[2] = 60; }},
        {"direction", [](cam::Machine &one) { one.axes[0].direction = -1; }},
        {"scale", [](cam::Machine &one) { one.axes[1].scale = 1.01; }},
        {"units", [](cam::Machine &one) { one.units = "in"; }},
        {"file mode", [](cam::Machine &one) { one.file_mode = one.file_mode == "bit" ? "setup" : "bit"; }},
        {"template", [](cam::Machine &one) { one.dialect.blocks["start"] += "\n(more)"; }},
        {"controller", [](cam::Machine &one) { one.dialect.controller.clear(); }},
        {"who starts the spindle", [](cam::Machine &one) { one.control = one.control == "gcode" ? "hand" : "gcode"; }},
        {"spindle range", [](cam::Machine &one) { one.highest = 20000; }},
        {"highest feed", [](cam::Machine &one) { one.feed_xy = 1234; }},
        {"how Z is measured again", [](cam::Machine &one) { one.z_remeasure = one.z_remeasure == "probe" ? "hand" : "probe"; }},
        {"bitsetter", [](cam::Machine &one) { one.bitsetter = !one.bitsetter; }},
        {"who starts the bitsetter", [](cam::Machine &one) { one.bitsetter_start = one.bitsetter_start == "gcode" ? "controller" : "gcode"; }},
        {"probe", [](cam::Machine &one) { one.probe = !one.probe; }},
        {"tapping", [](cam::Machine &one) { one.tapping = !one.tapping; }},
    };
    for (const auto &[name, change] : changes)
        EXPECT_NE(after(change), first) << name;
}

TEST(post_api, it_stops_when_it_is_told_and_refuses_wrong_requests) {
    Block block;
    const auto simulation = block.take();
    simulated(simulation.get());
    const Temporary folder;
    const auto report = posted(block, {.folder = disk::utf8(folder.folder())}, simulation.get(), [](void *) { return 1; });
    EXPECT_EQ(word(report, "state"), "stopped");
    EXPECT_TRUE(std::filesystem::is_empty(folder.folder()));

    hc_post *taken = nullptr;
    EXPECT_EQ(hc_take_post(block.context(), R"({"job":"job-7","dryRun":true})", nullptr, &taken), HC_NOT_FOUND);
    EXPECT_EQ(hc_take_post(block.context(), R"({"job":"job-1"})", nullptr, &taken), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_take_post(block.context(), R"({"job":"job-1","dryRun":true,"force":true})", nullptr, &taken), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_take_post(nullptr, "{}", nullptr, &taken), HC_BAD_ARGUMENT);
    EXPECT_EQ(taken, nullptr);
    hc_free_post(nullptr);
}
