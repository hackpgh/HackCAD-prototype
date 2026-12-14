// The document as text and as a file, as far as the C interface needs it before the .hackcad file.
#include "core/document.h"
#include "core/files.h"

#include <filesystem>
#include <fstream>

#include <gtest/gtest.h>

#include "commands.h"

namespace {

std::string reason(const std::variant<core::Model, core::Refusal> &result) {
    const auto *refusal = std::get_if<core::Refusal>(&result);
    return refusal ? refusal->reason : "";
}

// A document of one part with a feature, and places to put in mistakes.
std::string document(const std::string &numbers, const std::string &part, const std::string &feature,
                     const std::string &more = "") {
    return R"({"formatVersion":0,"lastNumbers":)" + numbers + R"(,"parts":[{"features":[{"id":")" + feature +
           R"(","name":"E","params":{"depth":2,"distance":0.1,"width":1e6},"type":"extrude"}],"id":")" + part +
           R"(","name":"P"}])" + more + "}";
}

const std::string NUMBERS = R"({"extrude":12,"part":3})";

} // namespace

TEST(model, text_reads_back_the_same) {
    const auto model = core::read(document(NUMBERS, "part-3", "extrude-7"));
    ASSERT_EQ(reason(model), "");
    const auto text = core::write(std::get<core::Model>(model));
    EXPECT_EQ(text, document(NUMBERS, "part-3", "extrude-7").replace(text.find("1000000"), 3, "1000000"));
    EXPECT_EQ(core::write(std::get<core::Model>(core::read(text))), text);
}

TEST(model, refuses_text_that_is_not_a_document) {
    const struct {
        std::string text;
        const char *named;
    } cases[] = {
        {"", "JSON"},
        {"[]", "object"},
        {"{}", "formatVersion"},
        {R"({"formatVersion":1,"lastNumbers":{},"parts":[]})", "formatVersion"},
        {document(NUMBERS, "part-3", "extrude-7", R"(,"drawings":[])"), "drawings"},
        {document(NUMBERS, "part-4", "extrude-7"), "part-4"},
        {document(NUMBERS, "part-0", "extrude-7"), "part-0"},
        {document(NUMBERS, "part-03", "extrude-7"), "part-03"},
        {document(NUMBERS, "part-", "extrude-7"), "part-"},
        {document(NUMBERS, "lid-1", "extrude-7"), "lid-1"},
        {document(NUMBERS, "part-1", "extrude-99999999999999999999"), "extrude-999"},
        {document(NUMBERS, "part-1", "extrude-x"), "extrude-x"},
        {document(R"({"part":3})", "part-1", "extrude-1"), "extrude-1"},
        {document(R"({"part":1.5,"extrude":1})", "part-1", "extrude-1"), "lastNumbers.part"},
        {R"({"formatVersion":0,"lastNumbers":{"part":1},"parts":[{"features":[],"id":"part-1","name":"P"},)"
         R"({"features":[],"id":"part-1","name":"Q"}]})",
         "twice"},
    };
    for (const auto &c : cases)
        EXPECT_NE(reason(core::read(c.text)).find(c.named), std::string::npos)
            << c.text << ": " << reason(core::read(c.text));
}

TEST(files, a_saved_document_opens_the_same) {
    core::Document first;
    for (const auto &command :
         {commands::part("Grundplatte \xC3\xA4 \\\" \\n"), commands::extrude("part-1", 1.1, 2, 3)})
        ASSERT_TRUE(std::holds_alternative<std::uint64_t>(first.execute(command))) << command;
    // A name that only works when the path is taken as UTF-8.
    const auto folder = std::filesystem::temp_directory_path().u8string();
    const auto path = std::string(folder.begin(), folder.end()) + "/hackcad_\xC3\xA4.json";
    const auto problem = core::save(*first.snapshot(), path);
    ASSERT_FALSE(problem) << problem->reason;
    const auto opened = core::open(path);
    std::filesystem::remove(std::u8string(path.begin(), path.end()));
    ASSERT_EQ(reason(opened), "");
    core::Document second(std::get<core::Model>(opened));
    EXPECT_EQ(core::write(*second.snapshot()), core::write(*first.snapshot()));
    EXPECT_EQ(second.events()[0].member("added")->as<json::Array>()->size(), 2u);
    EXPECT_FALSE(second.undo()) << "the undo list is not stored";
}

TEST(files, says_which_file_failed) {
    const auto folder = std::filesystem::temp_directory_path();
    const auto missing = (folder / "hackcad_no_such_folder" / "a.json").string();
    const auto damaged = (folder / "hackcad_damaged.json").string();
    std::ofstream(damaged) << "{";
    EXPECT_NE(reason(core::open(missing)).find(missing), std::string::npos);
    EXPECT_NE(reason(core::open(folder.string())).find(folder.string()), std::string::npos);
    EXPECT_NE(reason(core::open(damaged)).find(damaged), std::string::npos);
    const auto problem = core::save({}, missing);
    ASSERT_TRUE(problem);
    EXPECT_NE(problem->reason.find(missing), std::string::npos);
    std::filesystem::remove(damaged);
}
