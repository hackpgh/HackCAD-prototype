// A pair of gears on a carriage, for the tests of the gear pair generator.
#pragma once

#include "core/assembly/gear_pairs.h"
#include "core/assembly/placed_parts.h"

#include "core/attach/body.h"
#include "core/kernel/measure.h"

#include "../link_work.h"

#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace gear_work {

using link_work::in_quotes;
using link_work::number;

struct Gears : mate_work::Bench {
    std::string carriage;
    explicit Gears(double thick = 6) { carriage = place(box("Carriage", 200, 200, thick)); }

    /** The round side with this radius of a placed part, as a pick. */
    std::string round_side(const std::string &instance, double radius) const {
        const auto source = assembly::find(model(), instance)->source;
        const auto bodies = core::attach::bodies_of(model());
        for (const auto &part : model().parts)
            if (part->id == source)
                if (const auto body = bodies(part->features.front()->id))
                    for (std::uint32_t face = 1; const auto size = kernel::size_of(body->shape(), kernel::Part::face, face); ++face)
                        if (size->form == kernel::Form::cylinder && size->radius && std::abs(*size->radius - radius) < 1e-6) {
                            const auto name = body->name_of(kernel::Part::face, face, part->features.front()->id);
                            return R"({"place":)" + in_quotes(instance) + R"(,"on":"face","name":{"feature":)" + in_quotes(name->feature) + R"(,"path":)" +
                                   in_quotes(name->path) + "}}";
                        }
        throw std::runtime_error("no round side on " + instance);
    }

    std::string on_top() const { return R"("host":)" + side(carriage, "end"); }
    /** `what` such as `"ratio":3`; the ID of the link. */
    std::string make(const std::string &what, const std::string &where = {}) {
        act("add_gear_pair", "{" + (where.empty() ? on_top() : where) + (what.empty() ? "" : "," + what) + "}");
        return model().links.back()->id;
    }
    std::string change(const std::string &link, const std::string &what) const { return R"({"link":)" + in_quotes(link) + "," + what + "}"; }

    assembly::GearPair pair(const std::string &link) const { return *assembly::pair_of(model(), *assembly::find_link(model(), link)); }
    features::gear::Pair teeth(const std::string &link) const { return assembly::teeth_of(model(), pair(link)); }
    double distance(const std::string &link) const { return assembly::stands(model(), pair(link)).distance; }
    features::gear::Mesh mesh(const std::string &link) const {
        return *features::gear::check(assembly::standing(model(), pair(link)), [] { return false; });
    }
    bool runs_free(const std::string &link) const {
        const auto found = mesh(link);
        return !found.overlap && !found.apart;
    }
};

} // namespace gear_work
