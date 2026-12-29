#include "core/drawing/face_lines.h"

#include "core/attach/body.h"
#include "core/drawing/dimensions.h"
#include "core/drawing/lines.h"
#include "core/drawing/page.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/bores.h"
#include "core/kernel/measure.h"
#include "core/kernel/project.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

using kernel::Point2;
using kernel::Shadow;
using kernel::Vec3;

constexpr double SAME = 1e-4, ALONG = 1e-6;
/** At how many places a line is looked at to find what of it is seen, and every how many degrees a circle. */
constexpr int PLACES = 33, STEP = 15;

double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
double dot(const Point2 &a, const Point2 &b) { return a.x * b.x + a.y * b.y; }

/** What a view shows of a face edge-on: a straight run of an outline, or a circle. */
struct Seen {
    Shadow line;
    Point2 out;            ///< Of a straight one.
    std::vector<Point2> places; ///< Of a circle: where it is seen.
};

/** A body with what is asked of it again and again. */
class Shown {
public:
    Shown(const Evaluated &evaluated, const Flat &view, const std::string &body)
        : m_view(view), m_body(evaluated.bodies(body)) {
        const auto &ids = view.place.gathered.ids;
        const auto found = std::find(ids.begin(), ids.end(), body);
        if (found == ids.end() || !m_body) {
            m_body = nullptr;
            return;
        }
        const auto &whole = view.place.whole;
        const auto place = static_cast<std::size_t>(found - ids.begin());
        m_cut = view.place.outlook.cut && !(place < whole.size() && whole[place]);
        if (auto anatomy = kernel::anatomy(m_body->shape()))
            m_anatomy = std::move(*anatomy);
        if (auto walls = kernel::hollow_walls(m_body->shape()))
            m_walls = std::move(*walls);
    }

    std::uint32_t faces() const { return static_cast<std::uint32_t>(m_anatomy.faces.size()); }

    std::vector<Seen> of(std::uint32_t face) const {
        if (!m_body || face == 0 || face > faces())
            return {};
        const auto looks = kernel::looks(m_body->shape(), kernel::Part::face, {face});
        if (!looks || looks->empty() || !looks->front().direction || taken_away(face))
            return {};
        const auto &one = looks->front();
        const double towards = std::abs(dot(*one.direction, look().direction));
        if (one.form == kernel::Form::flat && towards < ALONG)
            return flat(face, one);
        if (one.form == kernel::Form::cylinder && (towards < ALONG || towards > 1 - ALONG))
            return cylinder(face, *one.direction, towards > 0.5);
        return {};
    }

    double depth(std::uint32_t face) const {
        const auto looks = kernel::looks(m_body->shape(), kernel::Part::face, {face});
        return looks && !looks->empty() ? dot(looks->front().centre, look().direction) : 0;
    }

private:
    const kernel::Look &look() const { return m_view.place.outlook.look; }

    /** Where the edges of a face lie on a plane, as points; a round edge that is not seen from the side has its utmost ones. */
    std::vector<Point2> ends(std::uint32_t face, const kernel::Plane &plane) const {
        std::vector<std::uint32_t> edges;
        for (const auto edge : m_anatomy.faces[face - 1])
            if (!m_anatomy.edges[edge - 1].tip)
                edges.push_back(edge);
        std::vector<Point2> points;
        if (const auto shadows = kernel::project(m_body->shape(), edges, plane))
            for (const auto &[form, n, closed, hole] : *shadows) {
                if (form == Shadow::Form::circle || form == Shadow::Form::arc) {
                    for (const auto &[x, y] : {std::pair{n[2], 0.0}, {-n[2], 0.0}, {0.0, n[2]}, {0.0, -n[2]}})
                        points.push_back({n[0] + x, n[1] + y});
                } else if (form == Shadow::Form::ellipse) {
                    const double reach = std::hypot(n[4], std::hypot(n[2] - n[0], n[3] - n[1]));
                    for (const auto &[x, y] : {std::pair{reach, 0.0}, {-reach, 0.0}, {0.0, reach}, {0.0, -reach}})
                        points.push_back({n[0] + x, n[1] + y});
                } else {
                    for (std::size_t i = 0; i + 1 < n.size(); i += 2)
                        points.push_back({n[i], n[i + 1]});
                }
            }
        return points;
    }

    /** Whether a section took all of a face away: nothing of it is behind the cut. */
    bool taken_away(std::uint32_t face) const {
        if (!m_cut)
            return false;
        const double plane = dot(m_view.place.outlook.cut->origin, look().direction);
        const auto &way = look().direction, &right = look().right;
        const auto points = ends(face, {.origin = {}, .x_axis = way, .normal = right}); // its x is the depth
        return std::all_of(points.begin(), points.end(), [&](const Point2 &point) { return point.x <= plane + SAME; });
    }

    bool seen(const Point2 &point) const {
        const auto &ring = m_view.place.outlook.ring;
        if (ring && std::hypot(point.x - ring->centre.x, point.y - ring->centre.y) > ring->radius)
            return false;
        return line_at(*m_view.lines, point) == On::visible;
    }

    /** The longest run that is seen of a straight line. */
    std::optional<Seen> run(const Point2 &middle, const Point2 &way, double low, double high, const Point2 &out) const {
        if (high - low < SAME)
            return std::nullopt;
        const auto at = [&](double place) { return low + (high - low) * place / PLACES; };
        int best = 0, length = 0, now = 0;
        for (int i = 0; i < PLACES; ++i) {
            const double along = at(i + 0.5);
            now = seen({middle.x + way.x * along, middle.y + way.y * along}) ? now + 1 : 0;
            if (now > length) {
                length = now;
                best = i + 1 - now;
            }
        }
        if (length == 0)
            return std::nullopt;
        const double from = at(best), to = at(best + length);
        return Seen{.line = {.form = Shadow::Form::line, .numbers = {middle.x + way.x * from, middle.y + way.y * from, middle.x + way.x * to, middle.y + way.y * to}}, .out = out, .places = {}};
    }

    std::vector<Seen> flat(std::uint32_t face, const kernel::Looks &one) const {
        const Point2 out = seen_at(look(), *one.direction), middle = seen_at(look(), one.centre), way{-out.y, out.x};
        double low = 1e300, high = -1e300;
        for (const auto &point : ends(face, plane_of(look()))) {
            const double along = dot({point.x - middle.x, point.y - middle.y}, way);
            low = std::min(low, along);
            high = std::max(high, along);
        }
        const auto found = run(middle, way, low, high, out);
        return found ? std::vector{*found} : std::vector<Seen>{};
    }

    std::vector<Seen> cylinder(std::uint32_t face, const Vec3 &axis, bool along) const {
        const auto size = kernel::size_of(m_body->shape(), kernel::Part::face, face);
        if (!size || !size->radius || !size->centre)
            return {};
        const bool hollow = std::any_of(m_walls.begin(), m_walls.end(), [&](const auto &wall) { return wall.face == face; });
        const double radius = *size->radius;
        const Point2 middle = seen_at(look(), *size->centre);
        if (along) {
            Seen circle{.line = {.form = Shadow::Form::circle, .numbers = {middle.x, middle.y, radius}}, .out = {}, .places = {}};
            for (int i = 0; i < 360 / STEP; ++i) { // from 45 degrees on, to both sides in turn
                const double angle = std::numbers::pi / 4 + (i % 2 ? 1 : -1) * ((i + 1) / 2) * STEP * std::numbers::pi / 180;
                if (const Point2 point{middle.x + radius * std::cos(angle), middle.y + radius * std::sin(angle)}; seen(point))
                    circle.places.push_back(point);
            }
            return circle.places.empty() ? std::vector<Seen>{} : std::vector{circle};
        }
        const Point2 way = seen_at(look(), axis), side{-way.y, way.x};
        double low = 1e300, high = -1e300, left = 1e300, right = -1e300;
        for (const auto &point : ends(face, plane_of(look()))) {
            const Point2 from{point.x - middle.x, point.y - middle.y};
            low = std::min(low, dot(from, way));
            high = std::max(high, dot(from, way));
            left = std::min(left, dot(from, side));
            right = std::max(right, dot(from, side));
        }
        std::vector<Seen> all;
        for (const double sign : {1.0, -1.0}) {
            if (sign > 0 ? right < radius - SAME : left > SAME - radius)
                continue;
            const double outwards = hollow ? -sign : sign;
            if (auto one = run({middle.x + side.x * sign * radius, middle.y + side.y * sign * radius}, way, low, high, {side.x * outwards, side.y * outwards}))
                all.push_back(std::move(*one));
        }
        return all;
    }

    const Flat &m_view;
    std::shared_ptr<const attach::Body> m_body;
    kernel::Anatomy m_anatomy;
    std::vector<kernel::HollowWall> m_walls;
    bool m_cut = false;
};

double length_of(const Seen &one) {
    const auto &n = one.line.numbers;
    return one.line.form == Shadow::Form::line ? std::hypot(n[2] - n[0], n[3] - n[1]) : 0;
}

} // namespace

std::vector<Touch> touches(const Evaluated &evaluated, const Flat &view, const std::string &body, const std::vector<std::uint32_t> &faces) {
    const Shown shown(evaluated, view, body);
    std::vector<Seen> all;
    for (const auto face : faces) {
        auto some = shown.of(face);
        all.insert(all.end(), std::make_move_iterator(some.begin()), std::make_move_iterator(some.end()));
    }
    std::stable_sort(all.begin(), all.end(), [](const Seen &a, const Seen &b) { return length_of(a) > length_of(b) + SAME; });
    std::vector<Touch> touches;
    for (const auto &one : all) {
        const auto &n = one.line.numbers;
        for (const auto &place : one.places)
            touches.push_back({.at = view.place.paper.at(place), .out = {(place.x - n[0]) / n[2], (place.y - n[1]) / n[2]}, .round = true});
        if (one.places.empty())
            for (const double part : {0.5, 0.25, 0.75, 0.1, 0.9})
                touches.push_back({.at = view.place.paper.at(n[0] + (n[2] - n[0]) * part, n[1] + (n[3] - n[1]) * part), .out = one.out});
    }
    return touches;
}

std::vector<FaceAt> faces_edge_on(const Evaluated &evaluated, const Flat &view) {
    std::vector<std::pair<double, FaceAt>> found;
    for (const auto &body : view.place.gathered.ids) {
        const Shown shown(evaluated, view, body);
        for (std::uint32_t face = 1; face <= shown.faces(); ++face)
            for (auto &one : shown.of(face))
                found.push_back({shown.depth(face), {.body = body, .face = face, .line = std::move(one.line)}});
    }
    std::stable_sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
    std::vector<FaceAt> faces;
    for (auto &one : found)
        faces.push_back(std::move(one.second));
    return faces;
}

} // namespace core::drawing
