/**
 * @file
 * The step of patterns (R-FEAT-018), and what patterns and mirrors share: what a repeated step did, and doing it again.
 *
 * A copy of steps is the material they added, joined at the place of the copy, and the material they took away, cut there.
 * A copy that touches nothing of the body is left out and counted (C8); one that the member switched off is left out (C7),
 * and the others keep their places, as each is placed by its number in the grid.
 */
#include "core/eval/model_patterns.h"

#include "core/eval/model_footprints.h"

#include "core/eval/model_shapes.h"
#include "core/eval/model_steps.h"
#include "core/json.h"
#include "core/kernel/history.h"
#include "core/naming/names.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_patterns {
namespace {

using kernel::Error;
using kernel::Failure;
using kernel::Vec3;
using model_steps::dot;
using model_steps::minus;
using model_steps::plus;
using model_steps::reference;
using model_steps::refuse;
using model_steps::text_of;
using model_steps::times;
using model_steps::value;

/** The most copies in one direction, and in all (C2). */
constexpr double MOST = 1000, MOST_IN_ALL = 10000;

Vec3 cross(const Vec3 &a, const Vec3 &b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
Vec3 unit(const Vec3 &v) {
    const double length = std::sqrt(dot(v, v));
    return length > 0 ? times(v, 1 / length) : v;
}

/** A vector the step keeps as three values with a prefix, such as `d1x`, `d1y`, `d1z`. */
Vec3 vector_of(const Step &step, const std::string &prefix, Vec3 otherwise = {}) {
    if (!step.values.contains(prefix + "x"))
        return otherwise;
    return {value(step, prefix + "x"), value(step, prefix + "y"), value(step, prefix + "z")};
}

/** A count of the step: a whole number from 0 to 1000, or `bad_count`. */
kernel::Result<std::size_t> count_of(const Step &step, const std::string &name) {
    const double count = value(step, name, 1);
    if (!(count >= 0 && count <= MOST) || std::floor(count) != count)
        return Failure{Error::bad_count, "The count must be a whole number from 0 to 1000, not " + json::write(json::Value{count}) + "."};
    return static_cast<std::size_t>(count);
}

/** How far a shape reaches along a direction of length 1: from the corners of its box. */
kernel::Result<std::pair<double, double>> extent_along(const kernel::Shape &shape, const Vec3 &direction) {
    const auto measured = kernel::volume_and_box(shape);
    if (!measured)
        return measured.failure();
    double low = 1e300, high = -1e300;
    for (const double x : {measured->low.x, measured->high.x})
        for (const double y : {measured->low.y, measured->high.y})
            for (const double z : {measured->low.z, measured->high.z}) {
                const double at = dot({x, y, z}, direction);
                low = std::min(low, at);
                high = std::max(high, at);
            }
    return std::pair{low, high};
}

/** One direction of a linear pattern: where each copy goes along it, by its number from 1. */
struct Direction {
    Vec3 way;
    std::size_t count = 1;
    std::vector<double> at; ///< How far each copy is moved.
    bool refit = false;     ///< The original is placed anew, so it is taken away first.
};

/** A direction of a grid: by its spacing, or fitted evenly into a length (C4). */
kernel::Result<Direction> direction_of(const Step &step, const std::string &n, const kernel::Shape *items) {
    Direction made{.way = unit(vector_of(step, "d" + n, {1, 0, 0})), .count = 1, .at = {}, .refit = false};
    const auto count = count_of(step, "count" + n);
    if (!count)
        return count.failure();
    made.count = *count;
    if (reference(step, "fit" + n) != "yes" || !items) {
        for (std::size_t i = 0; i < made.count; ++i)
            made.at.push_back(value(step, "spacing" + n) * static_cast<double>(i));
        return made;
    }
    const auto extent = extent_along(*items, made.way);
    if (!extent)
        return extent.failure();
    const double size = extent->second - extent->first, length = value(step, "length" + n);
    const double gap = (length - static_cast<double>(made.count) * size) / static_cast<double>(made.count + 1);
    if (made.count > 0 && gap < 0)
        return Failure{Error::bad_input, "The copies do not fit into " + json::write(json::Value{length}) + " mm."};
    for (std::size_t i = 0; i < made.count; ++i)
        made.at.push_back(value(step, "from" + n) + gap * static_cast<double>(i + 1) + size * static_cast<double>(i) - extent->first);
    made.refit = true;
    return made;
}

/** A copy by its label and where it goes. */
struct Place {
    std::string label;
    kernel::Motion motion;
};

/** Where the copies go; the original is the first unless `refit`, when each is placed anew. */
kernel::Result<std::vector<Place>> places_of(const Inputs &inputs, const kernel::Shape *items, bool &refit) {
    const auto &step = inputs.step;
    const auto kind = reference(step, "kind");
    std::vector<Place> places;
    refit = false;
    if (kind == "circular" || kind == "path") {
        const auto count = count_of(step, "count");
        if (!count)
            return count.failure();
        if (kind == "circular") {
            const kernel::Axis axis{vector_of(step, "axis"), unit(vector_of(step, "axisDirection", {0, 0, 1}))};
            const double angle = value(step, "angle", 360);
            const double each = std::abs(angle) >= 360 - 1e-9 ? angle / static_cast<double>(std::max<std::size_t>(*count, 1))
                                : *count > 1                ? angle / static_cast<double>(*count - 1)
                                                            : 0;
            for (std::size_t i = 0; i < *count; ++i)
                places.push_back({std::to_string(i + 1), kernel::turned(axis, each * static_cast<double>(i))});
        } else if (*count > 0) {
            const auto path = model_shapes::path_of(inputs, "path");
            if (!path)
                return path.failure();
            const auto spots = kernel::spots_along(*path, *count);
            if (!spots)
                return spots.failure();
            const auto &first = spots->front();
            const bool follow = reference(step, "orient") == "follow";
            for (std::size_t i = 0; i < spots->size(); ++i) {
                const auto &spot = (*spots)[i];
                auto motion = kernel::shifted(minus(spot.point, first.point));
                const auto about = cross(first.tangent, spot.tangent);
                if (follow && dot(about, about) > 1e-18) {
                    const double degrees = std::atan2(std::sqrt(dot(about, about)), dot(first.tangent, spot.tangent)) * 180 / std::numbers::pi;
                    motion = kernel::then(motion, kernel::turned({spot.point, about}, degrees));
                }
                places.push_back({std::to_string(i + 1), motion});
            }
        }
        refit = *count == 0;
        return places;
    }
    if (kind != "linear")
        return Failure{Error::bad_input, "There is no kind of pattern " + kind + "."};
    const auto one = direction_of(step, "1", items);
    if (!one)
        return one.failure();
    const bool two_ways = step.values.contains("count2") || step.values.contains("d2x");
    const auto two = two_ways ? direction_of(step, "2", items) : kernel::Result<Direction>(Direction{.way = {}, .count = 1, .at = {0}, .refit = false});
    if (!two)
        return two.failure();
    if (static_cast<double>(one->count) * static_cast<double>(two->count) > MOST_IN_ALL)
        return Failure{Error::bad_count, "A pattern makes at most 10000 copies in all."};
    for (std::size_t j = 0; j < two->count; ++j)
        for (std::size_t i = 0; i < one->count; ++i)
            places.push_back({std::to_string(i + 1) + (two_ways ? "," + std::to_string(j + 1) : ""),
                              kernel::shifted(plus(times(one->way, one->at[i]), times(two->way, two->at[j])))});
    refit = one->refit || two->refit || places.empty();
    return places;
}

/** The labels that the member switched off (C7). */
std::vector<std::string> skipped(const Step &step) {
    std::vector<std::string> labels;
    const auto read = json::parse(reference(step, "skip"));
    if (const auto *list = read ? read->as<json::Array>() : nullptr)
        for (const auto &entry : *list)
            if (const auto *label = entry.as<std::string>())
                labels.push_back(*label);
    return labels;
}

/** A shape with its names after an operation on two. */
kernel::Result<Solid> after(kernel::Boolean operation, const Solid &first, const Solid &second) {
    double tolerance = 0;
    const auto made = kernel::combine_traced(operation, first.shape, second.shape, &tolerance);
    if (!made)
        return made.failure();
    return Solid{made->shape, naming::follow(made->faces, {&first.faces, &second.faces}), std::max({tolerance, first.tolerance, second.tolerance})};
}

/** The difference of two shapes, or none when nothing is left. */
kernel::Result<std::optional<Solid>> difference(const Solid &from, const Solid &without) {
    auto made = after(kernel::Boolean::cut, from, without);
    if (!made && made.failure().error == Error::empty_result)
        return std::optional<Solid>{};
    if (!made)
        return made.failure();
    return std::optional<Solid>{std::move(*made)};
}

/** The body without what the repeated steps did, for a pattern that places the original anew. */
kernel::Result<Solid> undone(const Inputs &inputs, const std::vector<Piece> &pieces) {
    if (inputs.repeated.size() == 1 && inputs.repeated.front().second == inputs.body && inputs.repeated.front().first)
        return *inputs.repeated.front().first;
    Solid body = *inputs.body;
    for (const auto &piece : pieces) {
        if (piece.added) {
            auto cut = after(kernel::Boolean::cut, body, *piece.added);
            if (!cut)
                return cut.failure();
            body = std::move(*cut);
        }
        if (piece.removed) {
            auto joined = after(kernel::Boolean::join, body, *piece.removed);
            if (!joined)
                return joined.failure();
            body = std::move(*joined);
        }
    }
    return body;
}

/** Copies of the steps that the pattern repeats. */
kernel::Result<Solid> of_steps(const Inputs &inputs) {
    const auto pieces = pieces_of(inputs);
    if (!pieces)
        return pieces.failure();
    const kernel::Shape *items = nullptr;
    for (const auto &piece : *pieces)
        if (!items)
            items = piece.added ? &piece.added->shape : piece.removed ? &piece.removed->shape : nullptr;
    bool refit = false;
    const auto places = places_of(inputs, items, refit);
    if (!places)
        return places.failure();
    const auto start = refit ? undone(inputs, *pieces) : kernel::Result<Solid>(*inputs.body);
    if (!start)
        return start.failure();
    Solid body = *start;
    const auto off = skipped(inputs.step);
    std::size_t missing = 0;
    for (std::size_t i = refit ? 0 : 1; i < places->size(); ++i) {
        const auto &place = (*places)[i];
        if (std::find(off.begin(), off.end(), place.label) != off.end())
            continue;
        bool missed = false;
        const auto copy = with_copy(body, *pieces, place.motion, inputs.step.id, place.label, &missed);
        if (!copy)
            return copy.failure();
        body = *copy;
        missing += missed ? 1 : 0;
    }
    body.check = missing ? missing_text(missing) : std::string();
    return body;
}

/** Where the copies of a library part stand after the pattern of its body: null when the body is not one. */
std::shared_ptr<const std::vector<Copy>> copies_at(const Inputs &inputs, const std::vector<Place> &places, bool refit) {
    const auto &had = inputs.body->copies;
    if (!had)
        return {};
    const auto off = skipped(inputs.step);
    auto all = refit ? std::vector<Copy>{} : *had;
    for (std::size_t i = refit ? 0 : 1; i < places.size(); ++i)
        if (i == 0 || std::find(off.begin(), off.end(), places[i].label) == off.end())
            for (const auto &copy : *had)
                all.push_back({kernel::then(copy.at, places[i].motion), inputs.step.id, copy.label + (copy.label.empty() ? "" : ".") + places[i].label});
    return std::make_shared<const std::vector<Copy>>(std::move(all));
}

/** Copies of the whole body. */
kernel::Result<Solid> of_body(const Inputs &inputs) {
    bool refit = false;
    const auto places = places_of(inputs, &inputs.body->shape, refit);
    if (!places)
        return places.failure();
    const auto off = skipped(inputs.step);
    std::vector<Solid> copies;
    for (std::size_t i = 1; i < places->size(); ++i) {
        const auto &place = (*places)[i];
        if (std::find(off.begin(), off.end(), place.label) != off.end())
            continue;
        auto copy = copy_of(*inputs.body, place.motion, inputs.step.id, place.label);
        if (!copy)
            return copy.failure();
        copies.push_back(std::move(*copy));
    }
    if (places->empty()) {
        const auto none = kernel::gathered({});
        if (!none)
            return none.failure();
        return Solid{none->shape, {}, 0, {}, 0, {}, copies_at(inputs, *places, true)};
    }
    auto first = kernel::Result<Solid>(*inputs.body);
    if (refit) // fitted evenly: the first copy is placed anew too
        first = copy_of(*inputs.body, places->front().motion, inputs.step.id, places->front().label);
    if (!first)
        return first.failure();
    const auto made = with_bodies(*first, copies, reference(inputs.step, "merge") == "yes");
    if (!made)
        return made;
    auto all = *made;
    all.copies = copies_at(inputs, *places, refit);
    return all;
}

} // namespace

std::string missing_text(std::size_t count) {
    return std::to_string(count) + (count == 1 ? " copy does not" : " copies do not") + " touch the part.";
}

kernel::Result<std::vector<Piece>> pieces_of(const Inputs &inputs) {
    if (inputs.repeated.empty())
        return Failure{Error::bad_input, "It repeats no step."};
    std::vector<Piece> pieces;
    for (const auto &[before, now] : inputs.repeated) {
        if (!now)
            return Failure{Error::lost_reference, "A step that it repeats has no result."};
        Piece piece;
        if (!before) {
            piece.added = *now;
        } else {
            auto added = difference(*now, *before);
            if (!added)
                return added.failure();
            auto removed = difference(*before, *now);
            if (!removed)
                return removed.failure();
            piece = {std::move(*added), std::move(*removed)};
        }
        pieces.push_back(std::move(piece));
    }
    return pieces;
}

kernel::Result<Solid> copy_of(const Solid &body, const kernel::Motion &motion, std::string_view step, std::string_view label) {
    const auto made = kernel::placed(body.shape, motion);
    if (!made)
        return made.failure();
    const auto names = naming::follow(made->faces, {&body.faces});
    return Solid{made->shape, naming::copied(names, step, label), body.tolerance, {}, 0};
}

kernel::Result<Solid> with_copy(const Solid &body, const std::vector<Piece> &pieces, const kernel::Motion &motion,
                                std::string_view step, std::string_view label, bool *missed) {
    Solid result = body;
    bool touched = false;
    for (const auto &piece : pieces)
        for (const auto &[part, operation] : {std::pair{&piece.added, kernel::Boolean::join}, std::pair{&piece.removed, kernel::Boolean::cut}}) {
            if (!*part)
                continue;
            const auto copy = copy_of(**part, motion, step, label);
            if (!copy)
                return copy.failure();
            const auto apart = kernel::gap(result.shape, copy->shape);
            if (!apart)
                return apart.failure();
            if (*apart > 0)
                continue;
            auto made = after(operation, result, *copy);
            if (!made && made.failure().error == Error::empty_result)
                return Failure{Error::empty_result, "Copy " + std::string(label) + " takes away the whole body."};
            if (!made)
                return made.failure();
            result = std::move(*made);
            touched = true;
        }
    if (missed)
        *missed = !touched;
    return result;
}

kernel::Result<Solid> with_bodies(const Solid &body, const std::vector<Solid> &copies, bool merge) {
    if (!merge) {
        std::vector<kernel::Shape> shapes{body.shape};
        std::vector<const naming::FaceNames *> names{&body.faces};
        for (const auto &copy : copies) {
            shapes.push_back(copy.shape);
            names.push_back(&copy.faces);
        }
        const auto made = kernel::gathered(shapes);
        if (!made)
            return made.failure();
        return Solid{made->shape, naming::follow(made->faces, names), body.tolerance, {}, 0};
    }
    Solid result = body;
    for (const auto &copy : copies) {
        auto made = after(kernel::Boolean::join, result, copy);
        if (!made)
            return made.failure();
        result = std::move(*made);
    }
    result.check = kernel::solid_count(result.shape) > 1 ? std::string(APART) : std::string();
    return result;
}

bool places_all(const Step &step) {
    const auto none = [&](const char *count) { return value(step, count, 1) == 0; };
    if (reference(step, "kind") != "linear")
        return none("count");
    return none("count1") || none("count2") || reference(step, "fit1") == "yes" || reference(step, "fit2") == "yes";
}

std::size_t copies_of(const Step &step) {
    const bool linear = reference(step, "kind") == "linear";
    const auto one = count_of(step, linear ? "count1" : "count"), two = linear ? count_of(step, "count2") : kernel::Result<std::size_t>(std::size_t{1});
    if (step.problem || !one || !two)
        return 1; // its report says what is wrong
    const bool two_ways = linear && (step.values.contains("count2") || step.values.contains("d2x"));
    const auto off = skipped(step);
    std::size_t copies = 0;
    for (std::size_t j = 0; j < *two; ++j)
        for (std::size_t i = 0; i < *one; ++i)
            if (const auto label = std::to_string(i + 1) + (two_ways ? "," + std::to_string(j + 1) : "");
                i + j == 0 || std::find(off.begin(), off.end(), label) == off.end())
                ++copies;
    return copies;
}

void place_pattern(Plan &plan, Step step, std::string_view part) {
    const auto body = reference(step, "body");
    const auto made = step;
    onto_body(plan, std::move(step), part);
    if (made.repeats.empty())
        model_footprints::add_copies(plan, made, body, part);
}

kernel::Result<Solid> pattern(const Inputs &inputs) {
    if (!inputs.body)
        return Failure{Error::bad_input, "There is no body before it."};
    return inputs.step.repeats.empty() ? of_body(inputs) : of_steps(inputs);
}

void take_items(Step &step, const core::Feature &feature, const Plan &plan, std::string_view part) {
    const auto &params = feature.params;
    const auto *items = text_of(params, "items");
    if (!items || *items == "body") {
        model_steps::take_body(step, params, plan, part);
        return;
    }
    if (*items != "steps")
        return refuse(step, Error::bad_input, "It repeats a body or steps, not " + *items + ".");
    const auto given = params.find("steps");
    const auto *list = given == params.end() ? nullptr : given->second.as<json::Array>();
    if (!list || list->empty())
        return refuse(step, Error::bad_input, "It names no step to repeat.");
    for (const auto &entry : *list) {
        const auto *id = entry.as<std::string>();
        if (!id)
            return refuse(step, Error::bad_input, "A step to repeat is not named by its ID.");
        std::string body;
        for (const auto &one : plan.bodies)
            if (one.part == part)
                for (const auto &done : one.steps)
                    if (done.id == *id)
                        body = one.id;
        if (body.empty())
            return refuse(step, Error::lost_reference, "The step " + *id + " that it repeats is not before it.");
        if (const auto first = step.references.find("body"); first != step.references.end() && first->second != body)
            return refuse(step, Error::bad_input, "The steps that it repeats are on different bodies.");
        step.references["body"] = body;
        step.repeats.push_back(*id);
    }
}

void read_pattern(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    const auto &params = feature.params;
    take_items(step, feature, plan, part);
    const auto *kind = text_of(params, "kind");
    step.references["kind"] = kind ? *kind : "linear";
    const auto take_vector = [&](const std::string &name, const std::string &prefix, const json::Value *from) {
        const auto *given = from ? from->member(name) : nullptr;
        if (!from) {
            const auto found = params.find(name);
            given = found == params.end() ? nullptr : &found->second;
        }
        const auto numbers = model_steps::numbers_of(given, 3);
        if (numbers.empty())
            return;
        step.values[prefix + "x"] = numbers[0];
        step.values[prefix + "y"] = numbers[1];
        step.values[prefix + "z"] = numbers[2];
    };
    take_vector("direction1", "d1", nullptr);
    take_vector("direction2", "d2", nullptr);
    for (const std::string n : {"1", "2"}) {
        if (const auto fit = params.find("fit" + n); fit != params.end())
            if (const auto *on = fit->second.as<bool>(); on && *on)
                step.references["fit" + n] = "yes";
        if (const auto from = params.find("from" + n); from != params.end())
            if (const auto *number = from->second.as<double>())
                step.values["from" + n] = *number;
    }
    if (const auto axis = params.find("axis"); axis != params.end()) {
        take_vector("origin", "axis", &axis->second);
        take_vector("direction", "axisDirection", &axis->second);
    }
    if (const auto merge = params.find("merge"); merge != params.end())
        if (const auto *on = merge->second.as<bool>(); on && *on)
            step.references["merge"] = "yes";
    if (const auto *orient = text_of(params, "orient"))
        step.references["orient"] = *orient;
    if (const auto skip = params.find("skip"); skip != params.end())
        step.references["skip"] = json::write(skip->second);
    if (step.references["kind"] == "path")
        model_shapes::take_path(step, params, model, plan, "path");
}

} // namespace eval::model_patterns
