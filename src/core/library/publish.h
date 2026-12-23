/**
 * @file
 * A part of a project published as a template (R-LIB-009): its steps and the parameters they depend on, nothing else, with the
 * settings that others may change, their labels and limits, and named sizes; put into the space library or the member's own,
 * a new version each time its owner publishes it again.
 *
 * Suggestions to the owner of a part of the space (R-LIB-010 C2, C3): beside the part in `library-suggestions/<id>/`, each
 * `<n>.suggestion.json` (`author`, `date`, `text`, `state` open, taken or closed, `reply`) with an optional changed copy
 * `<n>.part.json`; the part itself is never changed by one.
 */
#pragma once

#include "core/library/part.h"
#include "core/library/space.h"
#include "core/model.h"
#include "core/refusal.h"

#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace library {

/** What the publish dialog says of one setting of the template (DLG-LIB-01 E3). */
struct TemplateSetting {
    std::string name;
    bool open = false; ///< Others may change it; else it is locked.
    std::string label, smallest, largest;
};

/** What is published: a part of the project and what the dialog says of it. */
struct Publishing {
    std::string part;                      ///< The ID of the project's part.
    std::string name, shelf;               ///< The template's (E1); its ID is made of the name.
    std::vector<std::string> tags;         ///< E1.
    std::string source;                    ///< Where its dimensions come from (E7).
    std::vector<TemplateSetting> settings; ///< E3; a setting not named is locked, without a label.
    std::vector<Size> sizes;               ///< E4.
};

/** The parameters that a part depends on, in the project's order (R-LIB-009 C2): its own, and those of the project it uses. */
std::vector<const core::Parameter *> template_parameters(const core::Model &model, std::string_view part);

/** The ID of a template made of its name: lower-case letters and digits, `-` between words. */
std::string id_of_name(std::string_view name);

/**
 * The file of a template of a part (R-LIB-009 C1, C2): version 1 until it is published. Refused with the reason when the part
 * uses what another part has, a setting is named that it does not have, or a limit cannot be worked out.
 */
std::variant<std::string, core::Refusal> template_of(const core::Model &model, const Publishing &publishing);

/** Where a template goes: a space folder, or the member's own folder (`space` false). */
struct Target {
    std::string folder;
    bool space = false;
    std::string who, date; ///< The owner, and YYYY-MM-DD.
};

/** What publish() did. */
struct Published {
    std::string version;
    std::string where; ///< `request` (waits for approval), `shelf` (on the space's shelf) or `mine` (the member's library).
};

/**
 * Publishes a template (R-LIB-009 C4 to C6): refused when a size does not build, or another owner has a part of that name or
 * ID there; else with the owner, the date and the next version of the owner's part, 1 for a new one. The project is not
 * touched (C7).
 */
std::variant<Published, core::Refusal> publish(const Target &target, const std::string &text);

/** Whether a member may publish to a space: write a request, or onto the shelf when it does not ask for approval (C7). */
bool may_publish(const std::string &space_folder);

/**
 * Stores a suggestion beside a part of the space, with a changed copy of the part when `copy` is not empty (C2): refused for a
 * part that is not there, an empty text, or a copy that is no library part of the same ID or larger than 20 MB.
 */
std::optional<core::Refusal> suggest(const std::string &space_folder, const std::string &who, const std::string &date,
                                     const std::string &id, const std::string &text, const std::string &copy = {});

/** The suggestions to a part, by number. */
std::vector<Suggestion> suggestions(const std::string &space_folder, const std::string &id);

/** The open suggestions to the parts of the space that a member owns (C3), by part and number. */
std::vector<Suggestion> open_suggestions(const std::string &space_folder, const std::string &who);

/** Takes over the changed copy of a suggestion (C3): only its part's owner; the suggestion is `taken`. Gives the copy's file. */
std::variant<std::string, core::Refusal> take_over(const std::string &space_folder, const std::string &who, const std::string &id,
                                                   const std::string &number);

/**
 * Writes a project file (`.hackcad`) that holds a part's steps and parameters, to edit a changed copy that was taken over (DLG-LIB-04
 * E5); refused when the text is no library part or the file cannot be written. The folder is made when it is not there.
 */
std::optional<core::Refusal> write_project(const std::string &path, const std::string &text);

/** Closes a suggestion with a reply that is not empty (C3); only its part's owner. */
std::optional<core::Refusal> close_suggestion(const std::string &space_folder, const std::string &who, const std::string &id,
                                              const std::string &number, const std::string &reply);

} // namespace library
