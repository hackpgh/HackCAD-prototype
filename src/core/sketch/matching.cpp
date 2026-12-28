// Regions of the same shape (R-FEAT-004 C1). An outline is read as a ring of tokens: each piece by its length (and an arc by its
// radius and how far it turns), and each corner by the angle it turns. A turned copy gives the same ring from another start; a
// mirrored one the same ring backwards, as it is walked the other way round.
#include "core/sketch/regions.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string>
#include <vector>

namespace sketch {
namespace {

constexpr double CLOSE = 0.001;  // mm, R-FEAT-004 C1
constexpr double TURNED = 1e-4;  // radians: about 0.001 mm over 10 mm
constexpr double STRAIGHT = 1e-7; // radians: pieces that go on without a corner

enum class What { line, arc, other, corner };

struct Token {
    What what;
    double size = 0;  ///< Length of a piece, angle of a corner.
    double radius = 0; ///< Of an arc.
};

/** Where a piece heads at its start and at its end, as it is walked. */
Vec heading(const Piece &piece, double t) {
    const auto towards = piece.curve.towards(t);
    const double l = length(towards);
    const double sign = piece.to >= piece.from ? 1 : -1;
    return l > 0 ? towards * (sign / l) : Vec{1, 0};
}

double turn_between(Vec a, Vec b) { return std::atan2(cross(a, b), dot(a, b)); }

/** The length of a piece, measured along it. */
double length_of(const Piece &piece) {
    const auto &c = piece.curve;
    if (c.straight && !c.cubic)
        return length(c.at(piece.to) - c.at(piece.from));
    if (c.round() && std::abs(length(c.along) - length(c.across)) < 1e-12 && std::abs(dot(c.along, c.across)) < 1e-9)
        return std::abs(piece.to - piece.from) * length(c.along);
    double sum = 0;
    constexpr int STEPS = 256;
    for (int i = 0; i < STEPS; ++i)
        sum += length(c.at(piece.from + (piece.to - piece.from) * (i + 1) / STEPS) - c.at(piece.from + (piece.to - piece.from) * i / STEPS));
    return sum;
}

/** The ring of one outline; pieces that go on without a corner are one. */
std::vector<Token> ring_of(const std::vector<Piece> &pieces) {
    std::vector<Token> ring;
    for (std::size_t i = 0; i < pieces.size(); ++i) {
        const auto &piece = pieces[i];
        const auto &c = piece.curve;
        const bool circular = c.round() && std::abs(length(c.along) - length(c.across)) < 1e-9 * (1 + length(c.along)) &&
                              std::abs(dot(c.along, c.across)) < 1e-9 * (1 + dot(c.along, c.along));
        // An arc's radius is signed by the way it bends as it is walked: left is more.
        const double bends = cross(c.along, c.across) * (piece.to - piece.from) >= 0 ? 1 : -1;
        const Token token{.what = c.straight && !c.cubic ? What::line : circular ? What::arc : What::other,
                          .size = length_of(piece),
                          .radius = circular ? bends * length(c.along) : 0};
        const auto &next = pieces[(i + 1) % pieces.size()];
        const double turn = turn_between(heading(piece, piece.to), heading(next, next.from));
        ring.push_back(token);
        ring.push_back({.what = What::corner, .size = turn, .radius = 0});
    }
    // Pieces with no corner between them that are of one line or one circle become one.
    std::vector<Token> joined;
    for (const auto &token : ring) {
        if (token.what == What::corner && std::abs(token.size) < STRAIGHT)
            continue;
        if (token.what != What::corner && !joined.empty() && joined.back().what == token.what && token.what != What::other &&
            std::abs(joined.back().radius - token.radius) < 1e-9) {
            // The corner between them was left out, so the two follow each other.
            joined.back().size += token.size;
            continue;
        }
        joined.push_back(token);
    }
    // The first and the last piece may be one too.
    if (joined.size() > 2 && joined.front().what != What::corner && joined.back().what == joined.front().what &&
        joined.front().what != What::other && std::abs(joined.front().radius - joined.back().radius) < 1e-9) {
        joined.front().size += joined.back().size;
        joined.pop_back();
    }
    return joined;
}

bool same(const Token &a, const Token &b) {
    if (a.what != b.what)
        return false;
    if (a.what == What::corner)
        return std::abs(a.size - b.size) <= TURNED;
    return std::abs(a.size - b.size) <= CLOSE && std::abs(a.radius - b.radius) <= CLOSE;
}

/** Whether two rings are the same from some start, forwards or backwards. */
bool congruent(const std::vector<Token> &a, std::vector<Token> b) {
    if (a.size() != b.size())
        return false;
    const std::size_t n = a.size();
    for (int way = 0; way < 2; ++way) {
        for (std::size_t start = 0; start < n; ++start) {
            bool all = true;
            for (std::size_t i = 0; i < n && all; ++i)
                all = same(a[i], b[(start + i) % n]);
            if (all)
                return true;
        }
        std::reverse(b.begin(), b.end());
    }
    return false;
}

bool same_shape(const Region &a, const Region &b) {
    if (a.pieces.size() != b.pieces.size() || a.pieces.empty() || std::abs(a.area - b.area) > CLOSE * 10 * (1 + std::sqrt(std::abs(a.area))))
        return false;
    if (!congruent(ring_of(a.pieces.front()), ring_of(b.pieces.front())))
        return false;
    std::vector<bool> taken(b.pieces.size(), false);
    for (std::size_t i = 1; i < a.pieces.size(); ++i) {
        bool found = false;
        for (std::size_t j = 1; j < b.pieces.size() && !found; ++j)
            if (!taken[j] && congruent(ring_of(a.pieces[i]), ring_of(b.pieces[j])))
                taken[j] = found = true;
        if (!found)
            return false;
    }
    return true;
}

} // namespace

std::vector<std::string> matching(const Regions &regions, const std::string &name) {
    const auto chosen = std::find_if(regions.list.begin(), regions.list.end(), [&](const Region &r) { return r.name == name; });
    std::vector<std::string> found;
    if (chosen == regions.list.end() || !chosen->letters.empty()) // a text is like no other
        return found;
    for (const auto &region : regions.list)
        if (&region != &*chosen && region.letters.empty() && same_shape(*chosen, region))
            found.push_back(region.name);
    return found;
}

} // namespace sketch
