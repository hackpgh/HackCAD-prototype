/**
 * @file
 * The fields of features that a formula can give: the lengths that the type of a step states (eval::StepType::sizes), such
 * as those of an extrude, and the dimensions of a sketch by the IDs of their rules (R-PRM-006). Feature::formulas holds the formulas of both.
 */
#pragma once

#include "core/commands.h"
#include "core/params/expression.h"

#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::params {

/** What the fields of a feature take: an angle for an angle of a sketch, in degrees in formulas, a plain number for a count
 * (eval::StepType::numbers), and a length for all others. */
class Kinds {
  public:
    explicit Kinds(const Feature &feature);
    Kind of(std::string_view field) const;

    /** Whether it is the angle of a place about another one, such as that of a polygon: from 0° to less than 360° (R-SKT-058). */
    bool turns(std::string_view field) const { return turns_.contains(field); }

    /** Whether a field can have a value; when a formula gives another one, the field keeps what it has. */
    bool accepts(std::string_view field, const Quantity &value) const;

  private:
    std::set<std::string, std::less<>> angles_, turns_;
    std::set<std::string, std::less<>> numbers_; ///< The plain numbers that its type states (eval::StepType::numbers).
};

/** A formula of a feature: of one of its sizes, or of a value of the tolerance of one (Feature::tolerances). */
struct FieldFormula {
    std::string field;          ///< The size, by its name.
    std::string end;            ///< `upper` or `lower` of its tolerance; empty for the size itself.
    Kind kind = Kind::length;
    const json::Value *formula; ///< As Feature::formulas keeps it. It points into the feature.
};

/** All formulas of a feature: those of its sizes, then those of their tolerances. */
std::vector<FieldFormula> formulas_of(const Feature &feature);

/** The feature with each of its formulas as `written` gives it; nothing when all stay as they were. */
std::optional<Feature> with_formulas(const Feature &feature, const std::function<std::string(const std::string &)> &written);

/**
 * The feature with the values of its tolerances worked out again; nothing when none is another. One whose formula has no value, or
 * a value that a tolerance cannot have, keeps the last (R-MACH-002 C2).
 */
std::optional<Feature> with_tolerances(const Feature &feature, const std::function<Result(const FieldFormula &)> &value);

/** What people call the fields of a feature. */
class Labels {
  public:
    explicit Labels(const Feature &feature);
    /** Such as `distance`, `width` or `diameter of Circle 2`. */
    std::string said(const std::string &field) const;
    /** The same of a formula: `tolerance of the diameter` for a value of a tolerance. */
    std::string said(const FieldFormula &one) const;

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

/**
 * The same, also where the size of a hole comes from the library, as of one for an M5 screw: what a tolerance is of. Nothing for
 * the bore of a hole that follows the part that goes in, which has its fit there (R-FEAT-023).
 */
std::optional<double> stated_size(const Feature &feature, const std::string &field);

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
/** The same for a place on a scale, such as the limit of a joint, which may be 0 or below it. */
std::variant<Taken, Refusal> take_place(Model &model, std::string_view scope, const std::string &formula, Kind field);

} // namespace core::params
