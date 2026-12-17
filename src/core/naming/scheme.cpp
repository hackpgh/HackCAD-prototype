/**
 * @file
 * Upgrading stored names.
 */
#include "core/naming/scheme.h"

#include "core/naming/names.h"

#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace naming {
namespace {

/** Version 1 calls the two ends of an extrude after their region. Every extrude had the four lines of a rectangle. */
std::string name_region(const std::string &path) {
    constexpr std::string_view OLD = "/profile/";
    const auto at = path.find(OLD);
    if (at == std::string::npos)
        return path;
    return path.substr(0, at + 1) + region({"line-1", "line-2", "line-3", "line-4"}) + path.substr(at + OLD.size() - 1);
}

std::string upgraded(const std::string &path, int from, const Scheme &scheme) {
    auto faces = split(path);
    for (auto &face : faces)
        for (auto version = static_cast<std::size_t>(from); version < scheme.upgrades.size(); ++version)
            face = scheme.upgrades[version](face);
    return join(std::move(faces));
}

} // namespace

const Scheme &current_scheme() {
    static const Scheme scheme{{&name_region}};
    return scheme;
}

void upgrade_names(json::Value &value, int from, const Scheme &scheme) {
    if (from >= scheme.version())
        return;
    if (auto *list = std::get_if<json::Array>(&value.content)) {
        for (auto &item : *list)
            upgrade_names(item, from, scheme);
        return;
    }
    auto *object = std::get_if<json::Object>(&value.content);
    if (!object)
        return;
    const auto text = [&](const char *name) {
        const auto found = object->find(name);
        return found == object->end() ? nullptr : std::get_if<std::string>(&found->second.content);
    };
    auto *path = text("path");
    if (path && text("feature")) {
        *path = upgraded(*path, from, scheme);
        if (const auto seen = object->find("seen"); seen != object->end())
            if (auto *looks = std::get_if<json::Object>(&seen->second.content))
                if (const auto around = looks->find("neighbours"); around != looks->end())
                    if (auto *names = std::get_if<json::Array>(&around->second.content))
                        for (auto &name : *names)
                            if (auto *face = std::get_if<std::string>(&name.content))
                                *face = upgraded(*face, from, scheme);
    }
    for (auto &[name, member] : *object)
        upgrade_names(member, from, scheme);
}

int scheme_in(const json::Value *naming) {
    const auto *number = naming ? naming->as<double>() : nullptr;
    return number && *number > 0 && *number < 1e6 ? static_cast<int>(std::trunc(*number)) : 0;
}

} // namespace naming
