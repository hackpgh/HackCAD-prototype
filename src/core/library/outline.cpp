// The edges are drawn into a sketch, whose regions fill the silhouette without gaps. What has a region on one side only is the
// outer outline; the rest is inside.
#include "core/library/outline.h"

#include "core/drawing/lines.h"
#include "core/kernel/kernel.h"
#include "core/kernel/project.h"
#include "core/sketch/regions.h"
#include "core/sketch/spline.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace library {
namespace {

using Form = kernel::Shadow::Form;
using sketch::Kind;
using sketch::Vec;

/** Two curves closer than this are the same, in mm; the kernel gives points of curves less exactly than ends of lines. */
constexpr double SAME = 1e-4;
/** An edge inside is on the outline when it is nearer than this, in mm: other points of the same curve may be up to this far off. */
constexpr double ON_IT = 1e-3;
/** An outline that is narrower or lower than this encloses nothing that can be made, in mm. */
constexpr double HAIR = 1e-2;
/** Places along a curve at which two are compared. */
constexpr int LOOKS = 64;

/** From where to where a stroke is meant, in the parameter of its curves: for a spline, piece number plus the share of that piece. */
using Span = std::pair<double, double>;

Vec point(const std::vector<double> &numbers, std::size_t i) { return {numbers[i], numbers[i + 1]}; }

/** A stroke as curves, in order. */
std::vector<sketch::Curve> curves_of(const Stroke &stroke) {
    sketch::Sketch alone;
    const auto id = add_stroke(alone, stroke);
    return sketch::curves_of(alone, *alone.find(id));
}

/** The point of curves at a place along them, from 0 to their count. */
Vec at(const std::vector<sketch::Curve> &curves, double place) {
    const auto last = static_cast<double>(curves.size()) - 1;
    const double piece = std::clamp(std::floor(place), 0.0, last);
    const auto &curve = curves[static_cast<std::size_t>(piece)];
    return curve.at(curve.from + (curve.to - curve.from) * (place - piece));
}

double away(const std::vector<sketch::Curve> &curves, Vec from) {
    double least = std::numeric_limits<double>::max();
    for (const auto &curve : curves)
        least = std::min(least, sketch::length(curve.at(curve.nearest(from)) - from));
    return least;
}

/** Whether one curve lies on others all along. */
bool lies_on(const std::vector<sketch::Curve> &one, const std::vector<sketch::Curve> &others) {
    for (int i = 0; i <= LOOKS; ++i)
        if (away(others, at(one, static_cast<double>(one.size()) * i / LOOKS)) > SAME)
            return false;
    return true;
}

/** The visible edges as strokes, joined, each once. */
std::vector<Stroke> joined(const std::vector<kernel::SeenEdge> &edges) {
    std::vector<Stroke> result;
    std::vector<std::vector<sketch::Curve>> bent; // the splines so far
    for (const auto &mark : core::drawing::tidied(edges)) {
        const auto &numbers = mark.shape.numbers;
        Stroke stroke;
        switch (mark.shape.form) {
        case Form::point:
            continue; // an edge seen end-on ends other edges or shows nothing
        case Form::line:
            stroke = {.kind = Kind::line, .numbers = numbers};
            break;
        case Form::circle:
            stroke = {.kind = Kind::circle, .numbers = numbers};
            break;
        case Form::arc:
            stroke = {.kind = Kind::arc, .numbers = {numbers[0], numbers[1], numbers[2], numbers[3], numbers[3] + core::drawing::sweep_of(mark.shape)}};
            break;
        case Form::ellipse:
            stroke = {.kind = Kind::ellipse, .numbers = numbers};
            break;
        case Form::curve: {
            stroke.kind = Kind::spline;
            for (std::size_t i = 0; i + 1 < numbers.size(); i += 2)
                stroke.through.push_back(point(numbers, i));
            if (mark.shape.closed)
                stroke.through.back() = stroke.through.front();
            double longest = 0;
            for (const auto &one : stroke.through)
                longest = std::max(longest, sketch::length(one - stroke.through.front()));
            if (longest <= SAME)
                continue;
            const auto curves = curves_of(stroke);
            if (std::any_of(bent.begin(), bent.end(), [&](const auto &other) { return lies_on(curves, other); }))
                continue;
            bent.push_back(curves);
            break;
        }
        }
        result.push_back(std::move(stroke));
    }
    return result;
}

/** The part of a stroke along a span of it. A part of an ellipse or a spline becomes a spline through as many points as any curve. */
Stroke part_of(const Stroke &whole, const Span &span) {
    const auto curves = curves_of(whole);
    const auto count = static_cast<double>(curves.size());
    constexpr double ALL = 1e-9;
    if (span.second - span.first >= count - ALL)
        return whole;
    const auto place = [&](double t) { return at(curves, t > count ? t - count : t); }; // past the seam of a closed one
    const Vec from = place(span.first), to = place(span.second);
    if (whole.kind == Kind::line)
        return {.kind = Kind::line, .numbers = {from.x, from.y, to.x, to.y}};
    if (whole.kind == Kind::circle || whole.kind == Kind::arc) {
        const auto &curve = curves.front();
        const double turn = curve.to - curve.from;
        return {.kind = Kind::arc, .numbers = {whole.numbers[0], whole.numbers[1], whole.numbers[2], curve.from + turn * span.first, curve.from + turn * span.second}};
    }
    Stroke part{.kind = Kind::spline, .numbers = {}};
    for (int i = 0; i < kernel::SAMPLES; ++i)
        part.through.push_back(place(span.first + (span.second - span.first) * i / (kernel::SAMPLES - 1)));
    return part;
}

/** Spans in order, those that touch joined; on a closed stroke also over its seam. There they may start any number of turns on. */
std::vector<Span> merged(std::vector<Span> spans, double count, bool closed) {
    constexpr double TOUCH = 1e-6;
    if (closed)
        for (auto &span : spans) {
            const double turns = std::floor(span.first / count + TOUCH) * count;
            span = {span.first - turns, span.second - turns};
        }
    std::sort(spans.begin(), spans.end());
    std::vector<Span> result;
    for (const auto &span : spans)
        if (!result.empty() && span.first <= result.back().second + TOUCH)
            result.back().second = std::max(result.back().second, span.second);
        else
            result.push_back(span);
    while (closed && result.size() > 1 && result.back().second >= count + result.front().first - TOUCH) {
        result.back().second = std::max(result.back().second, count + result.front().second);
        result.erase(result.begin());
    }
    return result;
}

/** What of a stroke is not on the outer outline. */
std::vector<Stroke> inside(const Stroke &stroke, const std::vector<sketch::Curve> &outer) {
    const auto curves = curves_of(stroke);
    const auto count = static_cast<double>(curves.size());
    // Where the outline comes onto the stroke or leaves it are ends of the outline's pieces, or of the stroke.
    std::vector<double> cuts{0, count};
    for (const auto &curve : outer)
        for (const auto end : {curve.at(curve.from), curve.at(curve.to)})
            for (std::size_t i = 0; i < curves.size(); ++i) {
                const auto &on = curves[i];
                const double t = on.nearest(end);
                if (sketch::length(on.at(t) - end) <= SAME)
                    cuts.push_back(static_cast<double>(i) + std::clamp((t - on.from) / (on.to - on.from), 0.0, 1.0));
            }
    std::sort(cuts.begin(), cuts.end());
    std::vector<Span> left;
    for (std::size_t i = 1; i < cuts.size(); ++i) {
        const double from = cuts[i - 1], to = cuts[i];
        if (sketch::length(at(curves, from) - at(curves, to)) <= SAME && sketch::length(at(curves, (from + to) / 2) - at(curves, from)) <= SAME)
            continue;
        const bool on = away(outer, at(curves, from + (to - from) * 0.5)) <= ON_IT && away(outer, at(curves, from + (to - from) * 0.23)) <= ON_IT;
        if (!on)
            left.emplace_back(from, to);
    }
    const bool closed = curves.size() == 1 ? curves.front().closed() : sketch::length(at(curves, 0) - at(curves, count)) <= SAME;
    std::vector<Stroke> result;
    for (const auto &span : merged(std::move(left), count, closed))
        result.push_back(part_of(stroke, span));
    return result;
}

} // namespace

std::string add_stroke(sketch::Sketch &sketch, const Stroke &stroke) {
    std::vector<std::string> through;
    for (std::size_t i = 0; i < stroke.through.size(); ++i) {
        const auto &at = stroke.through[i];
        const auto &first = stroke.through.front();
        if (i > 0 && i + 1 == stroke.through.size() && at.x == first.x && at.y == first.y) {
            through.push_back(through.front());
            continue;
        }
        through.push_back(sketch::new_entity(sketch, Kind::point));
        sketch.entities.push_back({.id = through.back(), .kind = Kind::point, .numbers = {at.x, at.y}});
    }
    auto id = sketch::new_entity(sketch, stroke.kind);
    sketch.entities.push_back({.id = id, .kind = stroke.kind, .numbers = stroke.numbers, .through = std::move(through)});
    return id;
}

std::optional<Strokes> strokes_of(const std::vector<kernel::SeenEdge> &edges) {
    std::vector<kernel::SeenEdge> all, sharp;
    for (const auto &edge : edges)
        if (!edge.hidden) {
            all.push_back(edge);
            if (!edge.smooth)
                sharp.push_back(edge);
        }
    sketch::Sketch drawn;
    std::map<std::string, Stroke> by_id;
    std::vector<std::string> order;
    for (const auto &stroke : joined(all)) {
        order.push_back(add_stroke(drawn, stroke));
        by_id.emplace(order.back(), stroke);
    }

    // Each piece is walked once for each region beside it, in one direction or the other.
    struct Walked {
        std::string entity;
        Span span;
        int times = 0;
    };
    std::vector<Walked> walked;
    for (const auto &region : sketch::regions(drawn).list)
        for (const auto &outline : region.pieces)
            for (const auto &piece : outline) {
                const auto curves = sketch::curves_of(drawn, *drawn.find(piece.entity));
                std::size_t number = 0; // which curve of a spline
                while (number + 1 < curves.size() && sketch::length(curves[number].middle - piece.curve.middle) > 0)
                    ++number;
                const auto &curve = curves[number];
                const auto place = [&](double t) { return static_cast<double>(number) + (t - curve.from) / (curve.to - curve.from); };
                const Span span{std::min(place(piece.from), place(piece.to)), std::max(place(piece.from), place(piece.to))};
                constexpr double CLOSE = 1e-9;
                const auto same = std::find_if(walked.begin(), walked.end(), [&](const Walked &one) {
                    return one.entity == piece.entity && std::abs(one.span.first - span.first) < CLOSE && std::abs(one.span.second - span.second) < CLOSE;
                });
                if (same == walked.end())
                    walked.push_back({piece.entity, span, 1});
                else
                    ++same->times;
            }

    Strokes result;
    std::vector<sketch::Curve> outer;
    Vec low{std::numeric_limits<double>::max(), std::numeric_limits<double>::max()}, high = low * -1;
    for (const auto &id : order) {
        std::vector<Span> spans;
        for (const auto &one : walked)
            if (one.entity == id && one.times == 1)
                spans.push_back(one.span);
        const auto &stroke = by_id.at(id);
        const auto curves = curves_of(stroke);
        const auto count = static_cast<double>(curves.size());
        const bool closed = stroke.kind == Kind::circle || stroke.kind == Kind::ellipse || (curves.size() > 1 && sketch::length(at(curves, 0) - at(curves, count)) <= SAME);
        for (const auto &span : merged(std::move(spans), count, closed)) {
            result.outer.push_back(part_of(stroke, span));
            for (const auto &curve : curves_of(result.outer.back())) {
                outer.push_back(curve);
                for (int i = 0; i <= LOOKS; ++i) {
                    const auto p = curve.at(curve.from + (curve.to - curve.from) * i / LOOKS);
                    low = {std::min(low.x, p.x), std::min(low.y, p.y)};
                    high = {std::max(high.x, p.x), std::max(high.y, p.y)};
                }
            }
        }
    }
    if (result.outer.empty() || high.x - low.x <= HAIR || high.y - low.y <= HAIR)
        return std::nullopt;
    for (const auto &stroke : joined(sharp)) {
        auto rest = inside(stroke, outer);
        std::move(rest.begin(), rest.end(), std::back_inserter(result.inner));
    }
    return result;
}

} // namespace library
