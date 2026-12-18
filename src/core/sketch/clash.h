/**
 * @file
 * Why a new rule cannot hold beside those that are there, and what would make room for it (R-SKT-023, R-SKT-024).
 */
#pragma once

#include "core/sketch/sketch.h"
#include "core/sketch/words.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace sketch {

/** A piece of a sentence, and the rules that it names; none for the words between. */
struct Said {
    std::string text;
    std::vector<std::string> rules = {};
};

/** One way to make room for a new rule. */
struct Way {
    std::vector<std::string> rules; ///< IDs of what goes. All of one line of the list, such as an equal set, go together.
    std::string text;               ///< What goes, such as `right half is 30`.
    Sketch sketch;                  ///< What the sketch is then, with the new rule.
};

/** Why a rule was not added. */
struct Clash {
    std::string why;                     ///< For the member.
    std::vector<std::string> rules = {}; ///< IDs of the rules that it fights with: no smaller set of them does. Empty for another reason.
    std::vector<Said> said = {};         ///< `why` in pieces.
    std::vector<Way> ways = {};          ///< What makes room for the new rule; what was added last comes first.
    std::string keep_new = {};           ///< The new rule in short, such as `50`; empty when it is no dimension.
    std::string keep_old = {};           ///< The size that stays, such as `60`; empty likewise.
    Row added = {};                      ///< The new rule as the list would have it, without IDs.
    bool more = false;                   ///< The ways were not looked for to the end: there may be others after them.
};

/** How far the ways out of a clash are looked for: the first at once, the others beside the window (#177). */
struct Looking {
    std::size_t most = 0;            ///< Ways at most, after which `more` is set when others may follow; 0 for all.
    std::function<bool()> stop = {}; ///< Asked before each way and each try: when it says so, the search ends and its result is not wanted.
};

/** A part with more entities is large: it takes a while to solve. */
inline constexpr std::size_t LARGE = 50;

/**
 * Solves a sketch, of which `added` is the new rule; nothing when it has no solution, or only one in which something has shrunk to a
 * point. `thorough` tries longer with a large one.
 */
std::optional<Sketch> solved(const Sketch &part, const Constraint &added, bool thorough);

/** Whether the new rules, which the sketch has already, fight with what is close by. Much sooner known than for a whole large sketch. */
bool fight_nearby(const Sketch &sketch, const std::vector<Constraint> &added);

/** What is known of a large part that solved() has no quick solution for. */
struct Verdict {
    std::optional<Sketch> done; ///< The solution, when there is one after all.
    bool sure;                  ///< Whether the rest of it needs no other look.
};
Verdict judged(const Sketch &part, const Constraint &added);

/** The entities that some rules name, each once. */
std::vector<std::string> entities_of(const std::vector<Constraint> &rules);

/**
 * The sketch with the new rule, after some others are taken out; nothing when it does not fit then either. `patient`: a large part
 * that the quick solver does not settle is solved patiently too, which takes longer.
 */
using Without = std::function<std::optional<Sketch>(const std::vector<std::string> &, bool patient)>;

/**
 * Explains why `added` cannot hold in `sketch`, which is without them. `was` is the size that the first one had or has now. Without
 * `without` no ways out are looked for. When `holds` is given, a fight is not yet sure: unless the thorough solver shows it in a part,
 * `holds` is asked, and when it finds a solution of the whole after all there is no clash. `looking` stops the ways early; those it finds are
 * the first of those that a search to the end finds, in the same order.
 */
std::optional<Clash> explained(const Sketch &sketch, const std::vector<Constraint> &added, std::optional<double> was, const Without &without,
                               const std::function<bool()> &holds, const Length &length, const Words &words, const Looking &looking = {});

} // namespace sketch
