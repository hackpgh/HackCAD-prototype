#include "report.h"

#include <cctype>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace {

bool isAlnum(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }

/** The text without white space at either end. */
std::string trimmed(std::string_view text) {
    const auto space = [](char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; };
    while (!text.empty() && space(text.front()))
        text.remove_prefix(1);
    while (!text.empty() && space(text.back()))
        text.remove_suffix(1);
    return std::string(text);
}

/** The first characters of UTF-8 text, never half a character. */
std::string firstCharacters(const std::string &text, std::size_t count) {
    std::size_t at = 0;
    for (std::size_t characters = 0; at < text.size() && characters < count; ++characters)
        do
            ++at;
        while (at < text.size() && (static_cast<unsigned char>(text[at]) & 0xC0) == 0x80);
    return text.substr(0, at);
}

/** An invisible space after each @ that GitHub would take for a mention or a team (R-APP-012 C6). */
std::string withoutMentions(const std::string &text) {
    static const std::string zeroWidthSpace = "\xE2\x80\x8B";
    std::string out;
    out.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        out += text[i];
        if (text[i] == '@' && i + 1 < text.size() && isAlnum(text[i + 1]))
            out += zeroWidthSpace;
    }
    return out;
}

std::string orUnknown(const std::string &detail) {
    auto text = trimmed(detail);
    return text.empty() ? "unknown" : text;
}

} // namespace

report::Built report::build(const Draft &draft, const Details &details) {
    const auto title = trimmed(draft.title);
    if (title.empty())
        return {std::nullopt, "Give the report a title"};
    Report made;
    made.title = withoutMentions(firstCharacters(title, maxTitle));
    const auto notes = trimmed(draft.notes);
    if (!notes.empty())
        made.body = withoutMentions(notes) + "\n\n";
    made.body += "### System\n";
    made.body += "App: " + orUnknown(details.version) + " (build " + orUnknown(details.build) + ")\n";
    made.body += "System: " + orUnknown(details.system) + "\n";
    made.body += "Graphics: " + orUnknown(details.graphics) + ", driver " + orUnknown(details.driver) + "\n";
    made.body += "Workspace: " + orUnknown(details.workspace) + "\n";
    return {std::move(made), {}};
}

std::string report::preview(const Report &report, std::string_view repository) {
    return report.title + "\n\n" + report.body + "\nLabel: " + std::string(label) + "\nRepository: " + std::string(repository) +
           "\n";
}

bool report::isRepository(std::string_view text) {
    const auto slash = text.find('/');
    if (slash == std::string_view::npos)
        return false;
    const auto part = [](std::string_view name, bool owner) {
        if (name.empty() || name == "." || name == "..")
            return false;
        if (owner && (name.front() == '-' || name.size() > 39))
            return false;
        for (const char c : name)
            if (!isAlnum(c) && c != '-' && !(!owner && (c == '.' || c == '_')))
                return false;
        return true;
    };
    return part(text.substr(0, slash), true) && part(text.substr(slash + 1), false);
}
