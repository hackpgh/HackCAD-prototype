/**
 * @file
 * The free movements of an assembly, one by one on a copy of the model: how a wire or a cable gets longer when a joint moves.
 */
#pragma once

#include "core/assembly/mates.h"
#include "core/assembly/solver.h"
#include "core/electronics/model_parts.h"
#include "core/model.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {

/** A free movement of a joint in one of the sub-assemblies, and the values to try. */
struct Movement {
    std::size_t held = 0;
    assembly::solver::Way way;
    double now = 0;
    std::vector<double> values; ///< From end to end; for one without limits only the end that it has.
    bool open = false;          ///< It slides without a limit.
    bool turns = false;         ///< The values are degrees, else mm.
    bool limited = false;       ///< It has both ends.
    std::string joint;          ///< Such as `Carriage on Rail`.
};

/** The joints of a model. The model has to outlive it. */
class Mechanism {
public:
    Mechanism(const Model &model, const std::function<bool()> &stop);

    const std::vector<Movement> &movements() const { return m_movements; }

    /** The model with movements at values, by their number; nothing when the joints do not go there, or it is enough. */
    std::optional<Model> moved(const std::vector<std::pair<std::size_t, double>> &values);
    /** Where all parts stand then. */
    std::optional<Stances> at(const std::vector<std::pair<std::size_t, double>> &values);

private:
    void add(const assembly::solver::Way &way);

    const Model &m_model;
    std::function<bool()> m_stop;
    std::vector<assembly::Held> m_held;
    std::vector<Movement> m_movements;
    std::size_t m_tries = 0;
};

} // namespace core::electronics
