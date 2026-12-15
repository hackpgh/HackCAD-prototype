// Formulas that go very deep and very long chains of parameters, on a small stack (R-PRM-001 C10, C11, R-PRM-003 C8, C9).
#include "core/files.h"
#include "core/params/parameters.h"

#include "params_fixtures.h"
#include "small_stack.h"
#include "temporary.h"

using namespace params_fixtures;
namespace params = core::params;
using params::Kind;

namespace {

constexpr std::size_t MANY = 20000; // brackets, signs or terms
constexpr int LONG = 5000;          // parameters in a chain

// `text` so many times.
std::string times(std::size_t count, std::string_view text) {
    std::string result;
    for (std::size_t i = 0; i < count; ++i)
        result += text;
    return result;
}

// A value, or a reason and its place, as text.
std::string said(const params::Result &result) {
    if (const auto *problem = std::get_if<params::Problem>(&result))
        return problem->reason + " @ " + std::to_string(problem->position);
    return std::to_string(std::get<params::Quantity>(result).value);
}

// What a formula without names gives on a small stack.
std::string evaluated(const std::string &formula) {
    std::string result;
    on_small_stack([&] { result = said(params::evaluate(formula, core::Units::mm, nullptr)); });
    return result;
}

void append(core::Model &model, const std::string &name, const std::string &formula) {
    core::Parameter parameter{"parameter-" + std::to_string(++model.last_numbers["parameter"]), name, formula, Kind::number,
                              core::Units::mm, "document", ""};
    model.parameters.push_back(std::make_shared<const core::Parameter>(std::move(parameter)));
}

// c0 uses c1, which uses c2 and so on; the last one has the formula `end`.
core::Model chain(const std::string &end) {
    core::Model model;
    for (int i = 0; i < LONG; ++i)
        append(model, "c" + std::to_string(i), i + 1 < LONG ? "c" + std::to_string(i + 1) + " + 1" : end);
    return model;
}

// What a project file with such a model opens as, read on a small stack.
core::Model opened(const core::Model &model) {
    const Temporary temporary;
    const auto path = temporary.path("deep.hackcad");
    put(path, core::pack(model, nullptr));
    const auto bytes = bytes_of(path);
    core::Model result;
    on_small_stack([&] {
        auto read = core::open_bytes(bytes, path);
        if (auto *project = std::get_if<core::Project>(&read))
            result = std::move(project->model);
    });
    return result;
}

const std::string BRACKETS = "This has more than 100 brackets inside each other @ ";
const std::string SIGNS = "This has more than 100 signs in a row @ ";

} // namespace

// R-PRM-001 TC-6
TEST(params_deep, too_many_brackets_or_signs_are_refused) {
    EXPECT_EQ(evaluated(times(MANY, "(")), BRACKETS + "101");
    EXPECT_EQ(evaluated(times(MANY, "(") + "1" + times(MANY, ")")), BRACKETS + "101");
    EXPECT_EQ(evaluated(times(MANY, "-") + "1"), SIGNS + "101");
    EXPECT_EQ(evaluated(times(MANY, "-(") + "1" + times(MANY, ")")), BRACKETS + "202");
    EXPECT_EQ(evaluated("2 " + times(MANY, "+")), SIGNS + "104") << "the first + adds";
}

// R-PRM-001 TC-6
TEST(params_deep, up_to_the_limit_they_count) {
    EXPECT_EQ(evaluated(times(100, "(") + "1" + times(100, ")")), "1.000000");
    EXPECT_EQ(evaluated(times(101, "(") + "1" + times(101, ")")), BRACKETS + "101");
    EXPECT_EQ(evaluated(times(100, "-") + "3"), "3.000000");
    EXPECT_EQ(evaluated(times(99, "-") + "3"), "-3.000000");
    EXPECT_EQ(evaluated(times(100, "1 + -(") + "1" + times(100, ")")), "1.000000") << "with a sum in each";
    EXPECT_EQ(evaluated("--yes"), "This calculates with yes or no @ 2");
    // Brackets beside each other are not inside each other.
    EXPECT_EQ(evaluated("0" + times(MANY, " + (1)")), "20000.000000");
}

// R-PRM-001 TC-6
TEST(params_deep, long_formulas_are_worked_out) {
    const auto sum = "1" + times(MANY - 1, "+1");
    EXPECT_EQ(evaluated(sum), "20000.000000");
    EXPECT_EQ(evaluated("1" + times(MANY - 1, "*1")), "1.000000");
    const auto names = "a" + times(MANY - 1, "+a");
    on_small_stack([&] {
        EXPECT_EQ(params::replace_names(names, [](const std::string &) { return "1"; }), sum);
        EXPECT_EQ(params::names_in(names), std::vector<std::string>{"a"});
        EXPECT_EQ(params::plain_numbers(sum).size(), MANY);
    });
}

// R-PRM-001 TC-6
TEST(params_deep, a_command_is_refused_and_changes_nothing) {
    core::Document document;
    run(document, add("wall", "2", "length"));
    const auto before = document.snapshot();
    const auto command = edit(id_of(document, "wall"), times(MANY, "(") + "1" + times(MANY, ")"));
    std::string reason;
    on_small_stack([&] { reason = refusal(document, command); });
    EXPECT_EQ(reason, "This has more than 100 brackets inside each other");
    EXPECT_EQ(before, document.snapshot());
}

// R-PRM-001 TC-6
TEST(params_deep, a_project_file_with_one_opens) {
    const auto deep = times(MANY, "(") + "1" + times(MANY, ")");
    core::Model model;
    append(model, "deep", deep);
    append(model, "signs", times(MANY, "-") + "1");
    append(model, "sum", "1" + times(MANY - 1, "+1"));
    append(model, "uses", "deep + 1");
    append(model, "fine", "2 + 3");
    const auto again = opened(model);
    ASSERT_EQ(again.parameters.size(), 5u);
    EXPECT_EQ(again.parameters[0]->formula, deep) << "what was typed is kept";
    EXPECT_EQ(said(again.parameters[0]->value), BRACKETS + "101");
    EXPECT_EQ(said(again.parameters[1]->value), SIGNS + "101");
    EXPECT_EQ(said(again.parameters[2]->value), "20000.000000");
    EXPECT_EQ(said(again.parameters[3]->value), BRACKETS + "1");
    EXPECT_EQ(said(again.parameters[4]->value), "5.000000");
}

// R-PRM-003 TC-6
TEST(params_deep, a_long_chain_is_worked_out) {
    auto model = opened(chain("1"));
    ASSERT_EQ(model.parameters.size(), static_cast<std::size_t>(LONG));
    EXPECT_EQ(said(model.parameters.front()->value), "5000.000000");
    std::vector<std::string> order;
    on_small_stack([&] { order = params::settle(model, {model.parameters.back()->id}); });
    ASSERT_EQ(order.size(), static_cast<std::size_t>(LONG));
    EXPECT_EQ(order.front(), "c4999");
    EXPECT_EQ(order.back(), "c0");
}

// R-PRM-003 TC-6
TEST(params_deep, a_long_loop_is_named_in_short) {
    const std::string arrow = " \xE2\x86\x92 ", dots = "\xE2\x80\xA6";
    const auto model = opened(chain("c0"));
    ASSERT_EQ(model.parameters.size(), static_cast<std::size_t>(LONG));
    EXPECT_EQ(said(model.parameters.back()->value), "This goes round in a circle: c0" + arrow + "c1" + arrow + "c2" + arrow +
                                                        "c3" + arrow + "c4" + arrow + "c5" + arrow + "c6" + arrow + "c7" + arrow +
                                                        "c8" + arrow + "c9" + arrow + dots + " 4989 more " + dots + arrow +
                                                        "c4999" + arrow + "c0 @ 1");
    for (const auto &parameter : model.parameters)
        ASSERT_TRUE(std::holds_alternative<params::Problem>(parameter->value)) << parameter->name;
    // One of 20 names is written in full.
    std::vector<std::string> names(20, "x");
    names.push_back("x");
    EXPECT_EQ(params::loop_text(names), "This goes round in a circle: x" + times(20, arrow + "x"));
}
