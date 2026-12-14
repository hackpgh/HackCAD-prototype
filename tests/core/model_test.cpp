// The text of a document.
#include "core/model.h"

#include <gtest/gtest.h>

namespace {

std::string reason(const std::variant<core::Model, core::Refusal> &result) {
    const auto *refusal = std::get_if<core::Refusal>(&result);
    return refusal ? refusal->reason : "";
}

// A document of one part with a feature, and places to put in mistakes.
std::string document(const std::string &numbers, const std::string &part, const std::string &feature,
                     const std::string &more = "") {
    return R"({"lastNumbers":)" + numbers + R"(,"parts":[{"features":[{"id":")" + feature +
           R"(","name":"E","params":{"depth":2,"distance":0.1,"width":1e6},"type":"extrude"}],"id":")" + part +
           R"(","name":"P"}])" + more + "}";
}

const std::string NUMBERS = R"({"extrude":12,"part":3})";

} // namespace

TEST(model, text_reads_back_the_same) {
    const auto model = core::read(document(NUMBERS, "part-3", "extrude-7"));
    ASSERT_EQ(reason(model), "");
    const auto text = core::write(std::get<core::Model>(model));
    auto expected = document(NUMBERS, "part-3", "extrude-7");
    EXPECT_EQ(json::write(*json::parse(text)), expected.replace(expected.find("1e6"), 3, "1000000"));
    EXPECT_EQ(core::write(std::get<core::Model>(core::read(text))), text);
}

TEST(model, refuses_text_that_is_not_a_document) {
    const struct {
        std::string text;
        const char *named;
    } cases[] = {
        {"", "JSON"},
        {"[]", "object"},
        {"{}", "lastNumbers"},
        {R"({"lastNumbers":{"part":"x"},"parts":[]})", "lastNumbers.part"},
        {document(NUMBERS, "part-4", "extrude-7"), "part-4"},
        {document(NUMBERS, "part-0", "extrude-7"), "part-0"},
        {document(NUMBERS, "part-03", "extrude-7"), "part-03"},
        {document(NUMBERS, "part-", "extrude-7"), "part-"},
        {document(NUMBERS, "lid-1", "extrude-7"), "lid-1"},
        {document(NUMBERS, "part-1", "extrude-99999999999999999999"), "extrude-999"},
        {document(NUMBERS, "part-1", "extrude-x"), "extrude-x"},
        {document(R"({"part":3})", "part-1", "extrude-1"), "extrude-1"},
        {document(R"({"part":1.5,"extrude":1})", "part-1", "extrude-1"), "lastNumbers.part"},
        {R"({"lastNumbers":{"part":1},"parts":[{"features":[],"id":"part-1","name":"P"},)"
         R"({"features":[],"id":"part-1","name":"Q"}]})",
         "twice"},
    };
    for (const auto &c : cases)
        EXPECT_NE(reason(core::read(c.text)).find(c.named), std::string::npos)
            << c.text << ": " << reason(core::read(c.text));
}
