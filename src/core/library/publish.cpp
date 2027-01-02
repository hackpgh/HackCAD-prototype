/**
 * @file
 * A part of a project made into a template and published (R-LIB-009): what it depends on, what others may change, and its
 * version in the library it goes to.
 */
#include "core/library/publish.h"

#include "core/json_fields.h"
#include "core/library/space.h"
#include "core/library/space_files.h"
#include "core/params/expression.h"
#include "core/params/parameters.h"
#include "core/profiles.h"

#include <algorithm>
#include <cctype>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace library {
namespace {

using core::Refusal;
using json_fields::text_of;

std::string trimmed(const std::string &text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    return first == std::string::npos ? std::string() : text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

std::string lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

/** The first text of `ids` that a value holds anywhere. */
std::optional<std::string> holds(const json::Value &value, const std::set<std::string, std::less<>> &ids) {
    if (const auto *text = value.as<std::string>())
        return ids.count(*text) > 0 ? std::optional(*text) : std::nullopt;
    if (const auto *list = value.as<json::Array>())
        for (const auto &item : *list)
            if (auto found = holds(item, ids))
                return found;
    if (const auto *object = value.as<json::Object>())
        for (const auto &[key, member] : *object)
            if (auto found = holds(member, ids))
                return found;
    return std::nullopt;
}

/** A limit's value in the kind of its setting; the reason when it cannot be worked out. */
std::variant<double, Refusal> limit_of(const std::string &formula, core::params::Kind kind, const std::string &what) {
    auto result = core::params::evaluate(formula, core::Units::mm, [](std::string_view) { return std::nullopt; });
    if (const auto *quantity = std::get_if<core::params::Quantity>(&result))
        result = core::params::as_kind(*quantity, kind);
    if (const auto *problem = std::get_if<core::params::Problem>(&result))
        return Refusal{"The " + what + " cannot be worked out: " + problem->reason + "."};
    return std::get<core::params::Quantity>(result).value;
}

/** Checks the settings that the dialog names; the reason when one is not the part's, or its limits do not fit. */
std::optional<Refusal> check_settings(const Publishing &publishing, const std::string &part_name,
                                      const std::vector<const core::Parameter *> &parameters) {
    for (const auto &setting : publishing.settings) {
        const auto found = std::find_if(parameters.begin(), parameters.end(), [&](const auto *one) { return one->name == setting.name; });
        if (found == parameters.end())
            return Refusal{part_name + " has no setting \"" + setting.name + "\"."};
        std::optional<double> low, high;
        for (const auto &[formula, what, into] : {std::tuple(&setting.smallest, "smallest", &low), std::tuple(&setting.largest, "largest", &high)}) {
            if (trimmed(*formula).empty())
                continue;
            const auto limit = limit_of(*formula, (*found)->kind, std::string(what) + " of " + setting.name);
            if (const auto *refusal = std::get_if<Refusal>(&limit))
                return *refusal;
            *into = std::get<double>(limit);
        }
        if (low && high && *low > *high)
            return Refusal{"The smallest of " + setting.name + " is larger than its largest."};
    }
    return std::nullopt;
}

/** The parameters of a document, an empty list when it has none. */
json::Value parameters_of(const json::Value &document) {
    const auto *parameters = document.member("parameters");
    return parameters ? *parameters : json::Value{json::Array{}};
}

/** The part and its parameters as document.json has them: no value from before, none offered to a project. */
json::Value document_json(const core::Model &model, const core::Part &part, const std::vector<const core::Parameter *> &parameters) {
    core::Model alone;
    alone.units = model.units;
    alone.last_numbers = model.last_numbers;
    auto shared = part;
    for (auto &feature : shared.features)
        if (feature->params.contains("photo")) { // the photo of a traced board stays in the project of the member (R-ELEC-039 C6)
            auto copy = *feature;
            copy.params.erase("photo");
            feature = std::make_shared<const core::Feature>(std::move(copy));
        }
    alone.parts.push_back(std::make_shared<const core::Part>(std::move(shared)));
    for (const auto *parameter : parameters) {
        auto copy = *parameter;
        copy.exposed = false;
        copy.last = std::nullopt;
        alone.parameters.push_back(std::make_shared<const core::Parameter>(std::move(copy)));
    }
    return core::to_json(alone);
}

json::Value settings_json(const Publishing &publishing, const std::vector<const core::Parameter *> &parameters) {
    json::Object settings;
    for (const auto *parameter : parameters)
        settings.emplace(parameter->name, json::Value{json::Object{}});
    for (const auto &setting : publishing.settings) {
        auto &entry = std::get<json::Object>(settings[setting.name].content);
        for (const auto &[key, value] : {std::pair("label", &setting.label), std::pair("smallest", &setting.smallest), std::pair("largest", &setting.largest)})
            if (!trimmed(*value).empty())
                entry.insert_or_assign(key, json::Value{trimmed(*value)});
    }
    return json::Value{std::move(settings)};
}

json::Value sizes_json(const Publishing &publishing) {
    json::Array sizes;
    for (const auto &size : publishing.sizes) {
        json::Object values;
        for (const auto &[name, formula] : size.values)
            values.emplace(name, json::Value{formula});
        sizes.push_back(json::Value{json::Object{{"name", {size.name}}, {"values", json::Value{std::move(values)}}}});
    }
    return json::Value{std::move(sizes)};
}

/** The leading number of a version; 0 for none. */
unsigned long long number_of(const std::string &version) {
    unsigned long long number = 0;
    for (const char c : version) {
        if (c < '0' || c > '9' || number > 100'000'000'000ULL)
            break;
        number = number * 10 + static_cast<unsigned long long>(c - '0');
    }
    return number;
}

/** A part found where a template goes, with its owner. */
struct There {
    Part part;
    std::string owner;
};

/** The owner that a request's own file names. */
std::string request_owner(const std::vector<core::ProfileFile> &files, const std::string &stem) {
    for (const auto &about : files)
        if (about.name == stem + std::string(space_files::ABOUT))
            if (const auto *meta = std::get_if<std::string>(&about.text))
                if (const auto read = json::parse(*meta))
                    return text_of(*read, "owner");
    return {};
}

/** The parts on the shelf of the target, and for a space those that wait for approval, each with its owner. */
std::vector<There> parts_there(const Target &target) {
    std::vector<There> found;
    const auto add = [&found](const std::string &text, const std::string &owner) {
        auto read = read_part(text, Origin::space);
        if (auto *part = std::get_if<Part>(&read)) {
            auto who = part->owner.empty() ? owner : part->owner;
            found.push_back({.part = std::move(*part), .owner = std::move(who)});
        }
    };
    const auto mine = target.space ? std::string() : trimmed(target.who); // a part of my own library without an owner is mine
    if (const auto files = read_library_files(target.folder))
        for (const auto &file : *files)
            if (const auto *text = std::get_if<std::string>(&file.text))
                add(*text, mine);
    if (!target.space)
        return found;
    const auto requests = core::read_json_files(target.folder, space_files::REQUESTS, space_files::TOO_LARGE, LARGEST_FILE)
                              .value_or(std::vector<core::ProfileFile>{});
    for (const auto &file : requests)
        if (const auto *text = std::get_if<std::string>(&file.text); text && !file.name.ends_with(space_files::ABOUT))
            add(*text, request_owner(requests, file.name.substr(0, file.name.size() - 5)));
    return found;
}

/** The file with its next version, its owner and the date. */
std::string stamped(const std::string &text, const std::string &version, const Target &target) {
    auto file = *json::parse(text);
    auto &object = std::get<json::Object>(file.content);
    object.insert_or_assign("version", json::Value{version});
    auto &metadata = object["metadata"];
    if (!metadata.as<json::Object>())
        metadata = json::Value{json::Object{}};
    auto &fields = std::get<json::Object>(metadata.content);
    fields.insert_or_assign("owner", json::Value{trimmed(target.who)});
    if (!target.date.empty())
        fields.insert_or_assign("date", json::Value{target.date});
    return json::write_lines(file);
}

} // namespace

std::vector<const core::Parameter *> template_parameters(const core::Model &model, std::string_view part) {
    const auto uses = core::params::all_uses(model);
    std::set<std::string, std::less<>> needed;
    for (const auto &parameter : model.parameters)
        if (parameter->scope == part)
            needed.insert(parameter->id);
    for (bool grew = true; grew;) {
        grew = false;
        for (const auto &parameter : model.parameters) {
            const auto found = uses.find(parameter->id);
            if (needed.count(parameter->id) > 0 || found == uses.end())
                continue;
            const bool used = std::any_of(found->second.begin(), found->second.end(), [&](const core::params::Use &use) {
                return (use.kind == "feature" && use.part == part) || (use.kind == "parameter" && needed.count(use.id) > 0);
            });
            if (used)
                grew = needed.insert(parameter->id).second || grew;
        }
    }
    std::vector<const core::Parameter *> result;
    for (const auto &parameter : model.parameters)
        if (needed.count(parameter->id) > 0)
            result.push_back(parameter.get());
    return result;
}

std::string id_of_name(std::string_view name) {
    std::string id;
    for (const char c : name) {
        const auto lowered = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if ((lowered >= 'a' && lowered <= 'z') || (lowered >= '0' && lowered <= '9'))
            id += lowered;
        else if (!id.empty() && id.back() != '-')
            id += '-';
        if (id.size() >= 100)
            break;
    }
    while (!id.empty() && id.back() == '-')
        id.pop_back();
    return id.empty() ? std::string("part") : id;
}

std::variant<std::string, Refusal> template_of(const core::Model &model, const Publishing &publishing) {
    const auto found = std::find_if(model.parts.begin(), model.parts.end(), [&](const auto &one) { return one->id == publishing.part; });
    if (found == model.parts.end())
        return Refusal{"There is no part " + publishing.part + "."};
    const auto &part = **found;
    const auto name = trimmed(publishing.name);
    if (name.empty())
        return Refusal{"Give the template a name."};
    if (trimmed(publishing.shelf).empty())
        return Refusal{"Choose a shelf for the template."};
    const auto parameters = template_parameters(model, part.id);
    std::set<std::string, std::less<>> names;
    for (const auto *parameter : parameters) {
        if (parameter->scope != "document" && parameter->scope != part.id)
            return Refusal{part.name + " uses " + parameter->name + " of another part. A template holds one part and what it depends on."};
        if (!names.insert(lower(parameter->name)).second)
            return Refusal{"Two settings that " + part.name + " uses are called " + parameter->name + ". Rename one before publishing."};
    }
    if (auto wrong = check_settings(publishing, part.name, parameters))
        return *wrong;
    const auto document = document_json(model, part, parameters);
    const auto *parts = document.member("parts") ? document.member("parts")->as<json::Array>() : nullptr;
    if (!parts || parts->size() != 1)
        return Refusal{part.name + " cannot be written as a template."};
    auto steps = parts->front();
    if (auto *object = std::get_if<json::Object>(&steps.content))
        object->erase("marker"); // a template has every step
    std::set<std::string, std::less<>> others;
    for (const auto &other : model.parts)
        if (other->id != part.id) {
            others.insert(other->id);
            for (const auto &feature : other->features)
                others.insert(feature->id);
        }
    if (const auto used = holds(steps, others))
        return Refusal{part.name + " uses " + *used + " of another part. A template holds one part and what it depends on."};
    json::Array exposed, tags;
    for (const auto &setting : publishing.settings)
        if (setting.open)
            exposed.push_back(json::Value{setting.name});
    for (const auto &tag : publishing.tags)
        if (!trimmed(tag).empty())
            tags.push_back(json::Value{trimmed(tag)});
    json::Object metadata{{"tags", json::Value{std::move(tags)}}, {"bought", json::Value{false}}};
    if (!trimmed(publishing.source).empty())
        metadata.emplace("source", json::Value{trimmed(publishing.source)});
    const json::Value file{json::Object{{"format", {static_cast<double>(FORMAT)}},
                                        {"id", {id_of_name(name)}},
                                        {"version", {std::string("1")}},
                                        {"name", {name}},
                                        {"shelf", {trimmed(publishing.shelf)}},
                                        {"exposed", json::Value{std::move(exposed)}},
                                        {"settings", settings_json(publishing, parameters)},
                                        {"parameters", parameters_of(document)},
                                        {"part", std::move(steps)},
                                        {"sizes", sizes_json(publishing)},
                                        {"metadata", json::Value{std::move(metadata)}}}};
    auto text = json::write_lines(file);
    if (const auto read = read_part(text, Origin::space); std::holds_alternative<Refusal>(read))
        return Refusal{"The template cannot be read: " + std::get<Refusal>(read).reason};
    return text;
}

std::variant<Published, Refusal> publish(const Target &target, const std::string &text) {
    auto read = space_files::sendable_part(text, Origin::space);
    if (auto *refusal = std::get_if<Refusal>(&read))
        return std::move(*refusal);
    const auto &part = std::get<Part>(read);
    if (trimmed(target.who).empty())
        return Refusal{"A published part names its owner: give your name in Settings first."};
    for (const auto &builtin : builtin_library().parts)
        if (lower(builtin.name) == lower(part.name))
            return Refusal{part.name + " is the name of a built-in part. Choose another name."};
    unsigned long long version = 0;
    const auto where = target.space ? std::string("the space library") : std::string("your library");
    for (const auto &[there, owner] : parts_there(target)) {
        if (there.id != part.id && lower(there.name) != lower(part.name))
            continue;
        if (owner != trimmed(target.who))
            return Refusal{there.name + " is already in " + where + ", shared by " + (owner.empty() ? std::string("another member") : owner) +
                           ". Choose another name."};
        if (there.id == part.id)
            version = std::max(version, number_of(there.version));
    }
    if (target.space)
        for (const auto &earlier : earlier_versions(target.folder, part.id))
            version = std::max(version, number_of(earlier));
    const auto next = std::to_string(version + 1);
    const auto out = stamped(text, next, target);
    auto again = space_files::part_of_file(out, Origin::space);
    if (auto *refusal = std::get_if<Refusal>(&again))
        return std::move(*refusal);
    if (auto broken = fails_to_build(std::get<Part>(again)))
        return *broken;
    Published done{.version = next, .where = "mine"};
    if (target.space) {
        auto sent = send_part(target.folder, trimmed(target.who), out, target.date);
        if (auto *refusal = std::get_if<Refusal>(&sent))
            return std::move(*refusal);
        done.where = std::get<std::string>(sent);
    } else if (auto refused = save_part(Origin::user, target.folder, out)) {
        return *refused;
    }
    return done;
}

bool may_publish(const std::string &space_folder) {
    return space_files::asks_for_approval(space_folder) ? space_files::may_write(space_folder, space_files::REQUESTS) : may_approve(space_folder);
}

} // namespace library
