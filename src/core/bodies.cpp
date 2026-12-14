#include "core/bodies.h"

#include "core/features/extrude.h"

std::optional<kernel::Result<kernel::Shape>> core::shape(const Model &model, std::string_view body) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features) {
            if (feature->id != body || feature->type != "extrude")
                continue;
            const auto setting = [&](const char *name) { return *feature->params.at(name).as<double>(); };
            const double width = setting("width"), depth = setting("depth");
            const kernel::Outline outline{kernel::Line{{0, 0}, {width, 0}}, kernel::Line{{width, 0}, {width, depth}},
                                          kernel::Line{{width, depth}, {0, depth}}, kernel::Line{{0, depth}, {0, 0}}};
            return features::evaluate({{outline, {}, {}}}, {setting("distance")});
        }
    return std::nullopt;
}
