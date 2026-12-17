#include "core/features/extrude.h"

#include <string>
#include <string_view>
#include <vector>

kernel::Result<kernel::Made> features::evaluate(const ExtrudeInputs &inputs, const ExtrudeParams &params) {
    return kernel::extrude_traced(inputs.profile, inputs.profile.plane.normal, params.distance);
}

naming::FaceNames features::names(const kernel::Made &made, std::string_view step, const std::string &region,
                                  const std::vector<std::vector<std::string>> &pieces) {
    using What = kernel::From::What;
    return naming::follow(made.faces, {}, [&](const kernel::From &from) -> std::string {
        const auto own = std::string(step) + "/";
        if (from.what == What::start || from.what == What::end)
            return own + region + (from.what == What::start ? "/start" : "/end");
        if (from.what == What::piece && from.operand < pieces.size() && from.number < pieces[from.operand].size())
            return own + pieces[from.operand][from.number] + "/side";
        return {};
    });
}
