// The history of a part (R-HIST-008, R-HIST-009): the rollback bar, steps switched off, steps in another order, and what
// each step needs, through the commands and the view that the timeline uses.
#include "core/attach/attachment.h"
#include "core/eval/evaluator.h"
#include "core/eval/plan.h"
#include "core/history/history.h"
#include "core/json.h"
#include "core/model.h"
#include "core/schema.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"
#include "hackcad/hc_api.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "sketch_fixtures.h"

namespace {

// A part with a sketch, a block made from it and a push-pull of the top of the block: three steps, as a member makes them.
struct Work : commands::Work {
    mutable eval::Cache cache;

    std::string sketch(const sketch::Sketch &drawn) {
        const json::Value shapes{sketch::to_json(drawn)};
        return run(commands::make("add_sketch", R"({"part":"part-1","entities":)" + json::write(*shapes.member("entities")) +
                                                    R"(,"constraints":)" + json::write(*shapes.member("constraints")) + "}"));
    }
    std::string region(const std::string &id) const {
        const auto read = sketch::from_json(core::attach::feature_of(model(), id)->params);
        const auto found = sketch::regions(std::get<sketch::Sketch>(read)).list;
        return std::max_element(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.area < b.area; })->name;
    }
    std::string extrude(const std::string &sketch, double distance) {
        return run(commands::make("add_extrude", R"({"part":"part-1","sketch":")" + sketch + R"(","regions":[")" + region(sketch) +
                                                     R"("],"distance":)" + std::to_string(distance) + "}"));
    }
    std::string push_pull(double distance) {
        return run(commands::make("add_push_pull", R"({"faces":[{"feature":"extrude-1","path":")" + TOP + R"("}],"distance":)" +
                                                       std::to_string(distance) + "}"));
    }
    std::string roll_back(const std::string &at) { return run(commands::make("roll_back", R"({"part":"part-1","at":")" + at + "\"}")); }
    std::string suppress(const std::string &ids, bool off = true) {
        return run(commands::make("suppress_steps", R"({"features":[)" + ids + R"(],"suppressed":)" + (off ? "true" : "false") + "}"));
    }
    std::string move(const std::string &ids, const std::string &before = "") {
        return run(commands::make("move_steps", R"({"features":[)" + ids + "]" + (before.empty() ? "" : R"(,"before":")" + before + "\"") + "}"));
    }
    std::vector<std::string> order() const {
        std::vector<std::string> ids;
        for (const auto &feature : model().parts.front()->features)
            ids.push_back(feature->id);
        return ids;
    }
    std::vector<std::string> planned() const {
        std::vector<std::string> ids;
        for (const auto &body : eval::plan_of(model()).bodies)
            for (const auto &step : body.steps)
                ids.push_back(step.id);
        return ids;
    }
    eval::Results results() const { return *eval::evaluate(eval::plan_of(model()), {.cache = cache}); }
    // What became of the body of the block: its height, or why a step of it failed.
    std::string block() const {
        const auto all = results();
        const auto *body = all.body("extrude-1");
        if (!body)
            return "no body";
        for (const auto &step : body->steps)
            if (step.failure)
                return step.failure->reason;
        return body->solid ? std::to_string(static_cast<int>(kernel::measure(body->solid->shape)->high.z + 0.5)) : "no shape";
    }

    static inline const std::string TOP = "extrude-1/region(line-1,line-2,line-3,line-4)/end";
};

void three_steps(Work &work) {
    work.good(commands::part("Box"));
    ASSERT_EQ(work.sketch(fixtures::rectangle(0, 0, 40, 40)), "ok");
    ASSERT_EQ(work.extrude("sketch-1", 10), "ok");
    ASSERT_EQ(work.push_pull(5), "ok");
}

std::string saved(const Work &work) { return json::write(core::to_json(work.model())); }

} // namespace

// R-HIST-008 TC-1, V1: three steps, rolled back, a fourth inserted at the bar, back to the end; each move of the bar is undone alone.
TEST(history, roll_back_insert_and_return) {
    Work work;
    three_steps(work);
    EXPECT_EQ(work.block(), "15");
    ASSERT_EQ(work.roll_back("extrude-1"), "ok");
    EXPECT_EQ(core::history::built_count(*work.model().parts.front()), 2u);
    EXPECT_NE(saved(work).find(R"("historyMarker":2)"), std::string::npos) << "the bar is stored in the part";
    EXPECT_EQ(work.planned(), (std::vector<std::string>{"extrude-1"})) << "only the steps before the bar are built";
    EXPECT_EQ(work.block(), "10");
    ASSERT_EQ(work.sketch(fixtures::rectangle(50, 0, 10, 10)), "ok");
    EXPECT_EQ(work.order(), (std::vector<std::string>{"sketch-1", "extrude-1", "sketch-2", "push_pull-1"}));
    EXPECT_EQ(core::history::built_count(*work.model().parts.front()), 3u) << "the bar moves behind the new step";
    ASSERT_EQ(work.roll_back("end"), "ok");
    EXPECT_FALSE(work.model().parts.front()->marker);
    EXPECT_EQ(saved(work).find("historyMarker"), std::string::npos);
    EXPECT_EQ(work.block(), "15");
    ASSERT_TRUE(work.document.undo());
    EXPECT_EQ(core::history::built_count(*work.model().parts.front()), 3u);
    ASSERT_EQ(work.roll_back("start"), "ok");
    EXPECT_TRUE(work.planned().empty());
    EXPECT_EQ(work.roll_back("plane-9"), "`args.at` names no step of the part Box: plane-9");
}

// R-HIST-008 TC-2: a new step takes the next number never used for its tool, also after a delete and while rolled back.
TEST(history, numbers_are_not_used_again) {
    Work work;
    three_steps(work);
    work.good(commands::make("delete_feature", R"({"feature":"push_pull-1"})"));
    ASSERT_EQ(work.push_pull(3), "ok");
    EXPECT_EQ(work.order().back(), "push_pull-2");
    ASSERT_EQ(work.roll_back("sketch-1"), "ok");
    work.good(commands::make("delete_feature", R"({"feature":"extrude-1"})"));
    EXPECT_EQ(core::history::built_count(*work.model().parts.front()), 1u) << "the bar stays behind Sketch 1";
    ASSERT_EQ(work.extrude("sketch-1", 10), "ok");
    EXPECT_EQ(work.order(), (std::vector<std::string>{"sketch-1", "extrude-2", "push_pull-2"}));
}

// R-HIST-009 C1, C2, TC-1: a step does not go before what it needs, nor that behind it; the refusal names both and what is used.
TEST(history, moves_that_break_what_a_step_needs_are_refused) {
    Work work;
    three_steps(work);
    const auto needs = core::history::needs_of(work.model(), *work.model().parts.front());
    EXPECT_EQ(needs.at("extrude-1"), (std::vector<core::history::Need>{{"sketch-1", "sketch"}}));
    EXPECT_EQ(needs.at("push_pull-1"), (std::vector<core::history::Need>{{"extrude-1", "face"}}));
    const auto before = saved(work);
    EXPECT_EQ(work.move(R"("push_pull-1")", "extrude-1"), "Push-pull 1 needs a face made by Extrude 1");
    EXPECT_EQ(work.move(R"("extrude-1")"), "Push-pull 1 needs a face made by Extrude 1");
    EXPECT_EQ(work.move(R"("sketch-1")"), "Extrude 1 needs the sketch Sketch 1");
    EXPECT_EQ(saved(work), before) << "a refused move changes nothing";
    ASSERT_EQ(work.sketch(fixtures::rectangle(50, 0, 10, 10)), "ok");
    ASSERT_EQ(work.move(R"("sketch-2")", "sketch-1"), "ok");
    EXPECT_EQ(work.order(), (std::vector<std::string>{"sketch-2", "sketch-1", "extrude-1", "push_pull-1"}));
    ASSERT_EQ(work.move(R"("sketch-1","extrude-1")", "sketch-2"), "ok") << "several steps move as one";
    EXPECT_EQ(work.order(), (std::vector<std::string>{"sketch-1", "extrude-1", "sketch-2", "push_pull-1"}));
    ASSERT_TRUE(work.document.undo());
    EXPECT_EQ(work.order(), (std::vector<std::string>{"sketch-2", "sketch-1", "extrude-1", "push_pull-1"})) << "one undo step";
}

// R-HIST-009 V1: every pair of steps swapped once, and refused exactly when the list of what they need says so.
TEST(history, every_swap_agrees_with_the_needs) {
    Work work;
    three_steps(work);
    ASSERT_EQ(work.sketch(fixtures::rectangle(50, 0, 10, 10)), "ok");
    ASSERT_EQ(work.extrude("sketch-2", 4), "ok");
    const auto order = work.order();
    const auto needs = core::history::needs_of(work.model(), *work.model().parts.front());
    const auto uses = [&](const std::string &a, const std::string &b) {
        const auto &list = needs.at(a);
        return std::any_of(list.begin(), list.end(), [&](const auto &need) { return need.id == b; });
    };
    int refused = 0;
    for (std::size_t i = 0; i + 1 < order.size(); ++i)
        for (std::size_t j = i + 1; j < order.size(); ++j) {
            // j goes before i: refused when j needs i or any step between them.
            bool wrong = false;
            for (std::size_t k = i; k < j; ++k)
                wrong = wrong || uses(order[j], order[k]);
            const auto said = work.move("\"" + order[j] + "\"", order[i]);
            EXPECT_EQ(said != "ok", wrong) << order[j] << " before " << order[i] << ": " << said;
            refused += said != "ok";
            if (said == "ok")
                ASSERT_TRUE(work.document.undo());
            EXPECT_EQ(work.order(), order);
        }
    EXPECT_EQ(refused, 7);
}

// R-HIST-009 C3, C4, TC-2: a switched-off step keeps its settings, passes its input on, and says why what needs it is lost.
TEST(history, suppressed_steps) {
    Work work;
    three_steps(work);
    const auto params = json::write({work.model().parts.front()->features[2]->params});
    ASSERT_EQ(work.suppress(R"("push_pull-1")"), "ok");
    EXPECT_EQ(work.block(), "10");
    EXPECT_EQ(json::write({work.model().parts.front()->features[2]->params}), params) << "its settings are kept";
    EXPECT_NE(saved(work).find(R"("suppressed":true)"), std::string::npos);
    ASSERT_EQ(work.suppress(R"("push_pull-1")", false), "ok");
    EXPECT_EQ(work.block(), "15");
    ASSERT_EQ(work.suppress(R"("extrude-1","push_pull-1")"), "ok");
    ASSERT_TRUE(work.document.undo());
    EXPECT_FALSE(work.model().parts.front()->features[1]->suppressed) << "both in one undo step";
    ASSERT_EQ(work.suppress(R"("extrude-1")"), "ok");
    EXPECT_EQ(work.block(), "A face that it needs is not there any longer: Extrude 1 is suppressed.");
    ASSERT_EQ(work.suppress(R"("extrude-1")", false), "ok");
    ASSERT_EQ(work.suppress(R"("sketch-1")"), "ok");
    EXPECT_EQ(work.block(), "Sketch 1 is suppressed.");
    EXPECT_EQ(work.suppress(R"("sketch-9")"), "`args.feature` names no feature in this document: sketch-9");
}

// R-HIST-008 C3, C5: when steps move while rolled back, the bar stays behind the step it stood behind.
TEST(history, the_bar_follows_its_step) {
    Work work;
    three_steps(work);
    ASSERT_EQ(work.sketch(fixtures::rectangle(50, 0, 10, 10)), "ok");
    ASSERT_EQ(work.roll_back("extrude-1"), "ok");
    ASSERT_EQ(work.move(R"("sketch-2")", "sketch-1"), "ok");
    EXPECT_EQ(core::history::built_count(*work.model().parts.front()), 3u) << "Sketch 2 came before the bar";
    ASSERT_EQ(work.move(R"("sketch-2")"), "ok");
    EXPECT_EQ(core::history::built_count(*work.model().parts.front()), 2u);
    EXPECT_EQ(work.order(), (std::vector<std::string>{"sketch-1", "extrude-1", "push_pull-1", "sketch-2"}));
}

// The bar and the switch go through a file, and a bar beyond the steps is refused.
TEST(history, through_a_file) {
    Work work;
    three_steps(work);
    ASSERT_EQ(work.roll_back("extrude-1"), "ok");
    ASSERT_EQ(work.suppress(R"("extrude-1")"), "ok");
    const auto read = core::from_json(core::to_json(work.model()));
    ASSERT_TRUE(std::holds_alternative<core::Model>(read)) << std::get<core::Refusal>(read).reason;
    const auto &part = *std::get<core::Model>(read).parts.front();
    EXPECT_EQ(part.marker, 2u);
    EXPECT_TRUE(part.features[1]->suppressed);
    auto text = saved(work);
    text.replace(text.find(R"("historyMarker":2)"), 17, R"("historyMarker":3)");
    const auto wrong = core::from_json(json::parse(text).value());
    ASSERT_TRUE(std::holds_alternative<core::Refusal>(wrong));
    EXPECT_EQ(std::get<core::Refusal>(wrong).reason, "`historyMarker` of the part part-1 is not below the number of its features.");
}

// The view `history`: steps, bar, the value shown beside the name, free sketches and what each step needs; and history_move.
TEST(history, the_view) {
    const std::unique_ptr<hc_context, decltype(&hc_destroy)> context{hc_create(), &hc_destroy};
    const auto send = [&](const std::string &command) {
        return std::string(hc_execute(context.get(), command.c_str(), nullptr) == HC_OK ? "" : hc_last_error());
    };
    const auto read = [&](const char *view, const char *args) {
        const char *text = nullptr;
        EXPECT_EQ(hc_query(context.get(), view, args, &text), HC_OK) << hc_last_error();
        auto value = json::parse(text).value();
        const auto wrong = schema::check(value, *schema::definition(std::string("view:") + view));
        EXPECT_FALSE(wrong) << *wrong;
        return value;
    };
    ASSERT_EQ(send(commands::part("Box")), "");
    ASSERT_EQ(send(commands::make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})")), "");
    ASSERT_EQ(send(commands::make("draw_shape", R"({"feature":"sketch-1","shape":"rectangle","points":[[12,7],[52,37]],"values":[40,30]})")), "");
    ASSERT_EQ(send(commands::make("add_parameter", R"({"name":"h","formula":"12 mm"})")), "");
    ASSERT_EQ(send(commands::make("add_extrude", R"x({"part":"part-1","sketch":"sketch-1","regions":["region(line-1,line-2,line-3,line-4)"],"distance":"h"})x")), "");
    ASSERT_EQ(send(commands::make("roll_back", R"({"part":"part-1","at":"sketch-1"})")), "");
    const auto view = read("history", "{}");
    ASSERT_TRUE(view.member("parts")) << json::write(view);
    const auto &part = (*view.member("parts")->as<json::Array>())[0];
    EXPECT_EQ(*part.member("marker")->as<double>(), 1);
    const auto &steps = *part.member("steps")->as<json::Array>();
    ASSERT_EQ(steps.size(), 2u);
    ASSERT_TRUE(steps[0].member("free") && steps[1].member("value")) << json::write(view);
    EXPECT_TRUE(*steps[0].member("free")->as<bool>()) << "the rectangle has a size but no place";
    EXPECT_EQ(json::write(*steps[1].member("value")), R"({"formula":"h","mm":12,"name":"distance"})");
    EXPECT_EQ(json::write(*steps[1].member("needs")), R"([{"id":"sketch-1","what":"sketch"}])");
    const auto moved = read("history_move", R"({"features":["sketch-1"]})");
    EXPECT_EQ(json::write(moved), R"({"allowed":false,"reason":"Extrude 1 needs the sketch Sketch 1"})");
    EXPECT_EQ(json::write(read("history_move", R"({"features":["extrude-1"],"before":"sketch-1"})")),
              R"({"allowed":false,"reason":"Extrude 1 needs the sketch Sketch 1"})");
}
