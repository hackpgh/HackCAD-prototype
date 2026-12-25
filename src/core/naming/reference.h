/**
 * @file
 * Finding again what a person once clicked (R-HIST-005). The answer is found, likely or lost: a guess is always called
 * one, and where two parts are about equally like, there is no guess.
 */
#pragma once

#include "core/naming/names.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace naming {

/** How the parts of a likeness count; together 1. */
inline constexpr double NEIGHBOURS = 0.40, DIRECTION = 0.25, POSITION = 0.25, SIZE = 0.10;
/** How far away, as a share of the diagonal of the body, the likeness of the position ends. */
inline constexpr double REACH = 0.25;
/** A guess needs this likeness, and this much more than the second. */
inline constexpr double LIKELY = 0.80, AHEAD = 0.10;
/** What is shown as a candidate: so much likeness, and so many of them. */
inline constexpr double WORTH_SHOWING = 0.40;
inline constexpr std::size_t CANDIDATES = 3;

/** What a part looked like when it was found last. Only for guessing. */
struct Fingerprint {
    kernel::Looks looks;
    std::vector<std::string> neighbours;
    double diagonal = 0;      ///< Of the box around its body, in mm.
    std::uint32_t pieces = 1; ///< How many parts the reference stood for.
    std::uint32_t twins = 1;  ///< How many parts had its name then, with those that it did not stand for.
    friend bool operator==(const Fingerprint &, const Fingerprint &) = default;
};

/** What a step does with the pieces, when the part it needs was divided. */
enum class Takes {
    one,     ///< It needs one part.
    several, ///< It takes all of them, as a fillet.
    plane,   ///< It needs a plane, so pieces in one plane are as good as one face.
};

/** A part that someone chose. */
struct Reference {
    kernel::Part part = kernel::Part::face;
    std::string path;
    std::optional<Fingerprint> seen = {};
    Takes takes = Takes::one;
    friend bool operator==(const Reference &, const Reference &) = default;
};

/** A part that may be meant. */
struct Candidate {
    std::uint32_t number = 0;
    std::string path;
    double score = 0; ///< From 0 to 1.
};

/** What became of a reference. */
struct Outcome {
    enum class State { found, likely, lost };
    State state = State::lost;
    std::vector<std::uint32_t> numbers;  ///< The parts; none when lost.
    std::vector<Candidate> candidates;   ///< Unless found: what is most like it, the best first.
    std::string reason = {};             ///< Why it is lost, when a step is the cause: "Extrude 3 is suppressed".
    std::string maker = {};              ///< The ID of that step.
};

/** The name of a state as views have it. */
const char *name(Outcome::State state);
/** "face", "edge" or "corner". */
const char *name(kernel::Part part);

/** Whether two faces are flat, lie in one plane and look the same way. */
bool in_one_plane(const kernel::Looks &one, const kernel::Looks &other);

/** How alike a part and a fingerprint are, from 0 to 1; 0 for another form. */
double likeness(const Fingerprint &seen, const kernel::Looks &looks, const std::vector<std::string> &neighbours);

/** Looks for a part in a body. */
kernel::Result<Outcome> resolve(const Index &body, const Reference &reference);
using Resolver = std::function<kernel::Result<Outcome>(const Index &, const Reference &)>;

/** What found parts look like now; of several, the first in the order of their places. */
kernel::Result<Fingerprint> fingerprint(const Index &body, kernel::Part part, const std::vector<std::uint32_t> &numbers,
                                        std::string_view path);

} // namespace naming
