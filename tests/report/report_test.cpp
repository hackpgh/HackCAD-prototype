// The text of a problem report (R-APP-012 TC-1, TC-2).
#include "report.h"

#include <gtest/gtest.h>

#include <cctype>
#include <string>

namespace {

report::Details windowsLaptop() {
    report::Details details;
    details.version = "0.1.0";
    details.build = "412";
    details.system = "Windows 11 23H2";
    details.graphics = "Intel UHD 620";
    details.driver = ""; // the driver did not say
    details.workspace = "Model";
    return details;
}

bool hasLine(const std::string &text, const std::string &line) {
    return ("\n" + text + "\n").find("\n" + line + "\n") != std::string::npos;
}

/** Whether an @ is followed by a letter or a digit, which GitHub would take for a mention. */
bool mentions(const std::string &text) {
    for (std::size_t at = text.find('@'); at != std::string::npos; at = text.find('@', at + 1))
        if (at + 1 < text.size() && std::isalnum(static_cast<unsigned char>(text[at + 1])))
            return true;
    return false;
}

} // namespace

TEST(report, is_the_same_text_each_time_and_begins_with_the_notes) {
    const report::Draft draft{"Fillet crashes", "Picked 3 edges.\nIt closed."};
    const auto first = report::build(draft, windowsLaptop());
    const auto second = report::build(draft, windowsLaptop());
    ASSERT_TRUE(first.report);
    ASSERT_TRUE(second.report);
    EXPECT_EQ(first.report->title, second.report->title);
    EXPECT_EQ(first.report->body, second.report->body);
    EXPECT_EQ(first.report->title, "Fillet crashes");
    EXPECT_EQ(first.report->body.rfind("Picked 3 edges.\nIt closed.", 0), 0u) << first.report->body;
    for (const auto *line : {"App: 0.1.0 (build 412)", "System: Windows 11 23H2", "Graphics: Intel UHD 620, driver unknown",
                             "Workspace: Model"})
        EXPECT_TRUE(hasLine(first.report->body, line)) << line << " is not in\n" << first.report->body;
}

TEST(report, says_unknown_for_each_missing_detail) {
    const auto built = report::build({"Crash", ""}, report::Details{});
    ASSERT_TRUE(built.report);
    for (const auto *line : {"App: unknown (build unknown)", "System: unknown", "Graphics: unknown, driver unknown",
                             "Workspace: unknown"})
        EXPECT_TRUE(hasLine(built.report->body, line)) << line;
}

TEST(report, refuses_a_title_without_text) {
    for (const auto *title : {"", "   ", "\t\n"}) {
        const auto built = report::build({title, "notes"}, windowsLaptop());
        EXPECT_FALSE(built.report) << '"' << title << '"';
        EXPECT_EQ(built.refusal, "Give the report a title");
    }
}

TEST(report, cuts_a_long_title_to_256_characters) {
    const auto built = report::build({std::string(300, 'x'), ""}, windowsLaptop());
    ASSERT_TRUE(built.report);
    EXPECT_EQ(built.report->title, std::string(256, 'x'));
    // characters, not bytes: an ö is two bytes
    std::string umlauts;
    for (int i = 0; i < 300; ++i)
        umlauts += "\xc3\xb6";
    const auto cut = report::build({umlauts, ""}, windowsLaptop());
    ASSERT_TRUE(cut.report);
    EXPECT_EQ(cut.report->title, umlauts.substr(0, 512));
}

TEST(report, mentions_nobody) {
    const auto built = report::build({"Ask @sam", "cc @hackpgh/admins and @9lives, mail me@example.org"}, windowsLaptop());
    ASSERT_TRUE(built.report);
    EXPECT_FALSE(mentions(built.report->title)) << built.report->title;
    EXPECT_FALSE(mentions(built.report->body)) << built.report->body;
    EXPECT_FALSE(mentions(report::preview(*built.report, "hackpgh/HackCAD-prototype")));
    EXPECT_NE(built.report->title.find("sam"), std::string::npos); // the name is still there to read
}

// The open project and the token are not inputs at all; the details that are can't carry them in either.
TEST(report, holds_no_path_project_or_token) {
    auto details = windowsLaptop();
    const auto built = report::build({"Fillet crashes", "Picked 3 edges."}, details);
    ASSERT_TRUE(built.report);
    const auto text = built.report->title + built.report->body + report::preview(*built.report, "hackpgh/HackCAD-prototype");
    for (const auto *secret : {"secret", "bracket", "/Users", "ghp_TEST"})
        EXPECT_EQ(text.find(secret), std::string::npos) << secret;
}

TEST(report, preview_is_the_report_with_its_label_and_repository) {
    const auto built = report::build({"Fillet crashes", "Picked 3 edges."}, windowsLaptop());
    ASSERT_TRUE(built.report);
    const auto preview = report::preview(*built.report, "hackpgh/HackCAD-prototype");
    EXPECT_EQ(preview.rfind(built.report->title + "\n\n" + built.report->body, 0), 0u) << preview;
    EXPECT_TRUE(hasLine(preview, "Label: tester-report")) << preview;
    EXPECT_TRUE(hasLine(preview, "Repository: hackpgh/HackCAD-prototype")) << preview;
    EXPECT_EQ(report::label, "tester-report");
}

TEST(report, knows_a_repository_name) {
    for (const auto *good : {"hackpgh/HackCAD-prototype", "example/tools", "a-b/c_d.e"})
        EXPECT_TRUE(report::isRepository(good)) << good;
    for (const auto *bad : {"nonsense", "", "/x", "x/", "a/b/c", "a b/c", "a/.", "-a/b", "a/b?x", "../etc"})
        EXPECT_FALSE(report::isRepository(bad)) << bad;
}
