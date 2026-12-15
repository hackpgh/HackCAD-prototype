/**
 * @file
 * The text of a tester's problem report (A-RPT-1 P1, R-APP-012). No Qt: a pure function of what it is given.
 */
#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace report {

/** The label that every report gets on GitHub. */
inline constexpr std::string_view label = "tester-report";
/** The longest title, in characters. */
inline constexpr std::size_t maxTitle = 256;

/** What the tester types. UTF-8. */
struct Draft {
    std::string title;
    std::string notes;
};

/** What the app says about itself; an empty one becomes "unknown". UTF-8. */
struct Details {
    std::string version;   ///< Such as "0.1.0".
    std::string build;     ///< The number of the automatic build.
    std::string system;    ///< The operating system and its version.
    std::string graphics;  ///< The graphics card.
    std::string driver;    ///< Its driver.
    std::string workspace; ///< The workspace on screen.
};

/** A report as it is sent: the title, and the text below it. */
struct Report {
    std::string title;
    std::string body;
};

/** A report, or why there is none. */
struct Built {
    std::optional<Report> report;
    std::string refusal; ///< Shown to the tester when there is no report.
};

/**
 * The report: the notes first, then a "System" section with one line per detail (R-APP-012 C1, C2). The title is cut to
 * maxTitle characters; an @ before a letter or digit no longer mentions anyone. The same input gives the same text.
 */
Built build(const Draft &draft, const Details &details);

/** All that will be posted, as the tester sees it before sending: the report, its label and the repository. */
std::string preview(const Report &report, std::string_view repository);

/** Whether the text is a GitHub repository in the form owner/name. */
bool isRepository(std::string_view text);

} // namespace report
