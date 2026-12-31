// Export by process (R-FAB-003): the mill stand's folders, a group that fails, and what is asked before a folder is replaced.
#include "core/exchange/by_process.h"
#include "core/disk.h"
#include "core/schema.h"
#include "core/stock/library.h"
#include "hackcad/hc_api.h"

#include <algorithm>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "../temporary.h"
#include "insert_work.h"

namespace {

using namespace insert_work;
using namespace core::exchange;

std::string made_as(const std::string &bodies, const std::string &process) {
    return commands::make("set_process", R"({"bodies":[)" + bodies + R"(],"process":")" + process + "\"}");
}

// A stock with this name, as the stock library would give it.
std::string use_sheet(const std::string &name, const std::string &parts) {
    stock::Entry entry{.id = "own-" + name, .name = name, .form = "sheet", .material = "acrylic", .sold = {}, .nominal = {3.175, 600, 0},
                       .grain = false, .actual = {3.175, 600, 1200}, .source = "test", .link = {}, .note = {}};
    return commands::make("use_stock", R"({"parts":[)" + parts + R"(],"stock":)" + json::write(stock::source_json(entry)) + "}");
}

// R-FAB-003 TC-1's mill stand: 12 cut bodies, 1 laser body from 1/8 in acrylic, 3 print bodies, a ref body, a bought part and wiring.
struct MillStand : Work {
    MillStand() {
        for (int i = 1; i <= 16; ++i) {
            const auto part = "part-" + std::to_string(i);
            good(commands::part(i <= 12 ? "Board" : i == 13 ? "Window" : "Bracket"));
            good(commands::extrude(part, 100, 60, i == 13 ? 3.175 : 18));
        }
        std::string cut;
        for (int i = 1; i <= 12; ++i)
            cut += (i > 1 ? "," : "") + std::string("\"extrude-") + std::to_string(i) + "\"";
        good(made_as(cut, "cut"));
        good(made_as(R"("extrude-13")", "laser"));
        good(use_sheet("1/8 in acrylic", R"("part-13")"));
        EXPECT_EQ(insert(builtin("socket-head-cap-screw-metric").text, R"("size":"M3 × 10","as":"part",)" + place(0, 0, 50)), "ok");
        EXPECT_EQ(insert(builtin("shapeoko-3-xl").text, R"("as":"reference",)" + place(0, 0, -500)), "ok");
    }
    ProcessJob job(bool wiring = true) const {
        auto whole = model();
        if (wiring)
            whole.netlist = std::make_shared<const core::electronics::Netlist>(core::electronics::Netlist{.id = "netlist-1", .parts = {{}}, .nets = {}});
        const auto built = *eval::evaluate(eval::plan_of(model()), {.cache = cache});
        return take_by_process(std::make_shared<const core::Model>(std::move(whole)), &built, "mill-stand", *find_quality("draft"), Slicer::prusa);
    }
};

// A marked file instead of one that HackCAD cannot make yet.
Maker stand_in(const std::vector<std::string> &names) {
    return [names](const ProcessJob &, const ProcessGroup &group, const Stopped &) {
        ProcessPlan plan;
        for (const auto &name : names)
            plan.files.push_back({.name = name, .bytes = [mark = "stand-in for " + group.process](const Stopped &) { return Bytes{mark}; }});
        return plan;
    };
}

Makers with_stand_ins() {
    auto makers = built_in_makers();
    makers["cut"] = stand_in({"cut-list.csv", "plans.pdf"});
    makers[ELECTRONICS] = stand_in({"wiring-list.csv"});
    return makers;
}

// The files below a folder, with their folders.
std::vector<std::string> below(const std::filesystem::path &folder) {
    std::vector<std::string> result;
    for (const auto &one : std::filesystem::recursive_directory_iterator(folder))
        if (one.is_regular_file())
            result.push_back(std::filesystem::relative(one.path(), folder).generic_string());
    std::ranges::sort(result);
    return result;
}

std::vector<std::string> folders(const std::filesystem::path &folder) {
    std::vector<std::string> result;
    for (const auto &one : std::filesystem::directory_iterator(folder))
        if (one.is_directory())
            result.push_back(one.path().filename().string());
    std::ranges::sort(result);
    return result;
}

std::size_t count_of(const std::string &text, const std::string &what) {
    std::size_t result = 0;
    for (auto at = text.find(what); at != std::string::npos; at = text.find(what, at + what.size()))
        ++result;
    return result;
}

std::string id_of(const std::optional<json::Value> &message) { return message ? *message->member("id")->as<std::string>() : ""; }
std::string words_of(const std::optional<json::Value> &message, const std::string &name) {
    const auto *value = message ? message->member("values")->member(name) : nullptr;
    return value ? *value->as<std::string>() : "";
}

void fits(const json::Value &value, const char *definition) {
    EXPECT_EQ(schema::check(value, *schema::definition(definition)).value_or(""), "") << json::write(value);
}

} // namespace

// R-FAB-003 TC-1 (C1, C2, C3)
TEST(process_export, the_mill_stand) {
    const MillStand stand;
    const auto job = stand.job();
    std::vector<std::string> order;
    std::vector<std::size_t> counts;
    for (const auto &group : job.groups) {
        order.push_back(group.process);
        counts.push_back(group.bodies.size());
    }
    EXPECT_EQ(order, (std::vector<std::string>{"cut", "laser", "print", "electronics"}));
    EXPECT_EQ(counts, (std::vector<std::size_t>{12, 1, 3, 0})) << "neither the machine nor the bought screw is made";

    const auto plan = plan_by_process(job, with_stand_ins());
    ASSERT_TRUE(plan);
    fits(to_json(job, *plan), "process_export");
    Temporary place;
    EXPECT_TRUE(place.names().empty());
    const auto end = write_by_process(job, *plan, disk::utf8(place.folder()), false);
    EXPECT_FALSE(end.stopped || end.exists);
    const auto stand_folder = place.folder() / "mill-stand";
    EXPECT_EQ(place.names(), std::vector<std::string>{"mill-stand"});
    EXPECT_EQ(folders(stand_folder), (std::vector<std::string>{"cut", "electronics", "laser", "print"}));
    EXPECT_EQ(below(stand_folder), (std::vector<std::string>{"cut/cut-list.csv", "cut/plans.pdf", "electronics/wiring-list.csv",
                                                             "laser/1-8 in acrylic.dxf", "print/mill-stand.3mf"}));
    EXPECT_EQ(count_of(bytes_of(disk::utf8(stand_folder / "print" / "mill-stand.3mf")), " type=\"model\""), 3U);
    const auto dxf = bytes_of(disk::utf8(stand_folder / "laser" / "1-8 in acrylic.dxf"));
    EXPECT_EQ(count_of(dxf, "\nLINE\r\n"), 4U) << "one rectangle";
}

// R-FAB-003 TC-2 (C4, C5)
TEST(process_export, one_group_fails) {
    const MillStand stand;
    const auto job = stand.job();
    auto makers = with_stand_ins();
    makers["laser"] = laser_maker([](const Source &) {
        namespace cutting = core::cutting;
        return cutting::arrange({cutting::line({0, 0}, {100, 0}), cutting::line({100, 0}, {100, 60}), cutting::line({100, 60}, {0, 60})});
    });
    const auto plan = plan_by_process(job, makers);
    ASSERT_TRUE(plan);
    EXPECT_EQ(id_of(plan->at(1).problem), "process open contour");
    EXPECT_EQ(words_of(plan->at(1).problem, "names"), "Window");

    Temporary place;
    std::filesystem::create_directories(place.folder() / "mill-stand" / "laser");
    put(place.path("mill-stand/notes.txt"), "mine");
    put(place.path("mill-stand/laser/old.dxf"), "older");
    const auto asked = write_by_process(job, *plan, disk::utf8(place.folder()), false);
    EXPECT_TRUE(asked.exists);
    EXPECT_EQ(below(place.folder()), (std::vector<std::string>{"mill-stand/laser/old.dxf", "mill-stand/notes.txt"})) << "nothing without a yes";

    const auto end = write_by_process(job, *plan, disk::utf8(place.folder()), true);
    ASSERT_EQ(end.groups.size(), 4U);
    EXPECT_EQ(id_of(end.groups[1].problem), "process open contour");
    for (const std::size_t i : {0U, 2U, 3U})
        EXPECT_FALSE(end.groups[i].problem) << i;
    EXPECT_EQ(below(place.folder() / "mill-stand"), (std::vector<std::string>{"cut/cut-list.csv", "cut/plans.pdf", "electronics/wiring-list.csv",
                                                                            "laser/old.dxf", "notes.txt", "print/mill-stand.3mf"}));
    EXPECT_EQ(bytes_of(place.path("mill-stand/notes.txt")), "mine");
}

// R-FAB-003 C4: what HackCAD cannot make yet is listed with its files, and gets no folder.
TEST(process_export, a_group_without_a_maker) {
    const MillStand stand;
    const auto job = stand.job();
    auto makers = built_in_makers();
    makers.erase(ELECTRONICS);
    const auto plan = plan_by_process(job, makers);
    ASSERT_TRUE(plan);
    EXPECT_FALSE(plan->front().later) << "the cut list (R-WOOD-016 C6)";
    *job.plans = "%PDF drawn by the window";
    EXPECT_TRUE(plan->back().later);
    EXPECT_EQ(id_of(plan->back().problem), "process files later");
    ASSERT_EQ(plan->back().files.size(), 1U);
    Temporary place;
    const auto end = write_by_process(job, *plan, disk::utf8(place.folder()), false);
    EXPECT_TRUE(end.groups.back().files.empty());
    EXPECT_EQ(folders(place.folder() / "mill-stand"), (std::vector<std::string>{"cut", "laser", "print"}));
    EXPECT_EQ(bytes_of(place.path("mill-stand/cut/cut-list.csv")).rfind("Part,Quantity,Stock", 0), 0U);
    EXPECT_EQ(bytes_of(place.path("mill-stand/cut/plans.pdf")), *job.plans);
    EXPECT_EQ(stand.job(false).groups.size(), 3U) << "no wiring, no group for it";
}

// R-ELEC-031 C6: the wiring list is a file of its own.
TEST(process_export, the_wiring_list) {
    const MillStand stand;
    const auto job = stand.job();
    const auto plan = plan_by_process(job, built_in_makers());
    ASSERT_TRUE(plan);
    EXPECT_FALSE(plan->back().later || plan->back().problem);
    Temporary place;
    write_by_process(job, *plan, disk::utf8(place.folder()), false);
    EXPECT_EQ(bytes_of(place.path("mill-stand/electronics/wiring-list.csv")).rfind("From,To,Net", 0), 0U);
}

// R-WOOD-019 C5, R-FAB-003 C4: without the plans, nothing of the group is written.
TEST(process_export, cut_parts_need_their_plans) {
    const MillStand stand;
    const auto job = stand.job(false);
    const auto plan = plan_by_process(job, built_in_makers());
    ASSERT_TRUE(plan);
    Temporary place;
    const auto end = write_by_process(job, *plan, disk::utf8(place.folder()), false);
    EXPECT_EQ(id_of(end.groups.front().problem), "process not written");
    EXPECT_EQ(words_of(end.groups.front().problem, "reason"), "The plan set has no pages");
    EXPECT_EQ(folders(place.folder() / "mill-stand"), (std::vector<std::string>{"laser", "print"}));
}

// R-FAB-003 C3: a STEP file for each part, a DXF for each sheet, and the thickness as the name where no stock is chosen.
TEST(process_export, one_file_each) {
    Work work;
    for (int i = 1; i <= 5; ++i) {
        work.good(commands::part(i < 3 ? "Plate" : "Panel " + std::to_string(i)));
        work.good(commands::extrude("part-" + std::to_string(i), 100, 60, i < 3 ? 10 : 6));
    }
    work.good(made_as(R"("extrude-1","extrude-2")", "cnc"));
    work.good(made_as(R"("extrude-3","extrude-4","extrude-5")", "laser"));
    work.good(use_sheet("1/8 in acrylic", R"("part-3","part-4")"));
    const auto built = *eval::evaluate(eval::plan_of(work.model()), {.cache = work.cache});
    const auto job = take_by_process(std::make_shared<const core::Model>(work.model()), &built, "a/b", *find_quality("draft"), Slicer::prusa);
    const auto plan = plan_by_process(job, built_in_makers());
    ASSERT_TRUE(plan);
    Temporary place;
    EXPECT_FALSE(write_by_process(job, *plan, disk::utf8(place.folder()), false).exists);
    EXPECT_EQ(below(place.folder()),
              (std::vector<std::string>{"a-b/cnc/Plate-2.step", "a-b/cnc/Plate.step", "a-b/laser/1-8 in acrylic.dxf", "a-b/laser/6 mm sheet.dxf"}));
    const auto dxf = bytes_of(place.path("a-b/laser/1-8 in acrylic.dxf"));
    EXPECT_NE(dxf.find("205"), std::string::npos) << "the second part lies 5 mm beside the first";
}

// R-FAB-003 C3, C6: as often as the parts are placed: the sheet has each copy, and what is not placed is said.
TEST(process_export, as_often_as_placed) {
    Work work;
    for (const char *name : {"Window", "Lid", "Shelf", "Spare"})
        work.good(commands::part(name));
    for (int i = 1; i <= 4; ++i)
        work.good(commands::extrude("part-" + std::to_string(i), 100, 60, 6));
    work.good(made_as(R"("extrude-1","extrude-2")", "laser"));
    work.good(made_as(R"("extrude-3","extrude-4")", "cut"));
    for (const char *part : {"part-1", "part-1", "part-1", "part-3", "part-3"})
        work.good(commands::make("insert_instance", R"({"part":")" + std::string(part) + "\"}"));
    const auto built = *eval::evaluate(eval::plan_of(work.model()), {.cache = work.cache});
    const auto job = take_by_process(std::make_shared<const core::Model>(work.model()), &built, "box", *find_quality("draft"), Slicer::prusa);
    std::map<std::string, std::pair<std::size_t, bool>> counts;
    for (const auto &group : job.groups)
        for (const auto &body : group.bodies)
            counts[body.source.name] = {body.count, body.not_placed};
    EXPECT_EQ(counts, (std::map<std::string, std::pair<std::size_t, bool>>{{"Window", {3, false}}, {"Lid", {1, true}}, {"Shelf", {2, false}}, {"Spare", {0, true}}}));
    const auto plan = plan_by_process(job, built_in_makers());
    ASSERT_TRUE(plan);
    fits(to_json(job, *plan), "process_export");
    Temporary place;
    EXPECT_FALSE(write_by_process(job, *plan, disk::utf8(place.folder()), false).exists);
    EXPECT_EQ(count_of(bytes_of(place.path("box/laser/6 mm sheet.dxf")), "\nLINE\r\n"), 16U) << "three windows and the lid";
}

// R-FAB-003 C4: a body that failed keeps only its group from being written; and a place that cannot be written is told.
TEST(process_export, reasons) {
    const MillStand stand;
    auto job = stand.job();
    job.groups[2].bodies[1].source.solid = nullptr;
    job.groups[2].bodies[1].source.problem = "The step fillet-1 failed.";
    const auto plan = plan_by_process(job, built_in_makers());
    ASSERT_TRUE(plan);
    EXPECT_EQ(id_of(plan->at(2).problem), "process body not ready");
    EXPECT_EQ(words_of(plan->at(2).problem, "reason"), "The step fillet-1 failed.");
    EXPECT_FALSE(plan->at(1).problem);

    Temporary place;
    put(place.path("mill-stand"), "a file where the folder should be");
    const auto end = write_by_process(job, *plan, disk::utf8(place.folder()), true);
    EXPECT_EQ(id_of(end.groups[1].problem), "process not written");
    EXPECT_EQ(bytes_of(place.path("mill-stand")), "a file where the folder should be");

    EXPECT_FALSE(plan_by_process(job, built_in_makers(), [] { return true; }));
    Temporary other;
    const auto stopped = write_by_process(job, *plan, disk::utf8(other.folder()), false, [] { return true; });
    EXPECT_TRUE(stopped.stopped);
    EXPECT_TRUE(other.names().empty());
}

// R-FAB-003 C2, C5, C6 through the C interface: planned, asked, written.
TEST(process_export, through_the_interface) {
    const std::unique_ptr<hc_context, decltype(&hc_destroy)> context{hc_create(), &hc_destroy};
    for (const auto &command : {commands::part("Clip"), commands::extrude("part-1", 20, 20, 5), commands::part("Window"),
                                commands::extrude("part-2", 60, 40, 3), made_as(R"("extrude-2")", "laser")})
        ASSERT_EQ(hc_execute(context.get(), command.c_str(), nullptr), HC_OK) << hc_last_error();
    ASSERT_EQ(hc_wait_rebuild(context.get(), 60000), HC_OK) << hc_last_error();
    hc_process_export *taken = nullptr;
    EXPECT_EQ(hc_take_process_export(context.get(), R"({"project":"box"})", &taken), HC_BAD_ARGUMENT);
    ASSERT_EQ(hc_take_process_export(context.get(), R"({"project":"box","quality":"draft"})", &taken), HC_OK) << hc_last_error();
    const std::unique_ptr<hc_process_export, decltype(&hc_free_process_export)> owned{taken, &hc_free_process_export};
    const char *text = nullptr;
    Temporary place;
    const auto options = [&](const char *existing) {
        return R"({"folder":)" + json::write(json::Value{disk::utf8(place.folder())}) + R"(,"existing":")" + existing + "\"}";
    };
    EXPECT_EQ(hc_plan_process_export(taken, [](void *) { return 1; }, nullptr, &text), HC_STOPPED);
    ASSERT_EQ(hc_plan_process_export(taken, nullptr, nullptr, &text), HC_OK) << hc_last_error();
    const auto planned = *json::parse(text);
    fits(planned, "process_export");
    EXPECT_EQ(planned.member("groups")->as<json::Array>()->size(), 2U);
    EXPECT_TRUE(place.names().empty());
    ASSERT_EQ(hc_write_process_export(taken, options("ask").c_str(), nullptr, nullptr, &text), HC_OK) << hc_last_error();
    fits(*json::parse(text), "process_export");
    EXPECT_EQ(below(place.folder()), (std::vector<std::string>{"box/laser/3 mm sheet.dxf", "box/print/box.3mf"}));
    EXPECT_EQ(hc_write_process_export(taken, options("ask").c_str(), nullptr, nullptr, &text), HC_BAD_FILE);
    EXPECT_EQ(hc_write_process_export(taken, options("replace").c_str(), nullptr, nullptr, &text), HC_OK) << hc_last_error();
}
