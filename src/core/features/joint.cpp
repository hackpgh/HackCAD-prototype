/**
 * @file
 * Where the joints of woodworking go and how large they are.
 */
#include "core/features/joint.h"

#include "core/kernel/anatomy.h"
#include "core/kernel/history.h"
#include "core/kernel/thread.h"
#include "core/naming/names.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace features::joint {
namespace {

using kernel::Error;
using kernel::Failure;
using kernel::Point2;
using kernel::Result;
using kernel::Shape;
using kernel::Vec3;

constexpr double NEAR = 0.001;       // mm: what counts as equal
constexpr double BESIDE_DEFAULT = INCH / 4; // the shoulders of a tenon

struct Word {
    Kind kind;
    const char *name, *called, *longer;
};
constexpr std::array<Word, 6> WORDS{{{Kind::dado, "dado", "Dado", "dado"},
                                     {Kind::rabbet, "rabbet", "Rabbet", "rabbet"},
                                     {Kind::box, "box", "Box joint", "box joint"},
                                     {Kind::tenon, "tenon", "Mortise and tenon", "tenon"},
                                     {Kind::dowel, "dowel", "Dowels", ""},
                                     {Kind::pocket, "pocket", "Pocket holes", ""}}};

const Word &word(Kind kind) {
    return *std::ranges::find_if(WORDS, [&](const Word &one) { return one.kind == kind; });
}

Vec3 add(const Vec3 &a, const Vec3 &b, double by = 1) { return {a.x + b.x * by, a.y + b.y * by, a.z + b.z * by}; }
double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 cross(const Vec3 &a, const Vec3 &b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
double size(const Vec3 &a) { return std::sqrt(dot(a, a)); }
Vec3 unit(const Vec3 &a) { return add({}, a, 1 / size(a)); }

/** One of two opposite directions, always the same whatever the kernel numbers first: z, then y, then x points up. */
Vec3 upward(const Vec3 &way) {
    for (const double part : {way.z, way.y, way.x})
        if (std::abs(part) > 1e-6)
            return part > 0 ? way : add({}, way, -1);
    return way;
}

Failure no(std::string reason) { return {Error::bad_input, std::move(reason)}; }

/** A flat face with its corners. */
struct Flat {
    Vec3 centre, normal;
    std::vector<Vec3> corners;
};

Result<std::vector<Flat>> flats(const Shape &shape) {
    const auto parts = kernel::anatomy(shape);
    if (!parts)
        return parts.failure();
    std::vector<std::uint32_t> faces(parts->faces.size()), corners(parts->corners.size());
    for (std::size_t i = 0; i < faces.size(); ++i)
        faces[i] = static_cast<std::uint32_t>(i + 1);
    for (std::size_t i = 0; i < corners.size(); ++i)
        corners[i] = static_cast<std::uint32_t>(i + 1);
    const auto seen = kernel::looks(shape, kernel::Part::face, faces);
    const auto places = kernel::looks(shape, kernel::Part::corner, corners);
    if (!seen || !places)
        return seen ? places.failure() : seen.failure();
    std::vector<Flat> all;
    for (std::size_t i = 0; i < faces.size(); ++i) {
        const auto &one = (*seen)[i];
        if (one.form != kernel::Form::flat || !one.direction)
            continue;
        Flat flat{one.centre, *one.direction, {}};
        for (std::size_t c = 0; c < corners.size(); ++c)
            if (std::ranges::find(parts->corners[c], faces[i]) != parts->corners[c].end())
                flat.corners.push_back((*places)[c].centre);
        all.push_back(std::move(flat));
    }
    return all;
}

/** The two directions and the sizes of a face that is a rectangle; nothing for another one. */
struct Rectangle {
    Vec3 centre, u, v;
    double width, thickness;
};
std::optional<Rectangle> rectangle(const Flat &face) {
    if (face.corners.size() != 4)
        return std::nullopt;
    // Seen from one corner, the farthest one lies across it, and the other two are its neighbours.
    const auto &start = face.corners[0];
    std::array<Vec3, 3> others{};
    std::size_t count = 0;
    for (std::size_t i = 1; i < 4; ++i)
        others[count++] = add(face.corners[i], start, -1);
    std::ranges::sort(others, {}, [](const Vec3 &one) { return size(one); });
    const auto &shorter = others[0], &longer = others[1], &across = others[2];
    if (size(shorter) < NEAR || std::abs(dot(shorter, longer)) > NEAR * size(longer) || size(add(add(shorter, longer), across, -1)) > 0.01)
        return std::nullopt;
    const bool square = size(longer) - size(shorter) < 0.01;
    auto u = upward(unit(longer)), v = upward(unit(shorter));
    if (square && std::abs(v.z) > std::abs(u.z) + 1e-6)
        std::swap(u, v);
    return Rectangle{add(start, across, 0.5), u, v, size(longer), size(shorter)};
}

/** How far the last wood is from a point, looking along a direction; nothing when there is none ahead. */
Result<std::optional<double>> last_wood(const Shape &shape, const Vec3 &from, const Vec3 &way) {
    const auto found = kernel::crossings(shape, from, way);
    if (!found)
        return found.failure();
    std::optional<double> last;
    for (const double at : *found)
        if (at > 1e-6)
            last = std::max(last.value_or(0), at);
    return last;
}

/** The least wood behind a rectangle on the face of the first part, seen from its middle and from near its corners. */
Result<double> behind(const Shape &first, const Contact &where, double u, double v, double wide, double high) {
    constexpr double IN = 0.01;
    double least = 1e9;
    bool any = false;
    for (const auto &[du, dv] : {std::pair{0.0, 0.0}, std::pair{-1.0, -1.0}, std::pair{1.0, -1.0}, std::pair{1.0, 1.0}, std::pair{-1.0, 1.0}}) {
        const auto from = where.at(u + du * (wide / 2 - std::min(IN, wide / 4)), v + dv * (high / 2 - std::min(IN, high / 4)), -IN);
        const auto last = last_wood(first, from, add({}, where.n, -1));
        if (!last)
            return last.failure();
        if (*last) {
            least = std::min(least, **last + IN);
            any = true;
        }
    }
    return any ? least : 0.0;
}

/** Both extents of points along a direction from a place. */
std::pair<double, double> extent(const std::vector<Vec3> &points, const Vec3 &from, const Vec3 &way) {
    double low = 1e9, high = -1e9;
    for (const auto &point : points) {
        low = std::min(low, dot(add(point, from, -1), way));
        high = std::max(high, dot(add(point, from, -1), way));
    }
    return {low, high};
}

std::vector<Vec3> box_corners(const kernel::Measures &box) {
    std::vector<Vec3> all;
    for (const double x : {box.low.x, box.high.x})
        for (const double y : {box.low.y, box.high.y})
            for (const double z : {box.low.z, box.high.z})
                all.push_back({x, y, z});
    return all;
}

/** Lays out one joint; the parts of its work share the shapes and the settings. */
class Maker {
  public:
    Maker(const Shape &first, const Contact &where, const Settings &settings) : first_(first) {
        made_.where = where;
        made_.used = settings;
    }

    Result<Layout> all() {
        const auto &used = made_.used;
        if (used.gap < 0 || used.gap > MOST_GAP + NEAR)
            return no("The gap can be at most " + text(MOST_GAP) + ".");
        std::optional<Failure> wrong;
        switch (used.kind) {
        case Kind::dado:
        case Kind::rabbet:
            wrong = groove();
            break;
        case Kind::box:
            wrong = box();
            break;
        case Kind::tenon:
            wrong = tenon();
            break;
        case Kind::dowel:
            wrong = dowels();
            break;
        case Kind::pocket:
            wrong = pockets();
            break;
        }
        if (wrong)
            return *wrong;
        return std::move(made_);
    }

  private:
    const Shape &first_;
    Layout made_;

    std::string text(double length) const { return stock::length_text(length, made_.used.units); }

    /** A box in the frame of the contact. `n0` is its deep end. */
    void add_box(const std::string &part, bool first, bool adds, double u0, double u1, double v0, double v1, double n0, double n1) {
        const auto &at = made_.where;
        made_.pieces.push_back({.part = part, .first = first, .adds = adds, .from = at.at((u0 + u1) / 2, (v0 + v1) / 2, n0),
                                .to = at.at((u0 + u1) / 2, (v0 + v1) / 2, n1), .u = at.u, .v = at.v, .wide = u1 - u0, .high = v1 - v0});
    }

    static bool above(const std::optional<double> &value) { return !value || *value > NEAR; }

    std::optional<Failure> groove() {
        auto &used = made_.used;
        const auto &at = made_.where;
        const bool rabbet = used.kind == Kind::rabbet;
        const int end = corner(at);
        if (rabbet && end == 0)
            return no("A rabbet needs two parts that meet at a corner.");
        const double depth = used.depth.value_or(rabbet ? at.room / 2 : INCH / 4);
        used.depth = depth;
        if (!above(used.depth))
            return no("The depth must be more than 0.");
        const auto wood = behind(first_, at, 0, 0, at.width, at.thickness);
        if (!wood)
            return wood.failure();
        if (*wood - depth < THIN - NEAR)
            return no("A " + std::string(name_of(used.kind)) + " " + text(depth) + " deep leaves " + text(std::max(0.0, *wood - depth)) +
                      " of the " + text(*wood) + " there is: at least " + text(THIN) + " must remain.");
        double low = -(at.thickness + used.gap) / 2, high = -low;
        if (rabbet) { // open at the end, all the room on its one wall
            (end > 0 ? low : high) = -end * (at.thickness / 2 + used.gap);
            (end > 0 ? high : low) = (end > 0 ? std::max(at.high_v, at.thickness / 2) : std::min(at.low_v, -at.thickness / 2));
        }
        add_box(rabbet ? "rabbet" : "groove", true, false, -at.width / 2, at.width / 2, low, high, -depth, 0);
        lengthen("end", -at.width / 2, at.width / 2, depth);
        return std::nullopt;
    }

    /** The second part, made longer over all its thickness between two places of its width, down to a depth in the first. */
    void lengthen(const std::string &part, double u0, double u1, double depth) {
        const auto &at = made_.where;
        add_box(part, false, true, u0, u1, -at.thickness / 2, at.thickness / 2, -depth, at.apart);
        made_.longer = depth + at.apart;
    }

    std::optional<Failure> box() {
        auto &used = made_.used;
        const auto &at = made_.where;
        const int end = corner(at);
        if (end == 0)
            return no("A box joint needs two parts that meet at a corner.");
        const auto wood = behind(first_, at, 0, 0, at.width, at.thickness);
        if (!wood)
            return wood.failure();
        const double thin = std::min(*wood, at.thickness);
        if (!used.fingers) {
            auto count = static_cast<int>(std::floor(at.width / thin + 1e-6));
            count -= count % 2 == 0 ? 1 : 0;
            if (count < 3)
                return no("The parts are too narrow for a box joint: three fingers of " + text(thin) + " need " + text(3 * thin) + ".");
            used.fingers = count;
        }
        const double count = *used.fingers, wide = at.width / count;
        if (count < 3 || count != std::floor(count) || std::fmod(count, 2) != 1)
            return no("A box joint has an odd number of fingers, 3 or more.");
        if (wide - used.gap < THIN - NEAR)
            return no("Fingers must be at least " + text(THIN) + " wide: " + std::to_string(static_cast<int>(count)) + " are too many.");
        const double low = end > 0 ? -at.thickness / 2 : std::min(at.low_v, -at.thickness / 2);
        const double high = end > 0 ? std::max(at.high_v, at.thickness / 2) : at.thickness / 2;
        for (int i = 1; i < static_cast<int>(count); i += 2) {
            const double u0 = -at.width / 2 + i * wide, u1 = u0 + wide;
            const auto number = std::to_string((i + 1) / 2);
            add_box("slot" + number, true, false, u0 - used.gap / 2, u1 + used.gap / 2, low, high, -*wood, 0);
            lengthen("finger" + number, u0, u1, *wood);
        }
        return std::nullopt;
    }

    /** Why a hole that is `wide` by `high` at a place of the end cannot go `deep` into the first part. */
    std::optional<Failure> too_thin(const std::string &what, double u, double v, double wide, double high, double deep) {
        const auto &at = made_.where;
        const auto wood = behind(first_, at, u, v, wide, high);
        if (!wood)
            return wood.failure();
        const auto rule = " must remain.";
        if (*wood - deep < THIN_BESIDE - NEAR)
            return no(what + " " + text(deep) + " deep leaves " + text(std::max(0.0, *wood - deep)) + " of the " + text(*wood) +
                      " there is: at least " + text(THIN_BESIDE) + rule);
        const auto middle = at.at(u, v, -deep / 2);
        for (const auto &[way, half] : {std::pair{at.u, wide / 2}, std::pair{at.v, high / 2}})
            for (const double sign : {-1.0, 1.0}) {
                const auto last = last_wood(first_, middle, add({}, way, sign));
                if (!last)
                    return last.failure();
                if (const double left = last->value_or(0) - half; left < THIN_BESIDE - NEAR)
                    return no(what + " leaves " + text(std::max(0.0, left)) + " of wood beside it: at least " + text(THIN_BESIDE) + rule);
            }
        return std::nullopt;
    }

    std::optional<Failure> tenon() {
        auto &used = made_.used;
        const auto &at = made_.where;
        if (!used.thickness)
            used.thickness = std::max(1.0, std::round(at.thickness / 3 / (INCH / 16))) * (INCH / 16); // a third, to the nearest 1/16 in
        if (!used.length)
            used.length = INCH;
        if (!used.shoulder)
            used.shoulder = BESIDE_DEFAULT;
        const double wide = at.width - 2 * *used.shoulder;
        if (!above(used.length) || !above(used.thickness) || *used.shoulder < 0)
            return no("A tenon needs a thickness and a length above 0.");
        if (*used.thickness > at.thickness + NEAR)
            return no("The tenon is thicker than its part, which is " + text(at.thickness) + ".");
        if (wide < THIN_BESIDE - NEAR)
            return no("Shoulders of " + text(*used.shoulder) + " leave no tenon on a part " + text(at.width) + " wide.");
        const double deep = *used.length - at.apart;
        if (auto thin = too_thin("A mortise", 0, 0, wide + used.gap, *used.thickness + used.gap, deep))
            return thin;
        const double u = wide / 2, v = *used.thickness / 2, room = used.gap / 2;
        add_box("mortise", true, false, -u - room, u + room, -v - room, v + room, -deep, 0);
        add_box("tenon", false, true, -u, u, -v, v, -deep, at.apart);
        made_.longer = *used.length;
        return std::nullopt;
    }

    /** Where the dowels or pocket holes go along the width (R-WOOD-006 C5, C6); a narrow end has one in its middle. */
    std::optional<std::vector<double>> places(double across) {
        auto &used = made_.used;
        const double width = made_.where.width;
        if (!used.edge)
            used.edge = INCH;
        if (!used.spacing)
            used.spacing = 6 * INCH;
        const double span = width - 2 * *used.edge;
        if (*used.edge < NEAR || *used.spacing < across + THIN_BESIDE)
            return std::nullopt;
        if (span < 2 * across)
            return std::vector<double>{0.0};
        const auto count = static_cast<std::size_t>(std::ceil(span / *used.spacing - 1e-6)) + 1;
        std::vector<double> all;
        for (std::size_t i = 0; i < count; ++i)
            all.push_back(-span / 2 + span * static_cast<double>(i) / static_cast<double>(count - 1));
        return all;
    }

    /** Why the holes do not fit in the end of the second part. */
    std::optional<Failure> second_too_thin(const std::string &what, const std::vector<double> &where, double across) const {
        const auto &at = made_.where;
        const double beside = std::min(at.width / 2 - std::abs(where.front()), at.thickness / 2) - across / 2;
        if (beside < THIN_BESIDE - NEAR)
            return no(what + " " + text(across) + " wide leaves " + text(std::max(0.0, beside)) + " of wood beside it in a part " +
                      text(at.thickness) + " thick: at least " + text(THIN_BESIDE) + " must remain.");
        return std::nullopt;
    }

    std::optional<Failure> dowels() {
        auto &used = made_.used;
        const auto &at = made_.where;
        if (!used.diameter)
            used.diameter = INCH * 3 / 8;
        if (!used.depth)
            used.depth = INCH;
        if (!above(used.diameter) || !above(used.depth))
            return no("A dowel needs a diameter and a depth above 0.");
        const auto along = places(*used.diameter);
        if (!along)
            return no("The dowels must be farther from the edge and from each other.");
        if (auto thin = second_too_thin("A dowel hole", *along, *used.diameter))
            return thin;
        if (at.along - *used.depth < THIN_BESIDE - NEAR)
            return no("A dowel hole " + text(*used.depth) + " deep goes through the part that is joined on: at least " + text(THIN_BESIDE) + " must remain.");
        std::size_t number = 0;
        for (const double u : *along) {
            if (auto thin = too_thin("A dowel hole", u, 0, *used.diameter, *used.diameter, *used.depth))
                return thin;
            const auto part = "hole" + std::to_string(++number);
            for (const bool first : {true, false}) {
                const double from = first ? -*used.depth : at.apart, to = first ? 0 : at.apart + *used.depth;
                made_.pieces.push_back({.part = part, .first = first, .from = at.at(u, 0, from), .to = at.at(u, 0, to), .u = at.u, .v = at.v,
                                        .wide = *used.diameter, .high = *used.diameter, .round = true});
            }
        }
        made_.fasteners = along->size();
        return std::nullopt;
    }

    /** Whether the pocket holes start on the side of v or against it: under the part, else on the inside, where they are not seen. */
    double pocket_side() const {
        const auto &at = made_.where;
        double side = 1;
        if (std::abs(at.v.z) > 0.5)
            side = at.v.z > 0 ? -1 : 1;
        else if (std::abs(dot(at.inward, at.v)) > 0.01)
            side = dot(at.inward, at.v) > 0 ? 1 : -1;
        return made_.used.other_face ? -side : side;
    }

    std::optional<Failure> pockets() {
        constexpr double DRILL = INCH * 3 / 8, PILOT = INCH * 9 / 64, SHANK = INCH / 8, HEAD = INCH * 5 / 16, HEAD_HIGH = INCH / 16;
        auto &used = made_.used;
        const auto &at = made_.where;
        const double angle = POCKET_ANGLE * std::numbers::pi / 180, steep = std::sin(angle), flat = std::cos(angle);
        const auto wood = behind(first_, at, 0, 0, at.width, NEAR);
        if (!wood)
            return wood.failure();
        if (!used.screw) {
            used.screw = screw_for(at.thickness);
            while (*used.screw / 2 * flat > *wood - NEAR && *used.screw > INCH + NEAR) // a shorter one, so that it stays inside
                *used.screw -= INCH / 4;
        }
        if (*used.screw < INCH / 2 - NEAR)
            return no("A pocket-hole screw must be at least " + text(INCH / 2) + " long.");
        const double half = *used.screw / 2;
        if (half * flat > *wood - NEAR)
            return no("Screws " + text(*used.screw) + " long come out of the other side of a part " + text(*wood) + " thick: choose shorter ones.");
        const auto along = places(DRILL);
        if (!along)
            return no("The pocket holes must be farther from the edge and from each other.");
        if (at.width / 2 - std::abs(along->front()) - DRILL / 2 < THIN_BESIDE - NEAR)
            return no("A pocket hole would leave less than " + text(THIN_BESIDE) + " of wood beside it.");
        // The axis runs through the middle of the end; the wide part of the hole stops half a screw from it, where the head sits.
        const double under = at.thickness / 2 + half * steep - DRILL / 2 * flat;
        const double mouth = (at.thickness / 2 + DRILL / 2 * flat) / steep;
        if (half * steep + DRILL / 2 * flat < 0 || under < THIN_BESIDE - NEAR)
            return no("A pocket hole leaves " + text(std::max(0.0, under)) + " of wood under it in a part " + text(at.thickness) +
                      " thick: at least " + text(THIN_BESIDE) + " must remain.");
        if (half > at.thickness / 2 / steep - NEAR)
            return no("Screws " + text(*used.screw) + " long are too long for a part " + text(at.thickness) + " thick.");
        if (mouth * flat > at.along - THIN_BESIDE)
            return no("The part that is joined on is too short for pocket holes.");
        const double side = pocket_side();
        const auto axis = add(add({}, at.n, flat), at.v, side * steep), over = cross(axis, at.u);
        std::size_t number = 0;
        for (const double u : *along) {
            const auto end = at.at(u, 0, at.apart);
            const auto piece = [&](const std::string &part, double from, double to, double wide) {
                return Piece{.part = part, .first = false, .from = add(end, axis, from), .to = add(end, axis, to), .u = at.u, .v = over,
                             .wide = wide, .high = wide, .round = true};
            };
            const auto name = std::to_string(++number);
            made_.pieces.push_back(piece("pocket" + name, half, mouth + DRILL, DRILL));
            made_.pieces.push_back(piece("pilot" + name, -PILOT, half, PILOT));
            made_.screws.push_back(piece("screw" + name, -half, half, SHANK));
            made_.screws.push_back(piece("head" + name, half, half + HEAD_HIGH, HEAD));
        }
        made_.fasteners = along->size();
        return std::nullopt;
    }
};

} // namespace

std::string_view name_of(Kind kind) { return word(kind).name; }

std::optional<Kind> kind_named(std::string_view name) {
    const auto found = std::ranges::find_if(WORDS, [&](const Word &one) { return one.name == name; });
    return found == WORDS.end() ? std::nullopt : std::optional(found->kind);
}

std::string called(Kind kind) { return word(kind).called; }

std::string_view longer_by(Kind kind) { return word(kind).longer; }

Vec3 Contact::at(double du, double dv, double dn) const { return add(add(add(centre, u, du), v, dv), n, dn); }

double screw_for(double thickness) {
    // By the thickness of the board with the pockets: the chart in the manuals of Kreg's jigs 310, 520PRO and 720.
    const double in = thickness / INCH;
    if (in < 0.69)
        return INCH;
    if (in < 0.94)
        return INCH * 1.25;
    if (in < 1.44)
        return INCH * 1.5;
    return INCH * 2.5;
}

Result<Contact> contact(const Shape &first, const Shape &second, core::Units units, double reach) {
    const auto text = [&](double length) { return stock::length_text(length, units); };
    const auto ones = flats(first), others = flats(second);
    const auto box = kernel::bounding_box(second), around = kernel::bounding_box(first);
    if (!ones || !others)
        return ones ? others.failure() : ones.failure();
    if (!box || !around)
        return box ? around.failure() : box.failure();
    std::optional<Contact> best;
    double most = 0;
    bool broad = false, odd = false;
    for (const auto &face : *ones)
        for (const auto &end : *others) {
            const double apart = dot(add(end.centre, face.centre, -1), face.normal);
            if (dot(face.normal, end.normal) > -1 + 1e-9 || std::abs(apart) > reach + NEAR || face.corners.empty())
                continue;
            const auto shape = rectangle(end);
            // Where the faces overlap, by the boxes around them in the frame of the end.
            const auto u = shape ? shape->u : upward(unit(add(end.corners.empty() ? add(end.centre, {1, 0, 0}) : end.corners[0], end.centre, -1)));
            const auto v = cross(face.normal, u);
            const auto centre = shape ? shape->centre : end.centre;
            const auto [u0, u1] = extent(face.corners, centre, u);
            const auto [v0, v1] = extent(face.corners, centre, v);
            const auto [a0, a1] = extent(end.corners, centre, u);
            const auto [b0, b1] = extent(end.corners, centre, v);
            const double wide = std::min(u1, a1) - std::max(u0, a0), high = std::min(v1, b1) - std::max(v0, b0);
            if (wide < NEAR || high < NEAR)
                continue;
            if (!shape) {
                odd = true;
                continue;
            }
            const auto [n0, n1] = extent(box_corners(*box), centre, face.normal);
            if (n1 <= shape->thickness + 0.01) {
                broad = true;
                continue;
            }
            const auto middle = add(add({}, add(around->low, around->high), 0.5), centre, -1);
            const bool nearer = reach > MEETS && best && std::abs(std::abs(apart) - std::abs(best->apart)) > NEAR;
            if (best && (nearer ? std::abs(apart) > std::abs(best->apart) : wide * high < most + NEAR))
                continue;
            most = wide * high;
            best = Contact{.centre = add(centre, face.normal, -apart), .n = face.normal, .u = u, .v = v, .width = shape->width,
                           .thickness = shape->thickness, .apart = apart, .along = n1, .low_u = u0, .high_u = u1, .low_v = v0, .high_v = v1,
                           .inward = middle};
        }
    if (!best) {
        const auto gap = kernel::gap(first, second);
        if (gap && *gap > MEETS)
            return no("The parts don't meet: they are " + text(*gap) + " apart.");
        if (broad)
            return no("The part that goes in must meet the other one with an end or an edge, not with its broad face.");
        if (odd)
            return no("The end that goes in must be a plain rectangle.");
        return no("The parts don't meet face to face.");
    }
    const auto room = behind(first, *best, 0, 0, best->width, best->thickness);
    if (!room)
        return room.failure();
    best->room = *room;
    return *best;
}

double long_along(const Shape &part, const Vec3 &way) {
    const auto parts = kernel::anatomy(part);
    if (!parts || parts->corners.empty())
        return 0;
    std::vector<std::uint32_t> corners(parts->corners.size());
    for (std::size_t i = 0; i < corners.size(); ++i)
        corners[i] = static_cast<std::uint32_t>(i + 1);
    const auto places = kernel::looks(part, kernel::Part::corner, corners);
    if (!places)
        return 0;
    std::vector<Vec3> points;
    for (const auto &one : *places)
        points.push_back(one.centre);
    const auto [low, high] = extent(points, {}, way);
    return high - low;
}

int corner(const Contact &where) {
    if (std::abs(where.high_v - where.thickness / 2) <= MEETS + NEAR)
        return 1;
    return std::abs(where.low_v + where.thickness / 2) <= MEETS + NEAR ? -1 : 0;
}

Result<Named> solid_of(const Piece &piece, const std::string &id) {
    const auto way = add(piece.to, piece.from, -1);
    kernel::Outline outline;
    if (piece.round) {
        outline.emplace_back(kernel::Circle{{0, 0}, piece.wide / 2});
    } else {
        const double u = piece.wide / 2, v = piece.high / 2;
        const std::array<Point2, 4> corners{{{-u, -v}, {u, -v}, {u, v}, {-u, v}}};
        for (std::size_t i = 0; i < 4; ++i)
            outline.emplace_back(kernel::Line{corners[i], corners[(i + 1) % 4]});
    }
    const auto made = kernel::extrude_traced({outline, {}, kernel::Plane{piece.from, piece.u, unit(way)}}, unit(way), size(way));
    if (!made)
        return made.failure();
    constexpr std::array<const char *, 4> SIDES{"cheek1", "edge1", "cheek2", "edge2"};
    naming::FaceNames names(made->faces.size());
    for (std::size_t i = 0; i < made->faces.size(); ++i)
        for (const auto &one : made->faces[i]) {
            const char *role = one.what == kernel::From::What::start ? "bottom" : one.what == kernel::From::What::end ? "end" : nullptr;
            if (one.what == kernel::From::What::piece && one.operand == 0 && one.number < SIDES.size())
                role = piece.round ? "side" : SIDES[one.number];
            if (role)
                names[i].push_back(naming::made_from(id, piece.part, role));
        }
    return Named{made->shape, std::move(names)};
}

Result<Layout> layout(const Shape &first, const Shape &second, const Settings &settings) {
    const auto where = contact(first, second, settings.units);
    if (!where)
        return where.failure();
    return Maker(first, *where, settings).all();
}

Settings starting(const Contact &where, Settings settings) {
    const auto fits = [&](double wanted, double leaves) {
        const double most = std::floor((where.room - leaves) / (INCH / 16) + 1e-3) * (INCH / 16);
        return most >= INCH / 16 ? std::min(wanted, most) : wanted;
    };
    if (settings.kind == Kind::dado && !settings.depth)
        settings.depth = fits(INCH / 4, THIN);
    if (settings.kind == Kind::tenon && !settings.length)
        settings.length = fits(INCH, THIN_BESIDE);
    if (settings.kind == Kind::dowel && !settings.depth)
        settings.depth = fits(INCH, THIN_BESIDE);
    return settings;
}

} // namespace features::joint
