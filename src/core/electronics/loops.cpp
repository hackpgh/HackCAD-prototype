#include "core/electronics/loops.h"

#include "core/artwork/outlines.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using kernel::Point2;

/** The most comparisons of two straight pieces: a second or two. */
constexpr std::uint64_t MOST_COMPARED = 200'000'000;

double apart(Point2 a, Point2 b) { return std::hypot(a.x - b.x, a.y - b.y); }

/** The same piece starting at another point, and ending at one when it is given. */
kernel::Curve between(kernel::Curve curve, Point2 from, std::optional<Point2> to) {
    std::visit(
        [&](auto &one) {
            using T = std::decay_t<decltype(one)>;
            if constexpr (std::is_same_v<T, kernel::Line> || std::is_same_v<T, kernel::Arc>) {
                one.from = from;
                one.to = to.value_or(one.to);
            } else if constexpr (std::is_same_v<T, kernel::Bezier>) {
                one.poles.front() = from;
                one.poles.back() = to.value_or(one.poles.back());
            }
        },
        curve);
    return curve;
}

/** The ends of pieces by the square they lie in, so that the next one is found without asking all. */
class Ends {
  public:
    explicit Ends(double size) : size_(size) {}
    void add(Point2 at, std::size_t piece, bool start) { squares_[square(at)].push_back({at, piece, start}); }
    struct End {
        Point2 at;
        std::size_t piece = 0;
        bool start = true;
    };
    /** The nearest end of a piece that is not used yet. */
    [[nodiscard]] std::optional<End> nearest(Point2 at, const std::vector<char> &used) const {
        std::optional<End> best;
        const auto [x, y] = square(at);
        for (auto i = x - 1; i <= x + 1; ++i)
            for (auto j = y - 1; j <= y + 1; ++j)
                if (const auto found = squares_.find({i, j}); found != squares_.end())
                    for (const auto &end : found->second)
                        if (!used[end.piece] && apart(end.at, at) <= size_ && (!best || apart(end.at, at) < apart(best->at, at)))
                            best = end;
        return best;
    }

  private:
    using Square = std::pair<std::int64_t, std::int64_t>;
    [[nodiscard]] Square square(Point2 at) const { return {std::llround(std::floor(at.x / size_)), std::llround(std::floor(at.y / size_))}; }
    double size_;
    std::map<Square, std::vector<End>> squares_;
};

double turn(Point2 a, Point2 b, Point2 c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); }

struct Side {
    Point2 a, b;
    std::size_t ring, place;
    [[nodiscard]] double low() const { return std::min(a.x, b.x); }
    [[nodiscard]] double high() const { return std::max(a.x, b.x); }
};

/** Where two straight pieces meet, when they do. */
std::optional<Point2> meeting(const Side &one, const Side &other) {
    if (std::max(one.a.y, one.b.y) < std::min(other.a.y, other.b.y) || std::max(other.a.y, other.b.y) < std::min(one.a.y, one.b.y))
        return std::nullopt;
    const double a = turn(one.a, one.b, other.a), b = turn(one.a, one.b, other.b), c = turn(other.a, other.b, one.a), d = turn(other.a, other.b, one.b);
    if ((a > 0 && b > 0) || (a < 0 && b < 0) || (c > 0 && d > 0) || (c < 0 && d < 0))
        return std::nullopt;
    if (a == b) // on one line, and their boxes meet
        return one.low() > other.low() ? (one.a.x < one.b.x ? one.a : one.b) : (other.a.x < other.b.x ? other.a : other.b);
    const double along = a / (a - b);
    return Point2{other.a.x + (other.b.x - other.a.x) * along, other.a.y + (other.b.y - other.a.y) * along};
}

} // namespace

Chains chains_of(const std::vector<LoosePiece> &all, double tolerance) {
    Chains result;
    std::vector<const LoosePiece *> pieces;
    Ends ends(tolerance);
    std::set<std::array<double, 6>> seen;
    for (const auto &piece : all) {
        if (std::holds_alternative<kernel::Circle>(piece.curve)) {
            result.closed.push_back({{piece.curve}, {piece.key}, piece.line});
            continue;
        }
        auto from = artwork::start_of(piece.curve), to = artwork::end_of(piece.curve);
        const auto middle = artwork::point_on(piece.curve, 0.5);
        if (apart(from, to) <= tolerance && apart(from, middle) <= tolerance)
            continue;
        if (std::pair(to.x, to.y) < std::pair(from.x, from.y))
            std::swap(from, to);
        if (!seen.insert({from.x, from.y, to.x, to.y, middle.x, middle.y}).second)
            continue;
        ends.add(artwork::start_of(piece.curve), pieces.size(), true);
        ends.add(artwork::end_of(piece.curve), pieces.size(), false);
        pieces.push_back(&piece);
    }
    std::vector<char> used(pieces.size(), 0);
    for (std::size_t first = 0; first < pieces.size(); ++first) {
        if (used[first])
            continue;
        used[first] = 1;
        Chain chain{{pieces[first]->curve}, {pieces[first]->key}, pieces[first]->line};
        bool closed = false;
        // Onward from its end; when that leads nowhere, the other way round once.
        for (int way = 0; way < 2 && !closed; ++way) {
            for (;;) {
                const auto start = artwork::start_of(chain.line.front()), end = artwork::end_of(chain.line.back());
                if (apart(start, end) <= tolerance) {
                    closed = true;
                    break;
                }
                const auto next = ends.nearest(end, used);
                if (!next)
                    break;
                used[next->piece] = 1;
                const auto &piece = *pieces[next->piece];
                chain.line.push_back(between(next->start ? piece.curve : artwork::reversed(piece.curve), end, std::nullopt));
                chain.keys.push_back(piece.key);
            }
            if (!closed) {
                chain.line = artwork::reversed(chain.line);
                std::ranges::reverse(chain.keys);
            }
        }
        if (closed)
            chain.line.back() = between(chain.line.back(), artwork::start_of(chain.line.back()), artwork::start_of(chain.line.front()));
        (closed ? result.closed : result.open).push_back(std::move(chain));
    }
    return result;
}

std::optional<std::vector<RingCrossing>> crossings_of(const std::vector<std::vector<Point2>> &rings) {
    std::vector<Side> sides;
    for (std::size_t ring = 0; ring < rings.size(); ++ring)
        for (std::size_t i = 0; i < rings[ring].size(); ++i)
            sides.push_back({rings[ring][i], rings[ring][(i + 1) % rings[ring].size()], ring, i});
    std::ranges::sort(sides, {}, &Side::low);
    std::vector<RingCrossing> found;
    std::set<std::pair<std::size_t, std::size_t>> pairs;
    std::uint64_t compared = 0;
    for (std::size_t i = 0; i < sides.size(); ++i)
        for (std::size_t j = i + 1; j < sides.size() && sides[j].low() <= sides[i].high(); ++j) {
            if (++compared > MOST_COMPARED)
                return std::nullopt;
            const auto &one = sides[i], &other = sides[j];
            if (one.ring == other.ring) {
                const auto count = rings[one.ring].size();
                if ((one.place + 1) % count == other.place || (other.place + 1) % count == one.place)
                    continue;
            }
            const auto at = meeting(one, other);
            if (!at)
                continue;
            if (const auto [a, b] = std::minmax(one.ring, other.ring); pairs.insert({a, b}).second)
                found.push_back({a, b, *at});
        }
    return found;
}

} // namespace core::electronics
