/**
 * @file
 * How heavy the materials of the stock library are (R-MOT-015 C1): published averages, each with the page that states it and the day
 * it was checked. What no page confirmed has none, and what it makes then has no weight that HackCAD knows.
 */
#pragma once

#include <span>
#include <string_view>

namespace stock {

/** The density of a material, in kg/m³: one number, or the span that its source gives or that the kinds sold under its name have. */
struct Density {
    std::string_view material; ///< As Entry::material has it, such as `Oak` or `Aluminium 6061-T6`.
    double least = 0, most = 0;
    std::string_view source; ///< A page and the day it was checked.
};

/** All that are known. */
std::span<const Density> densities();
/** That of a material; null when none is known. */
const Density *density_of(std::string_view material);

} // namespace stock
