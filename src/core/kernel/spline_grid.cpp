#include "core/kernel/spline_grid.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace kernel {
namespace {

/** The i-th knot, in spans from the start, with the ends repeated. */
double knot(std::ptrdiff_t i, int degree, std::ptrdiff_t spans) { return static_cast<double>(std::clamp<std::ptrdiff_t>(i - degree, 0, spans)); }

} // namespace

int spline_degree(std::size_t poles) { return static_cast<int>(std::min<std::size_t>(3, poles - 1)); }

std::vector<double> spline_places(std::size_t poles) {
    const int degree = spline_degree(poles);
    const auto spans = static_cast<std::ptrdiff_t>(poles) - degree;
    std::vector<double> places(poles);
    for (std::size_t i = 0; i < poles; ++i) {
        double sum = 0;
        for (int k = 1; k <= degree; ++k)
            sum += knot(static_cast<std::ptrdiff_t>(i) + k, degree, spans);
        places[i] = sum / static_cast<double>(degree * spans);
    }
    return places;
}

SplineShares spline_shares(std::size_t poles, double place) {
    const int degree = spline_degree(poles);
    const auto spans = static_cast<std::ptrdiff_t>(poles) - degree;
    const double at = std::clamp(place, 0.0, 1.0) * static_cast<double>(spans);
    const auto span = std::min(static_cast<std::ptrdiff_t>(at), spans - 1);
    SplineShares result{.first = static_cast<std::size_t>(span)};
    result.shares[0] = 1;
    for (int d = 1; d <= degree; ++d) { // the recursion of Cox and de Boor
        double carried = 0;
        for (int i = 0; i < d; ++i) {
            const double right = knot(span + degree + 1 + i, degree, spans), left = knot(span + degree + 1 + i - d, degree, spans);
            const double part = result.shares[static_cast<std::size_t>(i)] / (right - left);
            result.shares[static_cast<std::size_t>(i)] = carried + (right - at) * part;
            carried = (at - left) * part;
        }
        result.shares[static_cast<std::size_t>(d)] = carried;
    }
    return result;
}

} // namespace kernel
