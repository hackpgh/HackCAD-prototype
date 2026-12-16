/**
 * @file
 * Trying a delicate operation again with a wider tolerance (R-HIST-003 C3).
 */
#pragma once

#include "core/kernel/kernel.h"

#include <array>

namespace kernel {

/** The tolerances to try, in mm, in this order. 0 is the kernel's own. */
inline constexpr std::array<double, 3> TOLERANCES = {0, 1e-5, 1e-4};

/**
 * Runs `attempt(tolerance)` until it succeeds. Only a fault of the kernel is worth another try: an empty result or a
 * wrong size stays what it is. The answer is that of the last try.
 * @param used receives the tolerance of the last try, unless null
 */
template <typename Attempt> auto with_tolerances(Attempt attempt, double *used = nullptr) -> decltype(attempt(0.0)) {
    for (const double tolerance : TOLERANCES) {
        if (used)
            *used = tolerance;
        auto result = attempt(tolerance);
        if (result || result.failure().error != Error::kernel_failure || tolerance == TOLERANCES.back())
            return result;
    }
    return Failure{Error::kernel_failure, "The geometry kernel was not tried."}; // never: the last one returns
}

} // namespace kernel
