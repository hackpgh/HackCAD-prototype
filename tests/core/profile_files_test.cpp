// The profiles that are kept by their ID (A-PROF-1): cutting profiles, saws and printers. What faulty, doubled and replacing
// files give, whole: the entries, their order, their owners, their files and the reasons.
#include "core/cutting/profile.h"
#include "core/printers.h"
#include "core/saws/profile.h"

#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

namespace {

using Lines = std::vector<std::string>;

core::ProfileFile file(std::string name, std::string text) { return {.name = std::move(name), .text = std::move(text)}; }

std::string cut(const std::string &id, const std::string &name) {
    return R"({"id":")" + id + R"(","name":")" + name +
           R"(","format":"dxf","kerf":0.1,"layers":{"cut":{"name":"A","colour":"#FF0000","width":0.01},)"
           R"("score":{"name":"B","colour":"#0000FF","width":0.01},"engrave":{"name":"C","colour":"#000000","width":0.01}}})";
}

std::string saw(const std::string &id, const std::string &name) {
    return R"({"id":")" + id + R"(","name":")" + name + R"(","kerf":2,"keepGrain":true})";
}

std::string printer(const std::string &id, const std::string &name) {
    return R"({"id":")" + id + R"(","name":")" + name +
           R"(","build_volume":{"x":1,"y":1,"z":1},"nozzle":0.4,"slots":1,"clearances":{"press":0,"slip":0.1,"run":0.2,"hinge":0.3,"clear":0.4}})";
}

// The files of one layer: a new ID, one that replaces `known`, both again, a faulty file, and a good one after a faulty one
// with its ID.
std::vector<core::ProfileFile> layer(std::string (*text)(const std::string &, const std::string &), const std::string &known) {
    return {file("a.json", text("zed", "Zed")),     file("b.json", text(known, "Replaced")), file("c.json", text("zed", "Zed again")),
            file("d.json", text(known, "Again")),   file("e.json", "{"),                     file("f.json", R"({"id":"late"})"),
            file("g.json", text("late", "Late"))};
}

Lines faults(const std::vector<core::FaultyFile> &faulty) {
    Lines result;
    for (const auto &one : faulty)
        result.push_back(one.file + ": " + one.reason);
    return result;
}

} // namespace

TEST(profile_files, cutting_profiles) {
    const auto all = core::cutting::make_cut_profiles(layer(cut, "hackpgh-laser"));
    Lines entries;
    for (const auto &one : all.profiles)
        entries.push_back(one.id + "|" + one.name + "|" + (one.space ? "space" : "builtIn") + "|" + one.file);
    EXPECT_EQ(entries, (Lines{"hackpgh-laser|Replaced|space|b.json", "plain|Plain|builtIn|", "zed|Zed|space|a.json", "late|Late|space|g.json"}));
    EXPECT_EQ(faults(all.faulty), (Lines{"c.json: `id` is zed, which a.json has too.", "d.json: `id` is hackpgh-laser, which b.json has too.",
                                         "e.json: The text is not complete JSON.", "f.json: `name` is missing."}));
}

TEST(profile_files, saws) {
    const auto all = core::saws::make_saw_profiles(layer(saw, "table-saw"));
    Lines entries;
    for (const auto &one : all.profiles)
        entries.push_back(one.id + "|" + one.name + "|" + (one.space ? "space" : "builtIn") + "|" + one.file);
    EXPECT_EQ(entries, (Lines{"table-saw|Replaced|space|b.json", "zed|Zed|space|a.json", "late|Late|space|g.json"}));
    EXPECT_EQ(faults(all.faulty), (Lines{"c.json: `id` is zed, which a.json has too.", "d.json: `id` is table-saw, which b.json has too.",
                                         "e.json: The text is not complete JSON.", "f.json: `name` is missing."}));
}

// A printer has two layers; the same ID in both is no fault.
TEST(profile_files, printers) {
    const auto all = core::make_printers(layer(printer, "prusa-mk4"), {file("h.json", printer("zed", "Mine")), file("i.json", printer("zed", "Mine too")),
                                                                        file("j.json", printer("own", "Own"))});
    Lines entries;
    for (const auto &one : all.printers) {
        const auto *owner = one.owner == core::PrinterOwner::space ? "space" : one.owner == core::PrinterOwner::member ? "member" : "builtIn";
        entries.push_back(one.id + "|" + one.name + "|" + owner + "|" + one.file);
    }
    EXPECT_EQ(entries, (Lines{"prusa-mk4|Replaced|space|b.json", "bambu-p1s-ams|Bambu P1S + AMS|builtIn|", "zed|Mine|member|h.json",
                              "late|Late|space|g.json", "own|Own|member|j.json"}));
    EXPECT_EQ(faults(all.faulty), (Lines{"c.json: `id` is zed, which a.json has too.", "d.json: `id` is prusa-mk4, which b.json has too.",
                                         "e.json: The text is not complete JSON.", "f.json: `name` is missing or not a text.",
                                         "i.json: `id` is zed, which h.json has too."}));
}
