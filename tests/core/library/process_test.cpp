// The process of a body (R-FAB-001): where it comes from, how it is changed and kept; and the one rule for which bodies count in
// what is made (R-FAB-002), in the files, the plates and the parts list.
#include "core/exchange/references.h"
#include "core/kernel/measure.h"
#include "core/library/insert_commands.h"
#include "core/library/parts_list.h"
#include "core/library/publish.h"
#include "core/print/process.h"
#include "core/session.h"
#include "hackcad/hc_api.h"

#include <map>
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "../commands.h"
#include "../temporary.h"
#include "insert_work.h"

namespace {

using namespace insert_work;
using core::print::Output;

std::string set_process(const std::string &bodies, const std::string &process) {
    return commands::make("set_process", R"({"bodies":[)" + bodies + R"(],"process":")" + process + "\"}");
}

// The process of each body that is not part of another.
std::map<std::string, std::string> processes(const core::Model &model) {
    std::map<std::string, std::string> result;
    const auto plan = eval::plan_of(model);
    for (const auto &body : plan.bodies)
        if (body.merged_into.empty())
            result.emplace(body.id, core::print::process_of(model, plan, body));
    return result;
}

std::vector<std::string> counted(const core::Model &model, Output output) {
    std::vector<std::string> result;
    for (const auto &body : core::print::bodies_for(model, output))
        result.push_back(body.id);
    return result;
}

void run(core::Session &session, const std::string &command) {
    const auto done = session.execute(command);
    const auto *refusal = std::get_if<core::Refusal>(&done);
    ASSERT_EQ(refusal, nullptr) << command << ": " << refusal->reason;
}

core::Session of_type(const std::string &type) {
    core::Model model;
    model.type = model.based_on = type;
    return core::Session(core::Project{std::move(model), nullptr});
}

std::string file_without(const std::string &text, const std::string &owner) {
    auto file = *json::parse(text);
    auto &metadata = std::get<Object>(at(file, "metadata").content);
    metadata.erase("bought");
    metadata.erase("process");
    if (!owner.empty())
        metadata.insert_or_assign("owner", insert_work::text(owner));
    return json::write(file);
}

const std::vector<std::string> SEVEN{"print", "cut", "laser", "cnc", "cast", "bought", "ref"};

} // namespace

// R-FAB-001 TC-1 (C1, C2, C3)
TEST(body_process, where_it_comes_from) {
    const std::vector<std::pair<std::string, std::string>> usual{{"woodworking", "cut"}, {"print3d", "print"}, {"electronics", "print"}, {"machining", "cnc"}};
    for (const auto &[type, process] : usual) {
        auto session = of_type(type);
        run(session, commands::part("Box"));
        run(session, commands::extrude("part-1", 20, 20, 20));
        EXPECT_EQ(processes(*session.document().snapshot()).at("extrude-1"), process) << type;
    }
    Work work;
    bracket(work);
    ASSERT_EQ(work.insert(builtin("socket-head-cap-screw-metric").text, R"("size":"M3 × 10","as":"part",)" + place(0, 0, 50)), "ok");
    ASSERT_EQ(work.insert(builtin("shapeoko-3-xl").text, R"("as":"reference",)" + place(0, 0, -500)), "ok");
    ASSERT_EQ(work.insert(gear(), R"("as":"part",)" + place(200, 0, 0)), "ok");
    ASSERT_EQ(work.insert(builtin("smooth-rod-8").text, R"("as":"part",)" + place(300, 0, 0)), "ok");
    const std::map<std::string, std::string> expected{
        {"extrude-1", "print"}, {"library_part-1", "bought"}, {"library_part-2", "ref"}, {"library_part-3", "print"}, {"library_part-4", "cut"}};
    EXPECT_EQ(processes(work.model()), expected);
}

// R-FAB-001 C3: an entry that does not say is bought; what a member published from a project is not.
TEST(body_process, a_library_part_that_does_not_say) {
    Work work;
    ASSERT_EQ(work.insert(file_without(gear(), ""), R"("as":"part",)" + place(0, 0, 0)), "ok");
    EXPECT_EQ(processes(work.model()).at("library_part-1"), "bought");
    Work own;
    ASSERT_EQ(own.insert(file_without(gear(), "Ada"), R"("as":"part",)" + place(0, 0, 0)), "ok");
    EXPECT_EQ(processes(own.model()).at("library_part-1"), "print");
}

// R-FAB-001 TC-2 (C4, C5)
TEST(body_process, changes_and_copies) {
    core::Session session;
    for (int i = 1; i <= 3; ++i) {
        run(session, commands::part("Part"));
        run(session, commands::extrude("part-" + std::to_string(i), 60, 40, 10));
    }
    const auto all = set_process(R"("extrude-1","extrude-2","extrude-3")", "laser");
    run(session, all);
    run(session, commands::make("add_split", R"({"part":"part-1","body":"extrude-1","plane":"right","offset":10})"));
    run(session, commands::make("add_pattern", R"({"part":"part-2","body":"extrude-2","items":"body","kind":"linear","direction1":[1,0,0],"count1":4,"spacing1":100})"));
    run(session, commands::make("set_type", R"({"type":"woodworking","basedOn":"woodworking","toolSets":[]})"));
    Temporary folder;
    ASSERT_FALSE(session.save(folder.path("a.hackcad")));
    auto opened = core::Session::open(folder.path("a.hackcad"), {}, {});
    const auto *again = std::get_if<std::unique_ptr<core::Session>>(&opened);
    ASSERT_NE(again, nullptr);
    const std::map<std::string, std::string> laser{{"extrude-1", "laser"}, {"split-1", "laser"}, {"extrude-2", "laser"}, {"extrude-3", "laser"}};
    EXPECT_EQ(processes(*(*again)->document().snapshot()), laser);

    core::Session fresh;
    for (int i = 1; i <= 3; ++i) {
        run(fresh, commands::part("Part"));
        run(fresh, commands::extrude("part-" + std::to_string(i), 60, 40, 10));
    }
    run(fresh, all);
    EXPECT_EQ(processes(*fresh.document().snapshot()).at("extrude-2"), "laser");
    fresh.undo();
    for (const auto &[id, process] : processes(*fresh.document().snapshot()))
        EXPECT_EQ(process, "print") << id;
}

// R-FAB-001 C4, C5: a piece is a body of its own after the split, and a body behind the rollback bar keeps its process as well.
TEST(body_process, pieces_and_hidden_steps_keep_theirs) {
    Work work;
    work.good(commands::part("Part"));
    work.good(commands::extrude("part-1", 60, 40, 10));
    work.good(commands::make("add_split", R"({"part":"part-1","body":"extrude-1","plane":"right","offset":10})"));
    work.good(set_process(R"("extrude-1")", "cnc"));
    EXPECT_EQ(processes(work.model()).at("split-1"), "print") << "only the piece that was selected";
    work.good(set_process(R"("split-1","extrude-1")", "cast"));
    work.good(commands::extrude("part-1", 10, 10, 10));
    work.good(commands::make("roll_back", R"({"part":"part-1","at":"split-1"})"));
    work.good(commands::make("set_type", R"({"type":"machining","basedOn":"machining","toolSets":[]})"));
    work.good(commands::make("roll_back", R"({"part":"part-1","at":"end"})"));
    const std::map<std::string, std::string> expected{{"extrude-1", "cast"}, {"split-1", "cast"}, {"extrude-2", "print"}};
    EXPECT_EQ(processes(work.model()), expected);
    work.good(commands::extrude("part-1", 5, 5, 5));
    EXPECT_EQ(processes(work.model()).at("extrude-3"), "cnc") << "a body made after the change starts with the new type's";
}

// What a member cannot choose: how a reference or a footprint is made.
TEST(body_process, a_reference_and_a_footprint_are_fixed) {
    Work work;
    bracket(work);
    ASSERT_EQ(work.insert(gear(), R"("as":"reference",)" + place(120, 0, 0)), "ok");
    ASSERT_EQ(work.insert(gear(), R"("as":"footprint","joint":)" + TOP + "," + place(40, 40, 6)), "ok");
    ASSERT_EQ(work.insert(nema17(), R"("as":"part",)" + place(200, 0, 0)), "ok");
    EXPECT_EQ(work.run(set_process(R"("extrude-1","library_part-1")", "cut")), "Gear is a reference: it is looked at, not made.");
    EXPECT_NE(work.run(set_process(R"("library_part-2")", "cut")).find("is inserted as a footprint: only its cuts are made."), std::string::npos);
    EXPECT_EQ(processes(work.model()).at("extrude-1"), "print");
    work.good(set_process(R"("library_part-3")", "print")); // one can also print a stand-in for a bought part
    EXPECT_EQ(processes(work.model()).at("library_part-3"), "print");
    work.good(set_process(R"("library_part-3")", "bought"));
    EXPECT_EQ(processes(work.model()).at("library_part-3"), "bought");
}

// R-FAB-002 C1 to C5: the rule itself.
TEST(body_process, which_outputs_a_process_is_in) {
    const std::vector<std::pair<Output, std::vector<std::string>>> expected{{Output::files, {"print", "cut", "laser", "cnc", "cast"}},
                                                                           {Output::cut_lists, {"cut"}},
                                                                           {Output::plates, {"print"}},
                                                                           {Output::checks, SEVEN},
                                                                           {Output::parts_list, {"print", "cut", "laser", "cnc", "cast", "bought"}}};
    for (const auto &[output, processes] : expected) {
        std::vector<std::string> in;
        for (const auto &process : SEVEN)
            if (core::print::counts(process, output))
                in.push_back(process);
        EXPECT_EQ(in, processes) << static_cast<int>(output);
    }
}

// R-FAB-002 TC-1 (C1, C2, C3, C5): one body of each process, the bought one from the library.
TEST(body_process, who_appears_where) {
    const std::unique_ptr<hc_context, decltype(&hc_destroy)> context{hc_create(), &hc_destroy};
    Work work;
    const auto both = [&](const std::string &command) {
        work.good(command);
        ASSERT_EQ(hc_execute(context.get(), command.c_str(), nullptr), HC_OK) << hc_last_error();
    };
    const std::vector<std::string> own{"print", "cut", "laser", "cnc", "cast", "ref"};
    for (std::size_t i = 1; i <= own.size(); ++i) {
        both(commands::part(own[i - 1]));
        both(commands::extrude("part-" + std::to_string(i), 20, 20, 5));
        both(set_process("\"extrude-" + std::to_string(i) + "\"", own[i - 1]));
    }
    both(commands::make("insert_part", R"({"file":)" + json::write(text(nema17())) + R"(,"as":"part",)" + place(200, 0, 0) + "}"));
    EXPECT_EQ(counted(work.model(), Output::files), (std::vector<std::string>{"extrude-1", "extrude-2", "extrude-3", "extrude-4", "extrude-5"}));
    EXPECT_EQ(counted(work.model(), Output::cut_lists), std::vector<std::string>{"extrude-2"});
    EXPECT_EQ(counted(work.model(), Output::plates), std::vector<std::string>{"extrude-1"});
    EXPECT_EQ(counted(work.model(), Output::parts_list),
              (std::vector<std::string>{"extrude-1", "extrude-2", "extrude-3", "extrude-4", "extrude-5", "library_part-1"}));
    EXPECT_EQ(core::exchange::left_out(work.model()), (std::vector<std::string>{"extrude-6", "library_part-1"}));

    ASSERT_EQ(hc_wait_rebuild(context.get(), 60000), HC_OK) << hc_last_error();
    const auto written = [&](const std::string &bodies) {
        hc_export *taken = nullptr;
        EXPECT_EQ(hc_take_export(context.get(), (R"({"quality":"draft",)" + bodies + "}").c_str(), &taken), HC_OK) << hc_last_error();
        const std::unique_ptr<hc_export, decltype(&hc_free_export)> owned{taken, &hc_free_export};
        const char *report = nullptr;
        EXPECT_EQ(hc_make_export(taken, nullptr, nullptr, &report), HC_OK) << hc_last_error();
        std::vector<std::string> ids;
        const auto read = json::parse(report);
        for (const auto &body : *read->member("bodies")->as<Array>())
            ids.push_back(*body.member("id")->as<std::string>());
        return ids;
    };
    EXPECT_EQ(written(R"("bodies":["extrude-1","extrude-2","extrude-3","extrude-4","extrude-5","extrude-6","library_part-1"])"),
              (std::vector<std::string>{"extrude-1", "extrude-2", "extrude-3", "extrude-4", "extrude-5"}));
    EXPECT_EQ(written(R"("bodies":["extrude-6"])"), std::vector<std::string>{"extrude-6"}) << "picked by hand";
    EXPECT_EQ(written(R"("parts":["part-6"])"), std::vector<std::string>{}) << "a part is not a body picked by hand";
}

// R-FAB-002 C3, C5: the parts list goes by the process that a member chose.
TEST(body_process, the_parts_list_follows_the_choice) {
    Work work;
    ASSERT_EQ(work.insert(nema17(), R"("as":"part",)" + place(0, 0, 0)), "ok");
    const auto row = [&] {
        const auto list = core::library_commands::parts_list(work.model());
        const auto &rows = *list.member("rows")->as<Array>();
        return rows.empty() ? std::string("none") : *rows[0].member("process")->as<std::string>() + (*rows[0].member("bought")->as<bool>() ? ", bought" : "");
    };
    EXPECT_EQ(row(), "bought, bought");
    work.good(set_process(R"("library_part-1")", "print"));
    EXPECT_EQ(row(), "print");
    work.good(set_process(R"("library_part-1")", "ref"));
    EXPECT_EQ(row(), "none");
}

// R-FAB-002 C4: a ref body counts in the checks, and measuring shows that the two share volume. TC-2 is in test_fit_test.cpp.
TEST(body_process, a_ref_body_still_collides) {
    constexpr double INCH = 25.4;
    Work work;
    work.good(commands::part("Saw"));
    work.good(commands::extrude("part-1", 17 * INCH, 16 * INCH, 15 * INCH));
    work.good(commands::part("Panel"));
    work.good(commands::extrude("part-2", 17.5 * INCH, 10 * INCH, 0.75 * INCH));
    work.good(set_process(R"("extrude-1")", "ref"));
    work.good(set_process(R"("extrude-2")", "cut"));
    EXPECT_EQ(counted(work.model(), Output::checks), (std::vector<std::string>{"extrude-1", "extrude-2"}));
    const auto met = kernel::between({.shape = work.shape("extrude-1"), .number = 1}, {.shape = work.shape("extrude-2"), .number = 1});
    ASSERT_TRUE(met);
    EXPECT_EQ(met->contact, kernel::Contact::overlapping);
}
