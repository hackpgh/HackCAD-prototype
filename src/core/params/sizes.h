/**
 * @file
 * The fields of features that a formula can give: the lengths that the type of a step states (eval::StepType::sizes), such
 * as those of an extrude, and the dimensions of a sketch by the IDs of their rules (R-PRM-006). Feature::formulas holds the formulas of both.
 */
#pragma once

#include "core/commands.h"
#include "core/params/expression.h"

#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <variant>

namespace core::params {

/** What the fields of a feature take: an angle for an angle of a sketch, in degrees in formulas, a plain number for a count
 * (eval::StepType::numbers), and a length for all others. */
class Kinds {
  public:
    explicit Kinds(const Feature &feature);
    Kind of(std::string_view field) const {
        return angles_.contains(field) ? Kind::angle : numbers_.contains(field) ? Kind::number : Kind::length;
    }

    /** Whether it is the angle of a place about another one, such as that of a polygon: from 0° to less than 360° (R-SKT-058). */
    bool turns(std::string_view field) const { return turns_.contains(field); }

  private:
    std::set<std::string, std::less<>> angles_, turns_;
    std::set<std::string, std::less<>> numbers_; ///< The plain numbers that its type states (eval::StepType::numbers).
};

/** What people call the fields of a feature. */
class Labels {
  public:
    explicit Labels(const Feature &feature);
    /** Such as `distance`, `width` or `diameter of Circle 2`. */
    std::string said(const std::string &field) const;

  private:
    std::map<std::string, std::string, std::less<>> words_;
};

/** Whether a field can have a value: more than 0, and not too large. */
bool fits(const Quantity &value);

/** Whether the angle of a place about another one can have a value: from 0 to less than a full turn. */
bool fits_turn(const Quantity &value);

/** A feature with these sizes, in mm or degrees, and a sketch solved with them; nothing when it has them already. A drawing
 * that cannot follow keeps its shape beside the new sizes, and its sketch says that they conflict. */
std::optional<Feature> with_sizes(const Feature &feature, const std::map<std::string, double> &sizes, const Display &display = {});

/** The size that a field of a feature has now, in mm or degrees; nothing when there is no such field, or it only measures. */
std::optional<double> size_of(const Feature &feature, const std::string &field);

/** A formula for a field, as Feature::formulas keeps it, with what it comes to. */
struct Taken {
    json::Value kept;
    double value; ///< In mm or degrees.
};

/**
 * Takes a formula for a field of a kind in a part. A plain number that it names alone is a length from now on (R-PRM-002 C5).
 * @param either_way a length may also be below 0, as a push into the body; never within 0.001 mm of 0. An angle may be 0, and is
 *        less than 360° then (Kinds::turns())
 */
std::variant<Taken, Refusal> take(Model &model, std::string_view part, const std::string &formula, Kind field,
                                  bool either_way = false);

} // namespace core::params
