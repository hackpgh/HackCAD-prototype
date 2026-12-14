#include "core/document.h"

#include "core/features/extrude.h"
#include "core/json.h"

#include <utility>

std::variant<std::uint64_t, core::Refusal> core::Document::execute(std::string_view command) {
    const auto text = json::parse(command);
    if (!text)
        return Refusal{"The command is not JSON."};
    if (!text->as<json::Object>())
        return Refusal{"The command must be a JSON object."};

    const auto *schema = text->member("schema");
    if (!schema || !schema->as<double>() || *schema->as<double>() != 1)
        return Refusal{"`schema` must be 1, the only version this HackCAD knows."};
    const auto *id = text->member("id");
    if (!id || !id->as<std::string>() || id->as<std::string>()->empty())
        return Refusal{"`id` must be a text that is not empty."};
    const auto *type = text->member("type");
    if (!type || !type->as<std::string>() || *type->as<std::string>() != "add_extrude")
        return Refusal{"`type` must be add_extrude, the only command so far."};
    const auto *args = text->member("args");
    if (!args || !args->as<json::Object>())
        return Refusal{"`args` must be a JSON object."};

    Block block;
    for (const auto &[name, value] : *args->as<json::Object>())
        if (name != "width" && name != "depth" && name != "distance")
            return Refusal{"add_extrude has no setting `" + name + "`."};
    for (const auto &[name, target] :
         {std::pair{"width", &block.width}, {"depth", &block.depth}, {"distance", &block.distance}}) {
        const auto *value = args->member(name);
        const auto *number = value ? value->as<double>() : nullptr;
        if (!number || *number <= 0.001 || *number > 1e6)
            return Refusal{"`" + std::string(name) +
                           "` must be a number of millimetres above 0.001 and at most 1000000."};
        *target = *number;
    }
    blocks_.push_back(block);
    return blocks_.size();
}

std::optional<kernel::Result<kernel::Shape>> core::Document::shape(std::string_view body) const {
    for (std::size_t i = 0; i < blocks_.size(); ++i) {
        if (body != "extrude-" + std::to_string(i + 1))
            continue;
        const auto &[width, depth, distance] = blocks_[i];
        const kernel::Outline outline{kernel::Line{{0, 0}, {width, 0}}, kernel::Line{{width, 0}, {width, depth}},
                                      kernel::Line{{width, depth}, {0, depth}}, kernel::Line{{0, depth}, {0, 0}}};
        return features::evaluate({{outline, {}, {}}}, {distance});
    }
    return std::nullopt;
}
