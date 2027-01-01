#include "core/stock/density.h"

#include <algorithm>
#include <array>
#include <span>
#include <string_view>

namespace stock {
namespace {

constexpr std::string_view STEEL = "en.wikipedia.org/wiki/Steel (checked 2027-01-01)", BRASS = "en.wikipedia.org/wiki/Brass (checked 2027-01-01)";

// Of the woods the average dried weight of the kinds that shops sell under the name; a single board may differ by more.
constexpr std::array DENSITIES{
    Density{"Softwood", 370, 570, "wood-database.com: western red cedar 370, eastern white pine 400, white spruce 425, Douglas-fir 510, loblolly pine 570 (checked 2027-01-01)"},
    Density{"Walnut", 610, 610, "wood-database.com/black-walnut (checked 2027-01-01)"},
    Density{"Maple", 705, 705, "wood-database.com/hard-maple (checked 2027-01-01)"},
    Density{"Cherry", 560, 560, "wood-database.com/black-cherry (checked 2027-01-01)"},
    Density{"Oak", 700, 755, "wood-database.com: red oak 700, white oak 755 (checked 2027-01-01)"},
    Density{"Plywood", 460, 680, "en.wikipedia.org/wiki/Plywood: conifer 460 to 520, mixed 620, birch 680 (checked 2027-01-01)"},
    Density{"Birch plywood", 680, 680, "en.wikipedia.org/wiki/Plywood (checked 2027-01-01)"},
    Density{"MDF", 600, 800, "en.wikipedia.org/wiki/Medium-density_fibreboard (checked 2027-01-01)"},
    Density{"Hardboard", 800, 1040, "en.wikipedia.org/wiki/Hardboard (checked 2027-01-01)"},
    Density{"Aluminium 6061-T6", 2700, 2700, "en.wikipedia.org/wiki/6061_aluminium_alloy (checked 2027-01-01)"},
    Density{"Aluminium 6063-T52", 2690, 2690, "en.wikipedia.org/wiki/6063_aluminium_alloy (checked 2027-01-01)"},
    Density{"Steel 1018", 7750, 8050, STEEL},
    Density{"Steel A-36", 7750, 8050, STEEL},
    Density{"Steel E235", 7750, 8050, STEEL},
    Density{"Steel, DOM tube", 7750, 8050, STEEL},
    Density{"Steel, grade not stated", 7750, 8050, STEEL},
    Density{"Stainless 304", 7900, 7900, "en.wikipedia.org/wiki/SAE_304_stainless_steel (checked 2027-01-01)"},
    Density{"Brass 260", 8400, 8730, BRASS},
    Density{"Brass 272", 8400, 8730, BRASS},
    Density{"Brass 360", 8400, 8730, BRASS},
    Density{"Brass 378", 8400, 8730, BRASS},
    Density{"Brass 385", 8400, 8730, BRASS},
};

} // namespace

std::span<const Density> densities() { return DENSITIES; }

const Density *density_of(std::string_view material) {
    const auto found = std::ranges::find(DENSITIES, material, &Density::material);
    return found == DENSITIES.end() ? nullptr : &*found;
}

} // namespace stock
