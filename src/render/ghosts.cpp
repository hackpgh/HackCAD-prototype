#include "ghosts.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

namespace render {
namespace {

constexpr double UP = 0.2;             // a normal with a larger z looks up
constexpr int HALVINGS = 12;           // to find where an edge becomes hidden
constexpr std::size_t MOST = 20000;    // dashes of one layer
constexpr double CHORD = 0.06;         // a little more than a round edge of a mesh may be off, in mm

Vec3 vec(const float *p) { return {p[0], p[1], p[2]}; }
double in_plan(const Vec3 &v) { return std::hypot(v.x, v.y); }

using Place = std::array<float, 3>;
struct PlaceHash {
    std::size_t operator()(const Place &p) const {
        std::size_t h = 0;
        for (const float v : p)
            h = h * 1000003U ^ std::hash<float>{}(v); // the same for -0 and 0, as they are equal
        return h;
    }
};
Place place(const float *p) { return {p[0], p[1], p[2]}; }

/** What lies beside a piece of an edge on one side. */
struct Side {
    std::uint32_t face = 0;
    bool looks_up = false;
    double rise = 0; ///< How far the face goes up from the edge, or down when negative.
};

/** A body with what lies beside each piece of its edges. */
class Surroundings {
public:
    explicit Surroundings(const Body &body) : body_(body), beside_(body.segments.size()) {
        std::unordered_map<Place, std::uint32_t, PlaceHash> numbers;
        const auto number = [&](const float *p) { return numbers.emplace(place(p), static_cast<std::uint32_t>(numbers.size())).first->second; };
        std::unordered_map<std::uint64_t, std::uint32_t> pieces;
        ends_.reserve(body.segments.size());
        for (std::uint32_t i = 0; i < body.segments.size(); ++i) {
            const auto a = number(body.segments[i].from), b = number(body.segments[i].to);
            ends_.push_back({a, b});
            pieces.emplace(key(a, b), i);
        }
        const auto known = [&](const float *p) {
            const auto found = numbers.find(place(p));
            return found == numbers.end() ? NONE : found->second;
        };
        for (std::uint32_t face = 1; face < body.faces.size(); ++face) {
            for (std::uint32_t i = body.faces[face].first; i < body.faces[face].first + body.faces[face].count; i += 3) {
                const auto corner = [&](std::uint32_t k) { return body.vertices[body.triangles[i + k % 3]].position; };
                const Vec3 a = vec(corner(0)), normal = normalized(cross(vec(corner(1)) - a, vec(corner(2)) - a));
                const std::array<std::uint32_t, 3> points{known(corner(0)), known(corner(1)), known(corner(2))};
                for (std::uint32_t k = 0; k < 3; ++k) {
                    const auto from = points[k], to = points[(k + 1) % 3];
                    if (from == NONE || to == NONE)
                        continue;
                    const auto piece = pieces.find(key(from, to));
                    if (piece == pieces.end())
                        continue;
                    const double level = (corner(k)[2] + corner(k + 1)[2]) / 2.0;
                    beside_[piece->second].push_back({face, normal.z > UP, corner(k + 2)[2] - level});
                }
            }
        }
    }

    const std::vector<Side> &beside(std::uint32_t piece) const { return beside_[piece]; }

    /** The edges that belong to something that goes into the body from above. */
    std::vector<bool> pockets() const {
        std::vector<bool> found(body_.edges.size());
        const auto take = [&](std::uint32_t face) {
            for (const auto edge : body_.face_edges[face])
                found[edge] = true;
        };
        for (std::uint32_t face = 1; face < body_.faces.size(); ++face) {
            if (!looks_up(face))
                continue;
            for (const auto &loop : loops(face)) {
                // Around the floor of a pocket the walls go up. Around a pocket in a face they go down.
                const double rising = loop.up - loop.down, level = 1e-6 * (loop.up + loop.down); // a step across a corner has as much of both
                if (loop.is_outer ? rising > level : rising < -level) {
                    if (loop.is_outer)
                        take(face);
                    else
                        for (const auto edge : loop.edges)
                            found[edge] = true;
                    for (const auto wall : loop.is_outer ? loop.rising : loop.falling)
                        take(wall);
                }
            }
        }
        return found;
    }

private:
    static constexpr std::uint32_t NONE = std::numeric_limits<std::uint32_t>::max();
    static std::uint64_t key(std::uint32_t a, std::uint32_t b) { return std::uint64_t{std::min(a, b)} << 32 | std::max(a, b); }

    struct Loop {
        double up = 0, down = 0; ///< How long it is where the face beside it goes up, and where it goes down.
        std::vector<std::uint32_t> rising, falling, edges;
        double low_x = std::numeric_limits<double>::infinity(), low_y = low_x, high_x = -low_x, high_y = -low_x;
        bool is_outer = false;
        double size() const { return (high_x - low_x) + (high_y - low_y); }
    };

    bool looks_up(std::uint32_t face) const {
        for (const auto edge : body_.face_edges[face])
            for (std::uint32_t i = body_.edges[edge].first; i < body_.edges[edge].first + body_.edges[edge].count; ++i)
                for (const auto &side : beside_[i])
                    if (side.face == face && side.looks_up)
                        return true;
        return false;
    }

    /** The closed lines around a face: its pieces, joined where they have an end in common. */
    std::vector<Loop> loops(std::uint32_t face) const {
        std::unordered_map<std::uint32_t, std::uint32_t> parent;
        const auto root = [&](std::uint32_t at) {
            while (true) {
                const auto next = parent.try_emplace(at, at).first->second;
                if (next == at)
                    return at;
                const auto after = parent.try_emplace(next, next).first->second;
                parent[at] = after;
                at = after;
            }
        };
        const auto each = [&](const auto &use) {
            for (const auto edge : body_.face_edges[face])
                for (std::uint32_t i = body_.edges[edge].first; i < body_.edges[edge].first + body_.edges[edge].count; ++i)
                    use(edge, i);
        };
        each([&](std::uint32_t, std::uint32_t i) {
            const auto a = root(ends_[i].first), b = root(ends_[i].second);
            parent[a] = b;
        });
        std::map<std::uint32_t, Loop> found;
        each([&](std::uint32_t edge, std::uint32_t i) {
            Loop &loop = found[root(ends_[i].first)];
            if (loop.edges.empty() || loop.edges.back() != edge)
                loop.edges.push_back(edge);
            const Vec3 from = vec(body_.segments[i].from), to = vec(body_.segments[i].to);
            for (const Vec3 &p : {from, to}) {
                loop.low_x = std::min(loop.low_x, p.x);
                loop.low_y = std::min(loop.low_y, p.y);
                loop.high_x = std::max(loop.high_x, p.x);
                loop.high_y = std::max(loop.high_y, p.y);
            }
            const double long_ = length(to - from), level = 1e-3 * long_ + 1e-6;
            for (const auto &side : beside_[i]) {
                if (side.face == face)
                    continue;
                if (side.rise > level) {
                    loop.up += long_;
                    if (loop.rising.empty() || loop.rising.back() != side.face)
                        loop.rising.push_back(side.face);
                } else if (side.rise < -level) {
                    loop.down += long_;
                    if (loop.falling.empty() || loop.falling.back() != side.face)
                        loop.falling.push_back(side.face);
                }
            }
        });
        std::vector<Loop> all;
        for (auto &[number, loop] : found)
            all.push_back(std::move(loop));
        if (!all.empty())
            std::max_element(all.begin(), all.end(), [](const Loop &a, const Loop &b) { return a.size() < b.size(); })->is_outer = true;
        return all;
    }

    const Body &body_;
    std::vector<std::vector<Side>> beside_;
    std::vector<std::pair<std::uint32_t, std::uint32_t>> ends_;
};

/** A piece of an edge that may be hidden. */
struct Piece {
    const Body *body;
    std::uint32_t segment, edge;
    bool pocket;
};

/**
 * Leaves the lowest of pieces that are right above each other, as the rim and the floor of a pocket; it stands for a pocket when one
 * of them does.
 */
void leave_lowest(std::vector<Piece> &pieces, double step) {
    const auto height = [](const Piece &p) {
        const auto &s = p.body->segments[p.segment];
        return double(s.from[2]) + s.to[2];
    };
    std::vector<std::size_t> order(pieces.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return height(pieces[a]) < height(pieces[b]); });
    // Two grids, half a step apart: points that are nearly the same are in the same cell of at least one.
    using Cells = std::array<long long, 4>;
    std::array<std::map<Cells, std::size_t>, 2> grids;
    std::vector<bool> gone(pieces.size());
    for (const auto i : order) {
        const auto &s = pieces[i].body->segments[pieces[i].segment];
        std::array<Cells, 2> cells;
        std::optional<std::size_t> below;
        for (std::size_t g = 0; g < 2; ++g) {
            const auto cell = [&](float v) { return std::llround(v / step + double(g) / 2); };
            std::array<long long, 2> a{cell(s.from[0]), cell(s.from[1])}, b{cell(s.to[0]), cell(s.to[1])};
            if (b < a)
                std::swap(a, b);
            cells[g] = {a[0], a[1], b[0], b[1]};
            if (const auto found = grids[g].find(cells[g]); found != grids[g].end())
                below = found->second;
        }
        if (below) {
            gone[i] = true;
            pieces[*below].pocket = pieces[*below].pocket || pieces[i].pocket;
        }
        for (std::size_t g = 0; g < 2; ++g)
            grids[g].emplace(cells[g], below.value_or(i));
    }
    std::size_t kept = 0;
    for (std::size_t i = 0; i < pieces.size(); ++i)
        if (!gone[i])
            pieces[kept++] = pieces[i];
    pieces.erase(pieces.begin() + static_cast<std::ptrdiff_t>(kept), pieces.end());
}

} // namespace

Ghosts find_ghosts(const Scene &scene, const std::atomic<bool> &cancelled) {
    Ghosts ghosts;
    const auto bounds = scene.bounds();
    if (!bounds)
        return ghosts;
    const double across = length(bounds->high - bounds->low);
    if (!(across > 0))
        return ghosts;

    std::vector<Piece> pieces;
    std::vector<std::shared_ptr<const Body>> standing; // which the pieces point into
    for (const auto &[id, placed] : scene.bodies()) {
        if (cancelled)
            return ghosts;
        const auto &body = standing.emplace_back(in_place(placed));
        const Surroundings around(*body);
        const auto pockets = around.pockets();
        for (std::uint32_t edge = 1; edge < body->edges.size(); ++edge) {
            for (std::uint32_t i = body->edges[edge].first; i < body->edges[edge].first + body->edges[edge].count; ++i) {
                const auto &sides = around.beside(i);
                if (in_plan(vec(body->segments[i].to) - vec(body->segments[i].from)) > across * 1e-6 &&
                    std::any_of(sides.begin(), sides.end(), [](const Side &side) { return side.looks_up; }))
                    pieces.push_back({body.get(), i, edge, pockets[edge]});
            }
        }
    }
    leave_lowest(pieces, across * 1e-5);

    const double aside = std::min(std::max(CHORD, across * 4e-4), across * 0.01), step = across / 256, under = bounds->low.z - across;
    const auto is_hidden = [&](const Vec3 &at, const Vec3 &way) {
        const double size = in_plan(way);
        const Vec3 off{-way.y / size * aside, way.x / size * aside, 0};
        for (const Vec3 &beside : {at + off, at - off}) {
            const Ray ray{{beside.x, beside.y, under}, {0, 0, 1}};
            if (!scene.first_along(ray, at.z - under - aside / 2))
                return false;
        }
        return true;
    };

    std::vector<Vec3> run;
    bool run_is_pocket = false;
    const auto end_run = [&] {
        if (run.size() > 1)
            (run_is_pocket ? ghosts.pockets : ghosts.outlines).push_back(std::move(run));
        run.clear();
    };
    const Piece *before = nullptr;
    for (const auto &piece : pieces) {
        if (cancelled)
            return ghosts;
        if (!before || piece.body != before->body || piece.edge != before->edge || piece.segment != before->segment + 1 ||
            piece.pocket != before->pocket)
            end_run();
        before = &piece;
        run_is_pocket = piece.pocket;
        const Vec3 from = vec(piece.body->segments[piece.segment].from), way = vec(piece.body->segments[piece.segment].to) - from;
        const int count = std::max(1, int(std::ceil(in_plan(way) / step)));
        const auto hidden_at = [&](double part) { return is_hidden(from + way * part, way); };
        double last = 0;
        bool was = false;
        for (int i = 0; i < count; ++i) {
            const double part = (i + 0.5) / count;
            const bool hidden = hidden_at(part);
            if (i == 0) {
                if (!hidden)
                    end_run();
                else if (run.empty())
                    run.push_back(from);
            } else if (hidden != was) {
                double same = last, other = part;
                for (int n = 0; n < HALVINGS; ++n) {
                    const double half = (same + other) / 2;
                    (hidden_at(half) == was ? same : other) = half;
                }
                run.push_back(from + way * ((same + other) / 2));
                if (!hidden)
                    end_run();
            }
            last = part;
            was = hidden;
        }
        if (was)
            run.push_back(from + way);
    }
    end_run();
    return ghosts;
}

std::shared_ptr<const Body> dashes(const Lines &lines, double dash, double gap) {
    double all = 0;
    for (const auto &line : lines)
        for (std::size_t i = 0; i + 1 < line.size(); ++i)
            all += length(line[i + 1] - line[i]);
    if (!(all > 0) || !(dash > 0) || !(gap >= 0))
        return nullptr;
    if (const double more = all / (dash + gap) / double(MOST); more > 1) {
        dash *= more;
        gap *= more;
    }

    std::vector<float> points;
    std::vector<std::uint32_t> starts{0}, numbers;
    const auto add = [&](const Vec3 &p) {
        for (const double v : {p.x, p.y, p.z})
            points.push_back(static_cast<float>(v));
    };
    const auto end = [&] {
        starts.push_back(static_cast<std::uint32_t>(points.size() / 3));
        numbers.push_back(static_cast<std::uint32_t>(starts.size() - 1));
    };
    for (const auto &line : lines) {
        if (line.size() < 2)
            continue;
        double size = 0;
        for (std::size_t i = 0; i + 1 < line.size(); ++i)
            size += length(line[i + 1] - line[i]);
        // Stretched a little, so that a line begins and ends with a dash and its ends can be seen.
        const double whole = std::max(0.0, std::round((size - dash) / (dash + gap)));
        const double stretch = size / (whole * (dash + gap) + dash), on = whole > 0 ? dash * stretch : size * 2, off = gap * stretch;
        bool drawing = true;
        double left = on;
        add(line[0]);
        for (std::size_t i = 0; i + 1 < line.size(); ++i) {
            const Vec3 way = line[i + 1] - line[i];
            const double piece = length(way);
            double done = 0;
            while (piece - done > left) {
                done += left;
                add(line[i] + way * (done / piece));
                if (drawing)
                    end();
                drawing = !drawing;
                left = drawing ? on : off;
            }
            left -= piece - done;
            if (drawing)
                add(line[i + 1]);
        }
        if (drawing)
            end();
    }
    const hc_mesh mesh{0, nullptr, nullptr, 0, nullptr, nullptr, numbers.size(), starts.data(), numbers.data(), points.data()};
    return std::make_shared<Body>(mesh);
}

} // namespace render
