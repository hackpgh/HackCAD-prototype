#include "core/library/spring.h"

#include "core/json_fields.h"
#include "core/library/fields.h"

#include <cmath>
#include <functional>
#include <set>
#include <string>
#include <utility>
#include <variant>

namespace library {
namespace {

using core::Refusal;
using Known = std::set<std::string, std::less<>>;

const Known SPRING = {"kind", "least", "most", "unit", "pieces", "pattern", "rules", "example"};

constexpr double HEAVIEST = 10000; ///< No range goes higher; a file that says so is broken.
constexpr double MOST_PIECES = 16;

} // namespace

std::variant<Spring, Refusal> read_spring(const json::Value &value) {
    if (!value.as<json::Object>())
        return Refusal{"\"spring\" is not an object."};
    if (auto refusal = fields::unknown_entry(value, SPRING, "\"spring\""))
        return *refusal;
    Spring spring{.kind = fields::text(value, "kind"),
                  .least = json_fields::number_of(value, "least", 0),
                  .most = json_fields::number_of(value, "most", 0),
                  .unit = fields::text(value, "unit"),
                  .pattern = fields::text(value, "pattern"),
                  .rules = fields::texts(value.member("rules"))};
    if (spring.kind.empty())
        return Refusal{"\"spring\" has no \"kind\", such as \"lift-top mechanism\"."};
    if (!(spring.least > 0) || !(spring.most > spring.least) || !(spring.most <= HEAVIEST))
        return Refusal{"\"spring\" needs \"least\" and \"most\", the ends of its range of weights: above 0, and \"most\" above \"least\"."};
    if (spring.unit != "lb" && spring.unit != "kg")
        return Refusal{"The \"unit\" of \"spring\" has to be lb or kg."};
    const double pieces = json_fields::number_of(value, "pieces", 0);
    if (!(pieces >= 1) || pieces > MOST_PIECES || pieces != std::floor(pieces))
        return Refusal{"\"spring\" needs \"pieces\": for how many of the part together the range is stated, such as 2 for a pair."};
    spring.pieces = static_cast<int>(pieces);
    if (const auto *example = value.member("example"))
        spring.example = example->as<bool>() && *example->as<bool>();
    return spring;
}

} // namespace library
