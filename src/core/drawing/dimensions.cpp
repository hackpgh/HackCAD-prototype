#include "core/drawing/dimensions.h"

#include "core/attach/corner.h"
#include "core/drawing/dimension_layout.h"
#include "core/drawing/hole_tables.h"
#include "core/drawing/ring.h"
#include "core/drawing/sections.h"
#include "core/drawing/sizes.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/measure.h"
#include "core/kernel/project.h"
#include "core/marks/face_marks.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::drawing {
namespace {

using Form = Measured::Form;
using kernel::Point2;
using State = Found::State;

/** Two lengths that differ by less are the same (mm), and two directions whose cross product is less are parallel. */
constexpr double SAME = 1e-4, PARALLEL = 2e-5;
/** How near a line of a view an edge has to be to lie on it (mm of the model). */
constexpr double ON_LINE = 0.01;
/** How long a command waits for the bodies as they were (R-DRW-004 C4). */
constexpr std::chrono::milliseconds PATIENCE{100};

constexpr const char *TILTED = "This edge is not seen at its true length here · Dimension it in another view";
constexpr const char *CURVED = "Only straight edges, circles and arcs can be dimensioned";
constexpr const char *TOGETHER = "These lie on one another in this view · Pick two that are apart";

double dot(const Point2 &a, const Point2 &b) { return a.x * b.x + a.y * b.y; }
Point2 minus(const Point2 &a, const Point2 &b) { return {a.x - b.x, a.y - b.y}; }
double length(const Point2 &a) { return std::hypot(a.x, a.y); }

/** An edge or a corner as a view sees it. */
struct Seen {
    enum class Kind { line, round, point };
    Kind kind = Kind::point;
    Point2 a, b; ///< The ends of a line; `a` is the point, or the centre of a round one.
    double radius = 0, start = 0, sweep = 0;

    std::vector<Point2> ends() const { return kind == Kind::line ? std::vector{a, b} : std::vector{a}; }
    Point2 way() const {
        const double size = length(minus(b, a));
        return {(b.x - a.x) / size, (b.y - a.y) / size};
    }
};

/** An edge in a view, or why it cannot be measured there. */
std::variant<Seen, std::string> see(const kernel::Shape &shape, std::uint32_t edge, const kernel::Look &look) {
    const auto shadows = kernel::project(shape, {edge}, plane_of(look));
    const auto size = kernel::size_of(shape, kernel::Part::edge, edge);
    if (!shadows || shadows->empty() || !size)
        return CURVED;
    const auto &shadow = shadows->front();
    const auto &n = shadow.numbers;
    const bool line = size->form == kernel::Form::line, round = size->form == kernel::Form::circle;
    if (!line && !round)
        return CURVED;
    if (line && shadow.form == kernel::Shadow::Form::line && std::abs(std::hypot(n[2] - n[0], n[3] - n[1]) - size->length) <= SAME)
        return Seen{.kind = Seen::Kind::line, .a = {n[0], n[1]}, .b = {n[2], n[3]}};
    if (round && shadow.form == kernel::Shadow::Form::circle)
        return Seen{.kind = Seen::Kind::round, .a = {n[0], n[1]}, .b = {}, .radius = n[2], .start = 0, .sweep = 2 * std::numbers::pi};
    if (round && shadow.form == kernel::Shadow::Form::arc)
        return Seen{.kind = Seen::Kind::round, .a = {n[0], n[1]}, .b = {}, .radius = n[2], .start = n[3], .sweep = n[4] - n[3]};
    return TILTED;
}

Measured straight(std::vector<Point2> first, std::vector<Point2> second, const Point2 &way) {
    Measured measured{.form = Form::straight, .first = std::move(first), .second = std::move(second), .way = way};
    // Along its line it is level or points up, so that a label keeps its side.
    if (way.x < -SAME || (std::abs(way.x) <= SAME && way.y < 0))
        measured.way = {-way.x, -way.y};
    measured.value = std::abs(dot(minus(measured.second.front(), measured.first.front()), way));
    return measured;
}

std::variant<Measured, std::string> measure_one(const Seen &one) {
    if (one.kind == Seen::Kind::line)
        return straight({one.a}, {one.b}, one.way());
    if (one.kind == Seen::Kind::point)
        return "Pick a second point or an edge";
    const bool whole = one.sweep >= 2 * std::numbers::pi - 1e-9;
    return Measured{.form = whole ? Form::diameter : Form::radius,
                    .centre = one.a,
                    .radius = one.radius,
                    .start = one.start,
                    .sweep = one.sweep,
                    .value = whole ? one.radius * 2 : one.radius};
}

/** Two of them: the distance between points, parallel edges, or a point and an edge; the angle between other edges. */
std::variant<Measured, std::string> measure_two(const Seen &one, const Seen &two) {
    const bool line_one = one.kind == Seen::Kind::line, line_two = two.kind == Seen::Kind::line;
    if (!line_one && !line_two) {
        const auto between = minus(two.a, one.a);
        const double size = length(between);
        if (size <= SAME)
            return TOGETHER;
        auto measured = straight({one.a}, {two.a}, {between.x / size, between.y / size});
        measured.points = true;
        return measured;
    }
    const auto way = line_one ? one.way() : two.way();
    const Point2 across{-way.y, way.x};
    if (line_one && line_two)
        if (const auto other = two.way(); std::abs(way.x * other.y - way.y * other.x) > PARALLEL) {
            const auto from = minus(two.a, one.a);
            const double along = (from.x * other.y - from.y * other.x) / (way.x * other.y - way.y * other.x);
            return Measured{.form = Form::angle, .first = one.ends(), .second = two.ends(), .centre = {one.a.x + way.x * along, one.a.y + way.y * along}};
        }
    if (std::abs(dot(minus(two.a, one.a), across)) <= SAME)
        return TOGETHER;
    return straight(one.ends(), two.ends(), across);
}

bool shows(const Evaluated &evaluated, const Sheet &sheet, const std::string &feature) {
    const auto *part = attach::part_of(evaluated.model, feature);
    return part && std::find(sheet.parts.begin(), sheet.parts.end(), part->id) != sheet.parts.end();
}

/** An edge or a corner found again. */
struct Again {
    Seen seen;
    Anchor anchor;
    bool guessed = false;
};

/** Finds the edge with a name, or what is like it; the failure tells why it is lost. */
std::variant<std::pair<std::uint32_t, bool>, Found> edge_of(const attach::Body &body, const Anchor &anchor) {
    const auto outcome = body.find(kernel::Part::edge, {.feature = anchor.feature,
                                                        .path = anchor.path,
                                                        .seen = anchor.seen ? std::make_shared<const naming::Fingerprint>(*anchor.seen) : nullptr});
    if (outcome.state == naming::Outcome::State::lost || outcome.numbers.empty())
        return Found{.measured = {}, .of = {}, .message = GONE, .reason = outcome.reason};
    return std::pair{outcome.numbers.front(), outcome.state == naming::Outcome::State::likely};
}

/** Gives an anchor the name and the looks that its edge has now. */
void renew(Anchor &anchor, const attach::Body &body, std::uint32_t edge, bool guessed) {
    if (guessed)
        if (const auto name = body.name_of(kernel::Part::edge, edge, anchor.feature))
            anchor.path = name->path;
    if (const auto looks = body.looks(kernel::Part::edge, {edge}, anchor.path))
        anchor.seen = *looks;
}

std::variant<Again, Found> again(const Evaluated &evaluated, const Sheet &sheet, const kernel::Look &look, const Anchor &anchor) {
    const Found gone{.measured = {}, .of = {}, .message = GONE};
    if (!shows(evaluated, sheet, anchor.feature))
        return gone;
    const auto id = eval::holder(evaluated.plan, anchor.feature);
    const auto body = evaluated.bodies(id);
    if (!body)
        return gone;
    auto edge = edge_of(*body, anchor);
    if (auto *lost = std::get_if<Found>(&edge))
        return std::move(*lost);
    const auto [number, guessed] = std::get<0>(edge);
    Again result{.seen = {}, .anchor = anchor, .guessed = guessed};
    renew(result.anchor, *body, number, guessed);
    if (!anchor.corner) {
        auto seen = see(body->shape(), number, look);
        if (auto *problem = std::get_if<std::string>(&seen))
            return Found{.measured = {}, .of = {}, .message = std::move(*problem)};
        result.seen = std::get<Seen>(seen);
        return result;
    }
    const auto anatomy = kernel::anatomy(body->shape());
    if (!anatomy)
        return gone;
    auto corner = attach::end_of(body->shape(), *anatomy, number, anchor.at);
    if (!anchor.other.empty()) // the corner of both edges, wherever it went
        if (const auto other = attach::found_one(*body, kernel::Part::edge, {.feature = anchor.feature, .path = anchor.other})) {
            const auto &a = anatomy->edges[number - 1], &b = anatomy->edges[*other - 1];
            const auto touches = [&](std::uint32_t one) { return one == b.from || one == b.to; };
            if (touches(a.from) != touches(a.to))
                corner = touches(a.from) ? a.from : a.to;
        }
    const auto places = corner ? kernel::looks(body->shape(), kernel::Part::corner, {*corner}) : kernel::Result<std::vector<kernel::Looks>>(std::vector<kernel::Looks>{});
    if (!places || places->empty())
        return gone;
    result.anchor.at = places->front().centre;
    result.seen.a = seen_at(look, result.anchor.at);
    return result;
}

/** What imported sizes measure now; equal ones that no longer are equal to the first are not counted. */
Found find_sources(const Evaluated &evaluated, const Sheet &sheet, const SheetDimension &dimension, const kernel::Look &look) {
    Found result{.measured = {}, .of = {}, .message = SIZE_GONE};
    for (const auto &source : dimension.sources) {
        const auto *part = attach::part_of(evaluated.model, source.feature);
        if (!part || !shows(evaluated, sheet, source.feature))
            continue;
        for (const auto &size : sizes_of(evaluated.model, evaluated.plan, evaluated.bodies, *part, source.feature)) {
            if (size.source != source)
                continue;
            const auto seen = seen_in(size, look);
            if (!seen)
                result.message = size.reason.empty() ? TILTED : size.reason.c_str();
            else if (result.state != State::ok)
                result = {.state = State::ok, .measured = *seen, .of = {}};
            else if (std::abs(seen->value - result.measured.value) <= SAME && seen->tolerance == result.measured.tolerance)
                result.measured.count += seen->count;
        }
    }
    return result;
}

double distance_to(const Point2 &point, const Point2 &from, const Point2 &to) {
    const auto way = minus(to, from);
    const double size = dot(way, way);
    const double share = size > 0 ? std::clamp(dot(minus(point, from), way) / size, 0.0, 1.0) : 0;
    return length(minus(point, {from.x + way.x * share, from.y + way.y * share}));
}

/** The places at which an edge is compared with the lines of a view: near its ends and in its middle. */
std::vector<Point2> samples(const kernel::Shadow &shape) {
    const auto &n = shape.numbers;
    std::vector<Point2> points;
    for (const double share : {0.1, 0.5, 0.9}) {
        if (shape.form == kernel::Shadow::Form::line) {
            points.push_back({n[0] + (n[2] - n[0]) * share, n[1] + (n[3] - n[1]) * share});
        } else {
            const bool arc = shape.form == kernel::Shadow::Form::arc;
            const double angle = arc ? n[3] + (n[4] - n[3]) * share : 2 * std::numbers::pi * share;
            points.push_back({n[0] + n[2] * std::cos(angle), n[1] + n[2] * std::sin(angle)});
        }
    }
    return points;
}

/** How a view of a sheet looks when dimensions can go into it: not an isometric one. */
std::optional<kernel::Look> flat_look(const Evaluated &evaluated, const Sheet &sheet, const std::string &kind) {
    const auto *view = view_of(sheet, kind);
    const auto outlook = view ? outlook_of(sheet, *view, &evaluated) : std::nullopt;
    return outlook && outlook->flat() ? std::optional(outlook->look) : std::nullopt;
}

/** Cuts a straight edge off where it leaves the circle of a detail; false when nothing of the edge is inside. */
bool clip(kernel::Shadow &shape, const std::optional<Ring> &ring) {
    if (!ring)
        return true;
    auto &n = shape.numbers;
    if (shape.form == kernel::Shadow::Form::point)
        return std::hypot(n[0] - ring->centre.x, n[1] - ring->centre.y) <= ring->radius;
    if (shape.form != kernel::Shadow::Form::line)
        return true;
    const auto piece = within(Point2{n[0], n[1]}, Point2{n[2], n[3]}, *ring);
    if (piece)
        n = {piece->first.x, piece->first.y, piece->second.x, piece->second.y};
    return piece.has_value();
}

/** Whether two shapes of a view are the same. */
bool same(const kernel::Shadow &a, const kernel::Shadow &b) {
    if (a.form != b.form || a.numbers.size() != b.numbers.size())
        return false;
    const auto near_to = [&](std::size_t shift) {
        for (std::size_t i = 0; i < a.numbers.size(); ++i)
            if (std::abs(a.numbers[i] - b.numbers[(i + shift) % b.numbers.size()]) > SAME)
                return false;
        return true;
    };
    return near_to(0) || (a.form == kernel::Shadow::Form::line && near_to(2)); // a line may run the other way
}

} // namespace

kernel::Plane plane_of(const kernel::Look &look) {
    return {.origin = {}, .x_axis = look.right, .normal = {-look.direction.x, -look.direction.y, -look.direction.z}};
}

Evaluated::Evaluated(const Model &which, eval::Results made)
    : model(which), results(std::move(made)), plan(eval::plan_of(model)), bodies(attach::bodies_of(model, results)) {}

std::shared_ptr<const Evaluated> Evaluated::of(const Model &model, const std::function<bool()> &stop) {
    auto results = evaluated(model, stop);
    return results ? std::shared_ptr<const Evaluated>(new Evaluated(model, std::move(*results))) : nullptr;
}

std::string name(Found::State state) { return state == State::ok ? "ok" : state == State::likely ? "likely" : "lost"; }

Found measure(const Evaluated &evaluated, const Sheet &sheet, const std::string &view, const std::vector<Anchor> &of) {
    const auto look = flat_look(evaluated, sheet, view);
    if (!look)
        return {.measured = {}, .of = {}, .message = FLAT_VIEW};
    std::vector<Again> parts;
    for (const auto &anchor : of) {
        auto one = again(evaluated, sheet, *look, anchor);
        if (auto *lost = std::get_if<Found>(&one))
            return std::move(*lost);
        parts.push_back(std::move(std::get<Again>(one)));
    }
    if (parts.empty() || parts.size() > 2)
        return {.measured = {}, .of = {}, .message = "Pick one edge, or two edges or points"};
    auto measured = parts.size() == 1 ? measure_one(parts[0].seen) : measure_two(parts[0].seen, parts[1].seen);
    if (auto *problem = std::get_if<std::string>(&measured))
        return {.measured = {}, .of = {}, .message = std::move(*problem)};
    Found result{.state = State::ok, .measured = std::move(std::get<Measured>(measured)), .of = {}};
    for (auto &part : parts) {
        if (part.guessed) {
            result.state = State::likely;
            result.message = "The edge this measured has changed · Is this still the one?";
        }
        result.of.push_back(std::move(part.anchor));
    }
    return result;
}

bool stands(const Evaluated &evaluated, const Sheet &sheet, const std::string &view, const Anchor &anchor) {
    const auto look = flat_look(evaluated, sheet, view);
    const auto one = look ? again(evaluated, sheet, *look, anchor) : std::variant<Again, Found>(Found{.measured = {}, .of = {}});
    const auto *found = std::get_if<Again>(&one);
    return found && !found->guessed;
}

std::optional<Held> held(const Evaluated &evaluated, const Sheet &sheet, const kernel::Look &look, const Anchor &anchor) {
    auto one = again(evaluated, sheet, look, anchor);
    auto *found = std::get_if<Again>(&one);
    if (!found || found->seen.kind == Seen::Kind::line)
        return std::nullopt;
    return Held{.at = found->seen.a, .anchor = std::move(found->anchor), .guessed = found->guessed};
}

Found find(const Evaluated &evaluated, const Sheet &sheet, const SheetDimension &dimension) {
    if (dimension.sources.empty()) {
        auto found = measure(evaluated, sheet, dimension.view, dimension.of);
        if (const auto &own = dimension.last.tolerance) // a fit follows the size
            found.measured.tolerance = tolerance::read(tolerance::to_json(*own), amount_of(found.measured));
        return found;
    }
    const auto look = flat_look(evaluated, sheet, dimension.view);
    return look ? find_sources(evaluated, sheet, dimension, *look) : Found{.measured = {}, .of = {}, .message = SIZE_GONE};
}

Measured shown(const SheetDimension &dimension, const Found &found) {
    return turned(found.state == State::ok ? found.measured : dimension.last, dimension.turn);
}

On line_at(const ViewLines &lines, const Point2 &point) {
    On on = On::nothing;
    for (const auto &mark : lines.marks) {
        const auto &n = mark.shape.numbers;
        double away = 1e300;
        switch (mark.shape.form) {
        case kernel::Shadow::Form::line:
            away = distance_to(point, {n[0], n[1]}, {n[2], n[3]});
            break;
        case kernel::Shadow::Form::circle:
        case kernel::Shadow::Form::arc: {
            const Point2 out{point.x - n[0], point.y - n[1]};
            away = std::abs(length(out) - n[2]);
            if (mark.shape.form == kernel::Shadow::Form::arc && away <= ON_LINE) {
                double past = std::fmod(std::atan2(out.y, out.x) - n[3], 2 * std::numbers::pi);
                if (past < 0)
                    past += 2 * std::numbers::pi;
                if (past > sweep_of(mark.shape) + 1e-6)
                    away = 1e300;
            }
            break;
        }
        case kernel::Shadow::Form::curve:
            for (std::size_t i = 0; i + 3 < n.size(); i += 2)
                away = std::min(away, distance_to(point, {n[i], n[i + 1]}, {n[i + 2], n[i + 3]}));
            break;
        case kernel::Shadow::Form::ellipse:
        case kernel::Shadow::Form::point:
            break;
        }
        if (away <= ON_LINE) {
            if (!mark.hidden)
                return On::visible;
            on = On::hidden;
        }
    }
    return on;
}

std::vector<Pickable> pickable(const Evaluated &evaluated, const Place &place, const ViewLines &lines) {
    const auto &[gathered, outlook, paper, box, whole] = place;
    const auto &look = outlook.look;
    std::vector<Pickable> found;
    if (!outlook.flat())
        return found;
    const auto depth_of = [&](const kernel::Vec3 &at) {
        return at.x * look.direction.x + at.y * look.direction.y + at.z * look.direction.z;
    };
    const double plane = outlook.cut ? depth_of(outlook.cut->origin) - SAME : 0;
    for (std::size_t b = 0; b < gathered.ids.size(); ++b) {
        const auto body = evaluated.bodies(gathered.ids[b]);
        const auto anatomy = body ? kernel::anatomy(body->shape()) : kernel::Result<kernel::Anatomy>(kernel::Anatomy{});
        if (!body || !anatomy)
            continue;
        std::vector<std::uint32_t> edges, corners;
        for (std::size_t i = 0; i < anatomy->edges.size(); ++i)
            if (!anatomy->edges[i].tip)
                edges.push_back(static_cast<std::uint32_t>(i + 1));
        for (std::size_t i = 0; i < anatomy->corners.size(); ++i)
            corners.push_back(static_cast<std::uint32_t>(i + 1));
        const auto shadows = kernel::project(body->shape(), edges, plane_of(look));
        const auto looks = kernel::looks(body->shape(), kernel::Part::edge, edges);
        const auto places = kernel::looks(body->shape(), kernel::Part::corner, corners);
        if (!shadows || !looks || !places)
            continue;
        // What a section took away is not there to be measured, though its lines may lie on others.
        const auto gone = [&](double depth) { return outlook.cut && !whole[b] && depth < plane; };
        std::vector<bool> ends(corners.size(), false);
        for (std::size_t i = 0; i < edges.size(); ++i) {
            auto shadow = (*shadows)[i];
            const auto form = (*looks)[i].form;
            const bool line = shadow.form == kernel::Shadow::Form::line && form == kernel::Form::line &&
                              std::abs(std::hypot(shadow.numbers[2] - shadow.numbers[0], shadow.numbers[3] - shadow.numbers[1]) - (*looks)[i].size) <= SAME;
            const bool round = (shadow.form == kernel::Shadow::Form::circle || shadow.form == kernel::Shadow::Form::arc) && form == kernel::Form::circle;
            if ((!line && !round) || gone(depth_of((*looks)[i].centre)) || !clip(shadow, outlook.ring))
                continue;
            auto points = samples(shadow);
            if (const auto &ring = outlook.ring) // of a round edge only what the detail shows
                std::erase_if(points, [&](const Point2 &point) { return std::hypot(point.x - ring->centre.x, point.y - ring->centre.y) > ring->radius + SAME; });
            if (points.empty() || std::any_of(points.begin(), points.end(), [&](const Point2 &point) { return line_at(lines, point) == On::nothing; }))
                continue;
            found.push_back({.body = gathered.ids[b], .corner = false, .number = edges[i], .shape = shadow, .depth = depth_of((*looks)[i].centre)});
            const auto &edge = anatomy->edges[edges[i] - 1];
            if (edge.from != edge.to) // the seam of a circle is no corner
                ends[edge.from - 1] = ends[edge.to - 1] = true;
        }
        for (std::size_t i = 0; i < corners.size(); ++i)
            if (ends[i] && !gone(depth_of((*places)[i].centre))) {
                const auto &at = (*places)[i].centre;
                const auto seen = seen_at(look, at);
                kernel::Shadow point{.form = kernel::Shadow::Form::point, .numbers = {seen.x, seen.y}};
                if (clip(point, outlook.ring))
                    found.push_back({.body = gathered.ids[b], .corner = true, .number = corners[i], .shape = std::move(point), .depth = depth_of(at)});
            }
    }
    std::stable_sort(found.begin(), found.end(), [](const Pickable &a, const Pickable &b) { return a.depth < b.depth; });
    std::vector<Pickable> nearest;
    for (auto &one : found)
        if (std::none_of(nearest.begin(), nearest.end(), [&](const Pickable &other) { return same(one.shape, other.shape); }))
            nearest.push_back(std::move(one));
    return nearest;
}

std::optional<Anchor> anchor_of(const Evaluated &evaluated, const Pickable &pickable) {
    const auto body = evaluated.bodies(pickable.body);
    if (!body)
        return std::nullopt;
    Anchor anchor{.corner = pickable.corner, .feature = pickable.body, .path = {}};
    if (!pickable.corner) {
        const auto name = body->name_of(kernel::Part::edge, pickable.number, pickable.body);
        if (!name)
            return std::nullopt;
        anchor.path = name->path;
        if (name->seen)
            anchor.seen = *name->seen;
        return anchor;
    }
    const auto anatomy = kernel::anatomy(body->shape());
    const auto places = kernel::looks(body->shape(), kernel::Part::corner, {pickable.number});
    if (!anatomy || !places)
        return std::nullopt;
    const auto names = attach::edges_at(*body, *anatomy, pickable.number, pickable.body, 2);
    if (names.empty())
        return std::nullopt;
    anchor.path = names.front().path;
    if (names.front().seen)
        anchor.seen = *names.front().seen;
    if (names.size() > 1)
        anchor.other = names.back().path;
    anchor.at = places->front().centre;
    return anchor;
}

void settle(const Model &before, Model &after) {
    const auto changed = [&](const std::string &feature) {
        const auto *was = attach::part_of(before, feature), *is = attach::part_of(after, feature);
        return was && (was != is || before.parameters != after.parameters);
    };
    std::shared_ptr<const Evaluated> bodies;
    const auto ready = [&] {
        if (!bodies) {
            const auto until = std::chrono::steady_clock::now() + PATIENCE;
            bodies = Evaluated::of(before, [until] { return std::chrono::steady_clock::now() > until; });
        }
        return bodies != nullptr;
    };
    if (after.face_marks && (before.parts != after.parts || before.parameters != after.parameters)) {
        if (!ready())
            return;
        marks::settle(before, after, bodies->plan, bodies->bodies);
    }
    for (auto &sheet : after.sheets) {
        std::shared_ptr<Sheet> renewed;
        const auto renew = [&]() -> Sheet & {
            if (!renewed)
                renewed = std::make_shared<Sheet>(*sheet);
            return *renewed;
        };
        for (std::size_t i = 0; i < sheet->dimensions.size(); ++i) {
            const auto &dimension = sheet->dimensions[i];
            if (std::none_of(dimension.of.begin(), dimension.of.end(), [&](const Anchor &one) { return changed(one.feature); }) &&
                std::none_of(dimension.sources.begin(), dimension.sources.end(), [&](const Source &one) { return changed(one.feature); }))
                continue;
            if (!ready())
                return;
            const auto found = find(*bodies, *sheet, dimension);
            if (found.state != State::ok || (found.measured == dimension.last && found.of == dimension.of))
                continue;
            renew().dimensions[i].last = found.measured;
            renew().dimensions[i].of = found.of;
        }
        for (std::size_t i = 0; i < sheet->frames.size(); ++i) {
            if (!changed(sheet->frames[i].face.feature))
                continue;
            if (!ready())
                return;
            auto face = sheet->frames[i].face;
            if (marks::note(face, marks::face_now(bodies->plan, bodies->bodies, face), bodies->bodies))
                renew().frames[i].face = std::move(face);
        }
        for (std::size_t i = 0; i < sheet->views.size(); ++i) {
            const auto &taken = sheet->views[i].taken;
            if (!taken || !((taken->from_on && changed(taken->from_on->feature)) || (taken->to_on && changed(taken->to_on->feature))))
                continue;
            if (!ready())
                return;
            const auto *from = view_of(*sheet, taken->of);
            if (const auto outlook = from ? outlook_of(*sheet, *from, bodies.get()) : std::nullopt)
                renew().views[i].taken = now_of(*bodies, *sheet, *taken, outlook->look);
        }
        if (!sheet->hole_tables.empty() && (before.parts != after.parts || before.parameters != after.parameters)) { // R-DRW-008 C6
            if (!ready())
                return;
            for (std::size_t i = 0; i < sheet->hole_tables.size(); ++i) {
                auto table = sheet->hole_tables[i];
                note(table, *bodies, *sheet);
                if (table.tags != sheet->hole_tables[i].tags || table.origin != sheet->hole_tables[i].origin || table.origin_at != sheet->hole_tables[i].origin_at)
                    renew().hole_tables[i] = std::move(table);
            }
        }
        if (renewed)
            sheet = std::move(renewed);
    }
}

} // namespace core::drawing
