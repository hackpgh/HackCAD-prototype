// The curves are cut where they meet. The pieces are the edges of a plane graph, whose faces are the regions: each edge is
// walked once in either direction, always turning as far left as possible, so that the area is on the left.
#include "core/sketch/regions.h"

#include "core/sketch/spline.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace sketch {
namespace {

constexpr double turn = 2 * std::numbers::pi;
constexpr double together = 1.5e-6; // mm: ends that a rule joins are this near (R-SKT-011 C1: 1e-6 along x and y)
constexpr int LETTER_STEPS = 8;     // of each curve of a letter
constexpr int steps = 96;           // of a whole turn, when a region is drawn

/** One entity with the places where it is cut. */
struct Drawn {
    const Entity *entity;
    Curve curve;
    std::vector<double> cuts; ///< Values of t, also the ends of a curve that has some.
};

/** A piece of a source between two corners. */
struct Edge {
    std::size_t source;
    double from, to;
    std::size_t corners[2];
    bool gone = false;
};

/** Points that are the same one when they are together. */
class Corners {
  public:
    std::size_t at(Vec point) {
        for (std::size_t i = 0; i < points_.size(); ++i)
            if (length(points_[i] - point) <= together)
                return i;
        points_.push_back(point);
        return points_.size() - 1;
    }

  private:
    std::vector<Vec> points_;
};

/** Numbers that stand for groups. */
class Groups {
  public:
    explicit Groups(std::size_t count) : parent_(count) {
        for (std::size_t i = 0; i < count; ++i)
            parent_[i] = i;
    }
    std::size_t of(std::size_t i) {
        while (parent_[i] != i)
            i = parent_[i] = parent_[parent_[i]];
        return i;
    }
    void join(std::size_t a, std::size_t b) { parent_[of(a)] = of(b); }

  private:
    std::vector<std::size_t> parent_;
};

/** The area on the left of a piece, seen from the origin; the sum around an outline is its area. */
double swept(const Curve &c, double a, double b) {
    const auto p = c.at(a), q = c.at(b);
    if (c.straight)
        return cross(p, q) / 2;
    if (c.cubic) { // three places give the sum exactly (Gauss)
        double sum = 0;
        for (const double way : {-std::sqrt(0.6), 0.0, std::sqrt(0.6)}) {
            const double t = (a + b) / 2 + way * (b - a) / 2;
            sum += (way == 0 ? 8.0 : 5.0) / 18 * cross(c.at(t), c.towards(t));
        }
        return sum * (b - a) / 2;
    }
    return (cross(c.middle, q - p) + cross(c.along, c.across) * (b - a)) / 2;
}

/**
 * How far around a point one sees a piece go by, in radians. A piece is cut in half until the point cannot be between it
 * and its chord, so that the answer is exact however near the point is.
 */
double seen(const Curve &c, double a, double b, Vec from, int depth = 0) {
    const auto p = c.at(a) - from, q = c.at(b) - from;
    const double size = std::abs(b - a);
    const auto chord = q - p;
    const double t = std::clamp(-dot(p, chord) / std::max(dot(chord, chord), 1e-300), 0.0, 1.0);
    if (!c.straight && depth < 40 && ((c.round() && size > turn / 8) || length(p + chord * t) <= c.bulge(a, b))) {
        const double middle = (a + b) / 2;
        return seen(c, a, middle, from, depth + 1) + seen(c, middle, b, from, depth + 1);
    }
    return std::atan2(cross(p, q), dot(p, q));
}

/** Removes the outlines that cross themselves, and says where. */
std::vector<Crossing> take_crossed(std::vector<Drawn> &sources) {
    Corners joints;
    std::map<std::size_t, int> ends;
    Groups groups(sources.size());
    std::map<std::size_t, std::size_t> first;
    std::vector<std::size_t> at(2 * sources.size());
    for (std::size_t i = 0; i < sources.size(); ++i)
        if (!sources[i].curve.closed())
            for (std::size_t k = 0; k < 2; ++k) {
                const auto &c = sources[i].curve;
                const auto joint = at[2 * i + k] = joints.at(c.at(k == 0 ? c.from : c.to));
                ++ends[joint];
                groups.join(i, first.emplace(joint, i).first->second);
            }
    std::set<std::size_t> open; // the groups that are no single ring
    for (std::size_t i = 0; i < sources.size(); ++i)
        if (sources[i].curve.closed() || ends[at[2 * i]] != 2 || ends[at[2 * i + 1]] != 2)
            open.insert(groups.of(i));
    std::vector<Crossing> crossings;
    std::set<std::size_t> crossed;
    for (std::size_t i = 0; i < sources.size(); ++i)
        for (std::size_t j = i + 1; j < sources.size(); ++j) {
            if (groups.of(i) != groups.of(j) || open.contains(groups.of(i)))
                continue;
            for (const auto &meeting : meetings(sources[i].curve, sources[j].curve)) {
                const auto inside = [&](const Curve &c) {
                    return length(c.at(c.from) - meeting.at) > together && length(c.at(c.to) - meeting.at) > together;
                };
                if (!meeting.crosses || !inside(sources[i].curve) || !inside(sources[j].curve))
                    continue;
                crossings.push_back({meeting.at, {sources[i].entity->id, sources[j].entity->id}});
                crossed.insert(groups.of(i));
            }
        }
    std::vector<Drawn> left;
    for (std::size_t i = 0; i < sources.size(); ++i)
        if (!crossed.contains(groups.of(i)))
            left.push_back(std::move(sources[i]));
    sources = std::move(left);
    return crossings;
}

/** Cuts the curves where they meet, and where an end of one is on another. */
std::vector<Edge> cut(std::vector<Drawn> &sources) {
    for (std::size_t i = 0; i < sources.size(); ++i)
        for (std::size_t j = i + 1; j < sources.size(); ++j) {
            auto &a = sources[i], &b = sources[j];
            for (const auto &meeting : meetings(a.curve, b.curve)) {
                a.cuts.push_back(meeting.a);
                b.cuts.push_back(meeting.b);
            }
            const auto ends = [](const Drawn &of, Drawn &on) {
                if (of.curve.closed())
                    return;
                for (const double t : {of.curve.from, of.curve.to}) {
                    const auto point = of.curve.at(t);
                    if (const double there = on.curve.nearest(point); length(on.curve.at(there) - point) <= together)
                        on.cuts.push_back(there);
                }
            };
            ends(a, b);
            ends(b, a);
        }
    Corners corners;
    std::vector<Edge> edges;
    for (std::size_t i = 0; i < sources.size(); ++i) {
        auto &[entity, c, cuts] = sources[i];
        for (auto &t : cuts)
            t = std::clamp(t, c.from, c.to);
        if (!c.closed() || cuts.empty())
            cuts.push_back(c.from);
        if (!c.closed())
            cuts.push_back(c.to);
        std::sort(cuts.begin(), cuts.end());
        if (c.closed())
            cuts.push_back(cuts.front() + turn);
        std::size_t last = 0;
        for (std::size_t k = 1; k < cuts.size(); ++k) {
            const auto p = corners.at(c.at(cuts[last])), q = corners.at(c.at(cuts[k]));
            const bool whole = c.closed() && k + 1 == cuts.size() && last == 0;
            if (p == q && !whole && length(c.at((cuts[last] + cuts[k]) / 2) - c.at(cuts[last])) <= together)
                continue; // two names for one corner
            edges.push_back({i, cuts[last], cuts[k], {p, q}});
            last = k;
        }
    }
    for (std::size_t i = 0; i < edges.size(); ++i) // what lies on something else counts once
        for (std::size_t j = i + 1; j < edges.size(); ++j) {
            auto &a = edges[i], &b = edges[j];
            const bool same = a.corners[0] == b.corners[0] && a.corners[1] == b.corners[1];
            const bool turned = a.corners[0] == b.corners[1] && a.corners[1] == b.corners[0];
            if (a.gone || b.gone || !(same || turned))
                continue;
            const auto &c = sources[a.source].curve, &d = sources[b.source].curve;
            const auto middle = d.at((b.from + b.to) / 2), quarter = d.at(b.from + (b.to - b.from) / 4);
            const auto on_a = [&](Vec p) {
                const double t = c.nearest(p);
                const double in = c.closed() ? std::remainder(t - (a.from + a.to) / 2, turn) : t - (a.from + a.to) / 2;
                return length(c.at(t) - p) <= 2 * together && std::abs(in) <= (a.to - a.from) / 2 + 1e-6;
            };
            b.gone = on_a(middle) && on_a(quarter);
        }
    return edges;
}

/** The edges as the faces see them: number 2e walks edge e, 2e + 1 walks it back. */
class Walk {
  public:
    Walk(const std::vector<Drawn> &sources, std::vector<Edge> &edges) : sources_(sources), edges_(edges) {
        for (;;) {
            find();
            bool bridged = false; // an edge with the same face on both sides encloses nothing
            for (std::size_t e = 0; e < edges_.size(); ++e)
                if (!edges_[e].gone && face_[2 * e] == face_[2 * e + 1])
                    bridged = edges_[e].gone = true;
            if (!bridged)
                return;
        }
    }

    const std::vector<std::vector<std::size_t>> &faces() const { return faces_; }
    const Edge &edge(std::size_t half) const { return edges_[half / 2]; }
    const Curve &curve(std::size_t half) const { return sources_[edge(half).source].curve; }
    const Entity &entity(std::size_t half) const { return *sources_[edge(half).source].entity; }
    double from(std::size_t half) const { return half % 2 == 0 ? edge(half).from : edge(half).to; }
    double to(std::size_t half) const { return from(half ^ 1); }
    std::size_t corner(std::size_t half) const { return edge(half).corners[half % 2]; }

    double area(const std::vector<std::size_t> &face) const {
        double sum = 0;
        for (const auto half : face)
            sum += swept(curve(half), from(half), to(half));
        return sum;
    }

    /** Whether a face goes around a point. */
    bool around(const std::vector<std::size_t> &face, Vec point) const {
        double sum = 0;
        for (const auto half : face)
            sum += seen(curve(half), from(half), to(half), point);
        return std::abs(sum) > turn / 2;
    }

  private:
    void find() {
        std::map<std::size_t, std::vector<std::size_t>> leaving; // of each corner
        for (std::size_t half = 0; half < 2 * edges_.size(); ++half)
            if (!edge(half).gone)
                leaving[corner(half)].push_back(half);
        std::vector<std::size_t> next(2 * edges_.size());
        for (auto &[at, halves] : leaving) {
            // The order on a small circle around the corner, so that curves that touch there are told apart.
            double smaller = 1e300;
            for (const auto half : halves) {
                const auto &c = curve(half);
                const double size = c.cubic      ? length(c.at(c.to) - c.at(c.from))
                                    : c.straight ? length(c.along)
                                                 : std::min(length(c.along), length(c.across));
                smaller = std::min(smaller, size * (c.round() ? 0.5 : 1) * std::min(1.0, std::abs(to(half) - from(half))));
            }
            smaller *= 1e-2;
            std::map<std::size_t, double> angle;
            for (const auto half : halves) {
                const auto &c = curve(half);
                const double t = from(half), by = std::copysign(smaller / length(c.towards(t)), to(half) - t);
                const auto way = c.at(t + by) - c.at(t);
                angle[half] = std::atan2(way.y, way.x);
            }
            std::sort(halves.begin(), halves.end(), [&](std::size_t a, std::size_t b) {
                return angle[a] != angle[b] ? angle[a] < angle[b] : a < b;
            });
            for (std::size_t k = 0; k < halves.size(); ++k) // arriving on k, go on with the next one clockwise
                next[halves[k] ^ 1] = halves[(k + halves.size() - 1) % halves.size()];
        }
        faces_.clear();
        constexpr auto none = static_cast<std::size_t>(-1);
        face_.assign(2 * edges_.size(), none);
        for (std::size_t half = 0; half < 2 * edges_.size(); ++half) {
            if (edge(half).gone || face_[half] != none)
                continue;
            faces_.emplace_back();
            for (auto at = half; face_[at] == none; at = next[at]) {
                face_[at] = faces_.size() - 1;
                faces_.back().push_back(at);
            }
        }
    }

    const std::vector<Drawn> &sources_;
    std::vector<Edge> &edges_;
    std::vector<std::vector<std::size_t>> faces_;
    std::vector<std::size_t> face_; // of each half
};

/** The entities of a face in their order, each once where its pieces follow each other; the turn with the smallest text. */
std::string name_of(const Walk &walk, const std::vector<std::size_t> &face) {
    std::vector<std::string> names;
    for (const auto half : face) {
        auto name = (half % 2 == 0 ? "" : "~") + walk.entity(half).id;
        if (names.empty() || names.back() != name)
            names.push_back(std::move(name));
    }
    while (names.size() > 1 && names.front() == names.back())
        names.pop_back();
    auto best = names;
    for (std::size_t i = 1; i < names.size(); ++i) {
        std::rotate(names.begin(), names.begin() + 1, names.end());
        best = std::min(best, names);
    }
    std::string text;
    for (const auto &name : best)
        text += (text.empty() ? "" : "+") + name;
    return text;
}

std::vector<Vec> outline_of(const Walk &walk, const std::vector<std::size_t> &face) {
    std::vector<Vec> points;
    for (const auto half : face) {
        const auto &c = walk.curve(half);
        const double a = walk.from(half), b = walk.to(half);
        const double share = std::abs(b - a) / (c.cubic ? 8 : turn); // a piece of a spline turns little
        const int count = c.straight ? 1 : std::max(2, static_cast<int>(std::ceil(share * steps - 1e-9)));
        for (int i = 0; i < count; ++i)
            points.push_back(c.at(a + (b - a) * i / count));
    }
    return points;
}

std::vector<Piece> pieces_of(const Walk &walk, const std::vector<std::size_t> &face) {
    std::vector<Piece> pieces;
    for (const auto half : face)
        pieces.push_back({walk.entity(half).id, walk.curve(half), walk.from(half), walk.to(half)});
    return pieces;
}

void name_entities(std::vector<std::string> &to, const Walk &walk, const std::vector<std::size_t> &face) {
    for (const auto half : face)
        if (const auto &id = walk.entity(half).id; std::find(to.begin(), to.end(), id) == to.end())
            to.push_back(id);
}

} // namespace

core::artwork::Shapes letters_of(const Sketch &sketch, const Text &text) {
    const auto *line = sketch.find(text.line);
    if (!line || line->kind != Kind::line)
        return {};
    const auto &n = line->numbers;
    const Vec up{n[2] - n[0], n[3] - n[1]}; // as long as a capital letter is high, the way the text runs
    if (!(length(up) > together))
        return {};
    return core::artwork::moved(*text.shapes, {up.x, up.y, -up.y, up.x, n[0], n[1]});
}

Regions regions(const Sketch &sketch) {
    Regions out;
    std::vector<Drawn> sources;
    for (const auto &entity : sketch.entities)
        if (entity.kind != Kind::point && !entity.construction)
            for (const auto &curve : curves_of(sketch, entity))
                if (!curve.straight || length(curve.along) > together)
                    sources.push_back({&entity, curve, {}});
    out.crossings = take_crossed(sources);
    auto edges = cut(sources);
    const Walk walk(sources, edges);

    const auto &faces = walk.faces();
    std::vector<double> areas;
    for (const auto &face : faces)
        areas.push_back(walk.area(face));
    std::vector<std::optional<std::size_t>> region(faces.size());
    for (std::size_t i = 0; i < faces.size(); ++i) {
        if (!(areas[i] > 0))
            continue;
        region[i] = out.list.size();
        Region found{name_of(walk, faces[i]), areas[i], {}, {outline_of(walk, faces[i])}, {pieces_of(walk, faces[i])}};
        name_entities(found.entities, walk, faces[i]);
        out.list.push_back(std::move(found));
    }
    for (std::size_t i = 0; i < faces.size(); ++i) { // the outside of each group is a hole in what it lies in
        if (areas[i] > 0)
            continue;
        const auto half = faces[i].front();
        const auto point = walk.curve(half).at((walk.from(half) + walk.to(half)) / 2);
        std::optional<std::size_t> in;
        for (std::size_t j = 0; j < faces.size(); ++j)
            if (areas[j] > -areas[i] * (1 + 1e-9) && (!in || areas[j] < areas[*in]) && walk.around(faces[j], point))
                in = j;
        if (!in)
            continue;
        auto &around = out.list[*region[*in]];
        around.area += areas[i];
        around.outlines.push_back(outline_of(walk, faces[i]));
        around.pieces.push_back(pieces_of(walk, faces[i]));
        name_entities(around.entities, walk, faces[i]);
    }
    std::map<std::string, int> used;
    for (auto &one : out.list)
        if (const int count = ++used[one.name]; count > 1)
            one.name += "#" + std::to_string(count);
    for (const auto &text : sketch.texts) {
        auto letters = letters_of(sketch, text);
        if (letters.empty())
            continue;
        Region found{text.line, core::artwork::area_of(letters), {text.line}, {}};
        const auto draw = [&](const kernel::Outline &outline) {
            auto &points = found.outlines.emplace_back();
            for (const auto &point : core::artwork::points_of(outline, LETTER_STEPS))
                points.push_back({point.x, point.y});
        };
        for (const auto &letter : letters) {
            draw(letter.outer);
            for (const auto &hole : letter.holes)
                draw(hole);
        }
        found.letters = std::move(letters);
        out.list.push_back(std::move(found));
    }
    return out;
}

bool contains(const Region &region, Vec point) {
    bool inside = false;
    for (const auto &outline : region.outlines)
        for (std::size_t i = 0, j = outline.size() - 1; i < outline.size(); j = i++) {
            const auto a = outline[i], b = outline[j];
            if ((a.y > point.y) != (b.y > point.y) && point.x < (b.x - a.x) * (point.y - a.y) / (b.y - a.y) + a.x)
                inside = !inside;
        }
    return inside;
}

} // namespace sketch
