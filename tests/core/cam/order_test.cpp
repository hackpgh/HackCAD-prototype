// The order in which the operations of a setup are cut (R-CAM-009 C2, C3).
#include "bit_work.h"
#include "core/cam/order.h"

using namespace cam_work;

namespace {

cam::Operation like(const std::string &type, const std::string &side = {}) {
    cam::Operation result{.id = type + side, .name = type, .type = type, .geometry = {}, .tool = {}, .settings = {}};
    if (!side.empty())
        result.settings.emplace("side", text(side));
    return result;
}

} // namespace

// trace: R-CAM-009.C2
TEST(order, what_holds_the_blank_comes_first_and_what_frees_the_part_last) {
    std::vector<cam::Operation> operations;
    for (const auto &one : {like("contour", "outside"), like("engrave"), like("countersink"), like("drill"), like("contour", "inside"), like("pocket"), like("face"), like("pin_holes"), like("pocket")})
        operations.insert(operations.begin() + static_cast<std::ptrdiff_t>(cam::place_for(operations, one)), one);
    std::string said;
    for (std::size_t i = 0; i < operations.size(); ++i) {
        said += operations[i].id + " ";
        EXPECT_EQ(cam::order_problem(operations, i), "");
    }
    EXPECT_EQ(said, "pin_holes face pocket pocket contourinside drill countersink engrave contouroutside ");
}
