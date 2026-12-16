// Projects whose sketches no longer find a face or an edge by its name, as they will be when the outline of an extrude can be
// drawn again. No command changes an outline yet, so the stored name is changed instead: to the program that is the same.
#pragma once

#include "core/files.h"
#include "core/json.h"
#include "core/model.h"

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

// The bytes of a project in which a feature has another text in its settings wherever `from` stood.
inline std::string with_other_names(core::Model model, const std::string &feature, const std::string &from, const std::string &to) {
    for (auto &held : model.parts) {
        auto part = *held;
        for (auto &one : part.features)
            if (one->id == feature) {
                auto text = json::write(json::Value{one->params});
                if (text.find(from) == std::string::npos)
                    throw std::runtime_error(from + " is not in " + text);
                for (auto at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size()))
                    text.replace(at, from.size(), to);
                auto changed = *one;
                changed.params = *json::parse(text)->as<json::Object>();
                one = std::make_shared<const core::Feature>(std::move(changed));
            }
        held = std::make_shared<const core::Part>(std::move(part));
    }
    return core::pack(model, nullptr);
}

// The model in the bytes of a project.
inline core::Model opened(const std::string &bytes) {
    auto found = core::open_bytes(bytes, "test.hackcad");
    if (auto *project = std::get_if<core::Project>(&found))
        return project->model;
    throw std::runtime_error("the project does not open");
}
