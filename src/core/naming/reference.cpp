/**
 * @file
 * Found, likely or lost.
 */
#include "core/naming/reference.h"

#include "core/kernel/face.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <numeric>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace naming {
namespace {

using kernel::Form;
using kernel::Looks;
using kernel::Part;
using kernel::Vec3;

double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 minus(const Vec3 &a, const Vec3 &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }

/** A number without the last digits, which differ between systems. */
double rounded(double value) { return std::round(value * 1e6) / 1e6 + 0.0; }
Vec3 rounded(const Vec3 &v) { return {rounded(v.x), rounded(v.y), rounded(v.z)}; }

/** Whether flat faces lie in one plane and look the same way. */
kernel::Result<bool> in_one_plane(const Index &body, const std::vector<std::uint32_t> &faces) {
    const auto looks = kernel::looks(body.shape(), Part::face, faces);
    if (!looks)
        return looks.failure();
    return std::all_of(looks->begin(), looks->end(), [&](const Looks &one) { return naming::in_one_plane(one, looks->front()); });
}

/** The parts that a name means for certain; none when it does not. */
kernel::Result<std::vector<std::uint32_t>> certain(const Index &body, const Reference &reference) {
    using Numbers = std::vector<std::uint32_t>;
    if (is_weak(reference.path) || reference.path.empty())
        return Numbers{};
    auto named = body.find(reference.part, reference.path);
    if (named.empty())
        return named;
    if (named.size() == 1) {
        // One of several pieces was chosen, and one is left: it may be another one.
        const bool may_differ = reference.seen && reference.seen->pieces == 1 && reference.seen->twins > 1 &&
                                body.neighbours(reference.part, named.front()) != reference.seen->neighbours;
        return may_differ ? Numbers{} : named;
    }
    // The piece that still has the neighbours of the part that was chosen is that part, whatever was cut off it.
    if (reference.seen && reference.seen->pieces == 1) {
        Numbers same;
        std::copy_if(named.begin(), named.end(), std::back_inserter(same), [&](std::uint32_t number) {
            return body.neighbours(reference.part, number) == reference.seen->neighbours;
        });
        if (same.size() == 1)
            return same;
        if (same.size() > 1 && reference.takes == Takes::one)
            return Numbers{}; // only a number would tell them apart
    }
    if (reference.takes == Takes::several)
        return named;
    if (reference.takes == Takes::plane && reference.part == Part::face) {
        const auto flat = in_one_plane(body, named);
        if (!flat)
            return flat.failure();
        if (*flat)
            return named;
    }
    return Numbers{};
}

} // namespace

bool in_one_plane(const Looks &one, const Looks &other) {
    return one.form == Form::flat && other.form == Form::flat && one.direction && other.direction &&
           dot(*one.direction, *other.direction) > 1 - 1e-9 &&
           std::abs(dot(minus(one.centre, other.centre), *other.direction)) < 1e-5;
}

const char *name(Outcome::State state) {
    return state == Outcome::State::found ? "found" : state == Outcome::State::likely ? "likely" : "lost";
}

const char *name(Part part) { return part == Part::face ? "face" : part == Part::edge ? "edge" : "corner"; }

double likeness(const Fingerprint &seen, const Looks &looks, const std::vector<std::string> &neighbours) {
    if (seen.looks.form != looks.form)
        return 0;
    std::vector<std::string> shared;
    std::set_intersection(seen.neighbours.begin(), seen.neighbours.end(), neighbours.begin(), neighbours.end(),
                          std::back_inserter(shared));
    const auto all = seen.neighbours.size() + neighbours.size() - shared.size();
    const double around = all == 0 ? 1 : static_cast<double>(shared.size()) / static_cast<double>(all);

    double direction = 1;
    if (seen.looks.direction && looks.direction) {
        direction = dot(*seen.looks.direction, *looks.direction);
        direction = std::clamp(looks.one_way ? direction : std::abs(direction), 0.0, 1.0);
    }
    const auto way = minus(looks.centre, seen.looks.centre);
    const double reach = REACH * seen.diagonal;
    const double position = reach > 0 ? std::max(0.0, 1 - std::sqrt(dot(way, way)) / reach) : 0;
    const double larger = std::max(seen.looks.size, looks.size);
    const double size = larger > 0 ? std::min(seen.looks.size, looks.size) / larger : 1;
    return NEIGHBOURS * around + DIRECTION * direction + POSITION * position + SIZE * size;
}

kernel::Result<Outcome> resolve(const Index &body, const Reference &reference) {
    auto numbers = certain(body, reference);
    if (!numbers)
        return numbers.failure();
    Outcome outcome;
    if (!numbers->empty()) {
        outcome.state = Outcome::State::found;
        outcome.numbers = std::move(*numbers);
        return outcome;
    }
    if (!reference.seen)
        return outcome;

    std::vector<std::uint32_t> all;
    for (std::uint32_t i = 1; i <= body.count(reference.part); ++i)
        if (reference.part != Part::edge || !body.is_seam(i))
            all.push_back(i);
    const auto looks = kernel::looks(body.shape(), reference.part, all);
    if (!looks)
        return looks.failure();
    struct Scored {
        std::size_t at;
        double score;
        Vec3 place;
    };
    std::vector<Scored> scored;
    for (std::size_t i = 0; i < all.size(); ++i)
        if ((*looks)[i].form == reference.seen->looks.form)
            scored.push_back({i, rounded(likeness(*reference.seen, (*looks)[i], body.neighbours(reference.part, all[i]))),
                              rounded((*looks)[i].centre)});
    // Equal ones by place, never by number (R-HIST-005 C13).
    std::sort(scored.begin(), scored.end(), [](const Scored &a, const Scored &b) {
        return std::tuple(-a.score, a.place.x, a.place.y, a.place.z) < std::tuple(-b.score, b.place.x, b.place.y, b.place.z);
    });
    if (!scored.empty() && scored[0].score >= LIKELY && (scored.size() == 1 || scored[0].score >= scored[1].score + AHEAD)) {
        outcome.state = Outcome::State::likely;
        outcome.numbers = {all[scored[0].at]};
    }
    for (const auto &one : scored) {
        if (outcome.candidates.size() == CANDIDATES || one.score < WORTH_SHOWING)
            break;
        auto path = body.full_path(reference.part, all[one.at]);
        if (!path)
            return path.failure();
        outcome.candidates.push_back({all[one.at], std::move(*path), one.score});
    }
    return outcome;
}

kernel::Result<Fingerprint> fingerprint(const Index &body, Part part, const std::vector<std::uint32_t> &numbers,
                                        std::string_view path) {
    const auto looks = kernel::looks(body.shape(), part, numbers);
    if (!looks)
        return looks.failure();
    const auto diagonal = kernel::diagonal(body.shape());
    if (!diagonal)
        return diagonal.failure();
    if (looks->empty())
        return kernel::Failure{kernel::Error::bad_input, "There is nothing to look at."};
    const auto first = std::min_element(looks->begin(), looks->end(), [](const Looks &a, const Looks &b) {
        const auto p = rounded(a.centre), q = rounded(b.centre);
        return std::tuple(p.x, p.y, p.z) < std::tuple(q.x, q.y, q.z);
    });
    Fingerprint seen{*first, body.neighbours(part, numbers[static_cast<std::size_t>(first - looks->begin())]),
                     rounded(*diagonal), static_cast<std::uint32_t>(numbers.size()),
                     static_cast<std::uint32_t>(std::max<std::size_t>(1, body.find(part, path).size()))};
    seen.looks.centre = rounded(seen.looks.centre);
    seen.looks.size = rounded(seen.looks.size);
    if (seen.looks.direction) // an axis has no front, and the kernel may turn it round
        seen.looks.direction = rounded(seen.looks.one_way ? *seen.looks.direction : kernel::pointing_up(*seen.looks.direction));
    return seen;
}

} // namespace naming
