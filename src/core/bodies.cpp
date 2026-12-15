#include "core/bodies.h"

#include "core/features/extrude.h"
#include "core/params/parameters.h"

#include <string>

std::optional<kernel::Result<kernel::Shape>> core::shape(const Model &model, std::string_view body) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features) {
            if (feature->id != body || feature->type != "extrude")
                continue;
            // A formula decides; its value may be one that no body can have (R-PRM-003 C7).
            std::optional<kernel::Failure> failure;
            const params::Names names(model);
            const auto setting = [&](const char *name) {
                const auto formula = feature->formulas.find(name);
                if (formula == feature->formulas.end())
                    return *feature->params.at(name).as<double>();
                const auto value = params::field_value(names, part->id, formula->second, params::Kind::length);
                if (const auto *problem = std::get_if<params::Problem>(&value)) {
                    failure = kernel::Failure{kernel::Error::bad_input, std::string("The ") + name + ": " + problem->reason};
                    return 0.0;
                }
                const auto length = std::get<params::Quantity>(value).value;
                if (!(length > 0.001 && length <= 1e6))
                    failure = kernel::Failure{kernel::Error::bad_input, std::string("The ") + name + " comes to " +
                                                                            std::to_string(length) + " mm from its formula"};
                return length;
            };
            const double width = setting("width"), depth = setting("depth"), distance = setting("distance");
            if (failure)
                return kernel::Result<kernel::Shape>(*failure);
            const kernel::Outline outline{kernel::Line{{0, 0}, {width, 0}}, kernel::Line{{width, 0}, {width, depth}},
                                          kernel::Line{{width, depth}, {0, depth}}, kernel::Line{{0, depth}, {0, 0}}};
            return features::evaluate({{outline, {}, {}}}, {distance});
        }
    return std::nullopt;
}
