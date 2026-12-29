/**
 * @file
 * Patterns in a sketch (R-SKT-014 C2 to C8): copies of shapes along one or two directions, or around a centre. A copy is an
 * entity like any other, so that regions, dimensions and rules can use it, but it is no unknown of the solver: whoever solves
 * puts the copies in place afterwards, so that many copies cost next to nothing. A copy pushes what a rule ties to it and is
 * never pulled itself.
 */
#pragma once

#include "core/sketch/sketch.h"

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace sketch {

/** The most copies in one direction, and of a whole pattern, the originals included (R-SKT-014 C4). */
inline constexpr int MOST_COPIES = 1000;
/** The most shapes that the copies of one pattern may be together. */
inline constexpr std::size_t MOST_COPIED = 10000;

/** Why a copy is not changed where it is. */
inline constexpr const char *COPY_STAYS = "This is a copy in a pattern. Change its original, or right-click the copy and choose Break link";
/** Why a rule between a copy and what it follows has no solution. */
inline constexpr const char *COPY_FOLLOWS = "A copy in a pattern follows its original, so this can't push the two apart. Change the spacing of the pattern, or put the rule on the original";

/** The pattern with an ID; null when there is none. */
const Pattern *pattern_at(const Sketch &sketch, std::string_view id);

/** The place of the first pattern copy that a selected entity is, or the pattern that it is an original of; null when neither. */
const Pattern *pattern_of(const Sketch &sketch, const std::string &entity);

/** Every place of a pattern but that of the originals, with the ones that are out, in the order in which they are numbered. */
std::vector<std::array<int, 2>> places_of(const Pattern &pattern);

/** What makes a pattern impossible, in a sentence for the member. */
std::optional<std::string> problem(const Sketch &sketch, const Pattern &pattern);

/**
 * Puts every copy where its original and the pattern say. Returns the most that one moved which a driving rule names, so
 * that what hangs on it has to follow; 0 when none did.
 */
double lay(Sketch &sketch);

/**
 * Makes the copies that the patterns ask for and takes away those that they ask for no more, with the rules on them: after a
 * change of a pattern, or when an original came or went. A pattern without an original goes. What is made of the corner of two
 * originals is an original too.
 */
void arrange(Sketch &sketch);

/** The same after a change by the member, and lets what hangs on the copies follow. Why it cannot, if so. */
std::optional<std::string> settle_patterns(Sketch &sketch);

/** Lets the shapes that a tool made out of an original go on in its pattern: such as the arc that is left of a circle. */
void adopt(const Sketch &was, Sketch &now);

/** Adds a pattern with its copies. An ID is given to it. */
std::variant<Sketch, std::string> add_pattern(const Sketch &sketch, Pattern pattern);

/** Gives the pattern with the ID of `pattern` its numbers. Its originals and the places that are out stay. */
std::variant<Sketch, std::string> change_pattern(const Sketch &sketch, const Pattern &pattern);

/**
 * Makes the copies in the place of `copy` ordinary shapes, which follow nothing (C8). The rules without a size among the originals
 * hold them together, as far as they hold there.
 */
std::variant<Sketch, std::string> break_copy(const Sketch &sketch, const std::string &copy);

/** The same for every copy of a pattern, which is no pattern any more. */
std::variant<Sketch, std::string> break_pattern(const Sketch &sketch, const std::string &pattern);

/** Takes a pattern and its copies away. The originals stay. */
std::variant<Sketch, std::string> remove_pattern(const Sketch &sketch, const std::string &pattern);

/** Takes the copies in the place of `copy` out of the pattern; they do not come back. */
void take_out(Sketch &sketch, const Copied &copy);

/** The number or size of a pattern that a formula can give, by the key it has in Feature::formulas: `pattern-1.count`. */
struct Asked {
    std::string pattern;
    enum class Field { count, spacing, count2, spacing2, total } field;
};
/** Every field. */
inline constexpr Asked::Field FIELDS[] = {Asked::Field::count, Asked::Field::spacing, Asked::Field::count2, Asked::Field::spacing2, Asked::Field::total};
/** What people call a pattern, such as `Pattern 1`. */
std::string name_of(const Pattern &pattern);
/** What such a key means; nothing for a key of something else. */
std::optional<Asked> asked(std::string_view key);
/** The key of a field. */
std::string key_of(const std::string &pattern, Asked::Field field);
/** The value of a field now. */
double value_of(const Pattern &pattern, Asked::Field field);
/** The same pattern with another value; the reason when the field cannot have it, in words that go on from its name. */
std::optional<std::string> put(Pattern &pattern, Asked::Field field, double value);

} // namespace sketch
