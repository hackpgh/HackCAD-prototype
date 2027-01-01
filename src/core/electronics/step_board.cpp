#include "core/electronics/step_board.h"

#include "core/artwork/outlines.h"
#include "core/electronics/kicad_outline.h"
#include "core/electronics/linked_models.h"
#include "core/eval/key.h"
#include "core/kernel/cut_face.h"
#include "core/kernel/face.h"
#include "core/kernel/motion.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using kernel::Motion;
using kernel::Point2;
using kernel::Vec3;

/** A board is at least this many times as wide as it is thick. */
constexpr double FLAT = 5;
/** Straight pieces for one turn of an ellipse. */
constexpr int PER_ELLIPSE = 64;

struct Size {
    Vec3 low, high;
    [[nodiscard]] std::array<double, 3> sides() const { return {high.x - low.x, high.y - low.y, high.z - low.z}; }
};
std::optional<Size> size_of(const kernel::Shape &shape) {
    const auto box = kernel::bounding_box(shape);
    return box ? std::optional(Size{box->low, box->high}) : std::nullopt;
}

/** One body as the file places it. */
struct Body {
    kernel::Shape shape;
    Motion at;
    std::string name;
};

/** The body that is the board, and across which axis it is thin. */
struct Found {
    std::size_t body = 0, solid = 0;
    int thin = 2;
    double area = 0;
};

/** The pieces of an edge; `simpler` is set when it became short straight ones. */
kernel::Outline curves_of(const kernel::Shadow &shadow, bool &simpler) {
    using Form = kernel::Shadow::Form;
    const auto &n = shadow.numbers;
    kernel::Outline result;
    const auto path = [&](const std::vector<Point2> &points) {
        for (std::size_t i = 1; i < points.size(); ++i)
            result.emplace_back(kernel::Line{points[i - 1], points[i]});
    };
    switch (shadow.form) {
    case Form::point:
        break;
    case Form::line:
        result.emplace_back(kernel::Line{{n.at(0), n.at(1)}, {n.at(2), n.at(3)}});
        break;
    case Form::circle:
        result.emplace_back(kernel::Circle{{n.at(0), n.at(1)}, n.at(2)});
        break;
    case Form::arc: {
        const auto on = [&](double angle) { return Point2{n.at(0) + n.at(2) * std::cos(angle), n.at(1) + n.at(2) * std::sin(angle)}; };
        const double to = n.at(4) > n.at(3) ? n.at(4) : n.at(4) + 2 * std::numbers::pi;
        result.emplace_back(kernel::Arc{on(n.at(3)), on((n.at(3) + to) / 2), on(to)});
        break;
    }
    case Form::ellipse: {
        const double x = n.at(2) - n.at(0), y = n.at(3) - n.at(1), focus = std::hypot(x, y), b = n.at(4), a = std::hypot(focus, b);
        const double c = focus > 0 ? x / focus : 1, s = focus > 0 ? y / focus : 0;
        std::vector<Point2> points;
        for (int i = 0; i <= PER_ELLIPSE; ++i) {
            const double turn = 2 * std::numbers::pi * (i % PER_ELLIPSE) / PER_ELLIPSE, u = a * std::cos(turn), v = b * std::sin(turn);
            points.push_back({n.at(0) + u * c - v * s, n.at(1) + u * s + v * c});
        }
        path(points);
        simpler = true;
        break;
    }
    case Form::curve: {
        std::vector<Point2> points;
        for (std::size_t i = 0; i + 1 < n.size(); i += 2)
            points.push_back({n[i], n[i + 1]});
        path(points);
        simpler = true;
        break;
    }
    }
    return result;
}

/** The flat face on top of the board, the largest when there are several; 0 for none. */
std::uint32_t top_face(const kernel::Shape &board, double top) {
    std::uint32_t best = 0;
    double most = 0;
    for (std::uint32_t face = 1; face <= kernel::face_count(board); ++face) {
        const auto flat = kernel::flat_face(board, face);
        if (flat && flat->plane.normal.z > 1 - 1e-6 && std::abs(flat->plane.origin.z - top) < 1e-3 && flat->width * flat->height > most) {
            most = flat->width * flat->height;
            best = face;
        }
    }
    return best;
}

class Reader {
  public:
    explicit Reader(const kernel::Watch &watch) : watch_(watch), models_({}, watch) {}
    std::variant<BoardRead, Refusal> read(const std::string &bytes);

  private:
    std::optional<Refusal> outline(const kernel::Shape &board);
    void part(const kernel::Shape &shape, const Motion &at, const std::string &name);
    bool stopped(double done) const { return watch_ && watch_(done); }

    kernel::Watch watch_;
    LinkedModels models_;
    Linked link_;
    double low_ = 0, high_ = 0; ///< The two sides of the board.
    Point2 middle_;
    std::set<std::string> names_;
};

/** The largest flat solid of all bodies. */
std::optional<Found> board_in(const std::vector<Body> &bodies) {
    std::optional<Found> best;
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        const auto solids = kernel::solids(bodies[i].shape);
        for (std::size_t k = 0; k < solids.size(); ++k) {
            const auto moved = kernel::placed(solids[k], bodies[i].at);
            const auto size = moved ? size_of(moved->shape) : std::nullopt;
            if (!size)
                continue;
            const auto sides = size->sides();
            const int thin = int(std::ranges::min_element(sides) - sides.begin());
            const double a = sides.at(std::size_t(thin + 1) % 3), b = sides.at(std::size_t(thin + 2) % 3);
            if (sides.at(std::size_t(thin)) > 0 && std::min(a, b) >= FLAT * sides.at(std::size_t(thin)) && (!best || a * b > best->area * (1 + 1e-9)))
                best = Found{i, k, thin, a * b};
        }
    }
    return best;
}

std::optional<Refusal> Reader::outline(const kernel::Shape &board) {
    const auto size = size_of(board);
    const auto face = size ? top_face(board, size->high.z) : 0;
    const auto edges = face > 0 ? kernel::face_edges(board, face, {.origin = {0, 0, size->high.z}, .x_axis = {1, 0, 0}, .normal = {0, 0, 1}})
                                : kernel::Result<std::vector<kernel::FaceEdge>>(kernel::Failure{kernel::Error::bad_input, ""});
    if (!edges)
        return Refusal{"The board in this STEP file has no flat side that can be read."};
    low_ = size->low.z;
    high_ = size->high.z;
    link_.thickness = high_ - low_;
    std::vector<LoosePiece> pieces, blind;
    bool simpler = false;
    for (const auto &edge : *edges)
        for (auto &curve : curves_of(edge.shadow, simpler))
            (edge.engraved ? blind : pieces).push_back({std::move(curve), "", 0});
    auto made = outline_of(pieces);
    if (std::holds_alternative<Refusal>(made))
        return Refusal{"The board in this STEP file has an outline that cannot be read."};
    auto &found = std::get<OutlineFound>(made);
    const auto box = artwork::box_of(found.outer.rim.line);
    middle_ = box.middle();
    link_.origin = middle_;
    link_.width = box.width();
    link_.height = box.height();
    link_.outer = std::move(found.outer);
    link_.cut_outs = std::move(found.cut_outs);
    link_.holes = std::move(found.holes);
    if (link_.holes.size() > MOST_LINKED_HOLES)
        return Refusal{"The board in this STEP file has more than " + std::to_string(MOST_LINKED_HOLES) + " holes."};
    link_.left_out = std::move(found.left_out);
    for (const auto &chain : chains_of(blind).closed)
        link_.left_out.push_back({"step_hole_blind", "", artwork::box_of(chain.line).middle()});
    move_by(link_, {-middle_.x, -middle_.y});
    if (simpler)
        link_.left_out.push_back({"step_outline_simpler", "", std::nullopt});
    if (std::abs(box.width() - size->sides()[0]) > 0.05 || std::abs(box.height() - size->sides()[1]) > 0.05)
        link_.left_out.push_back({"step_edges_sloped", "", std::nullopt});
    return std::nullopt;
}

/** Equal parts at several places get the same shape: how each is turned on the board goes into its rotation. */
void Reader::part(const kernel::Shape &shape, const Motion &at, const std::string &name) {
    LinkedPart made;
    made.name = name_once(names_, name.empty() ? std::string("Part") : name);
    const auto lost = [&] { link_.left_out.push_back({"step_body_open", made.name, std::nullopt}); };
    const auto whole = kernel::placed(shape, at);
    const auto there = whole ? size_of(whole->shape) : std::nullopt;
    if (!there)
        return lost();
    made.top = there->low.z + there->high.z >= low_ + high_;
    const bool lies = std::hypot(at.turn[0], at.turn[3]) > 0.5;
    const double turn = std::atan2(lies ? at.turn[3] : at.turn[4], lies ? at.turn[0] : at.turn[1]) * 180 / std::numbers::pi;
    made.rotation = std::fmod(std::round(turn * 1e6) / 1e6 + 360, 360);
    const Motion flip = made.top ? Motion{} : kernel::turned({{0, 0, 0}, {0, 1, 0}}, 180);
    Motion own = kernel::then(kernel::then({at.turn, {}}, kernel::turned({{0, 0, 0}, {0, 0, 1}}, -made.rotation)), flip);
    for (auto &number : own.turn) // the same for equal parts
        number = std::abs(number - std::round(number)) < 1e-9 ? std::round(number) + 0.0 : number; // no negative zero
    const double up = made.top ? at.shift.z - high_ : low_ - at.shift.z;
    own.shift = {0, 0, std::round(up * 1e4) / 1e4 + 0.0};
    const auto stands = kernel::placed(shape, own);
    const auto size = stands ? size_of(stands->shape) : std::nullopt;
    if (!size)
        return lost();
    const Vec3 middle{(size->low.x + size->high.x) / 2, (size->low.y + size->high.y) / 2, 0};
    const auto centred = kernel::placed(stands->shape, kernel::shifted({-middle.x, -middle.y, 0}));
    const auto kept = centred ? models_.keep(centred->shape) : std::nullopt;
    if (!kept)
        return lost();
    const auto place = kernel::applied(kernel::then(flip, kernel::turned({{0, 0, 0}, {0, 0, 1}}, made.rotation)), middle);
    made.at = {at.shift.x + place.x - middle_.x, at.shift.y + place.y - middle_.y};
    const double x = std::max((size->high.x - size->low.x) / 2, 0.05), y = std::max((size->high.y - size->low.y) / 2, 0.05);
    made.outline = {{-x, -y}, {x, -y}, {x, y}, {-x, y}};
    made.shape = kept->hash;
    made.height = kept->height;
    made.estimated = false;
    made.connector = is_numbered(name, 'J') || name.starts_with("Connector");
    link_.parts.push_back(std::move(made));
}

std::variant<BoardRead, Refusal> Reader::read(const std::string &bytes) {
    const auto file = kernel::read_step(bytes, [&](double done) { return stopped(done * 0.5); });
    if (!file)
        return Refusal{file.failure().reason == kernel::STEP_STOPPED ? std::string() : file.failure().reason};
    std::vector<Body> bodies;
    for (const auto &place : file->places) {
        const auto &body = file->bodies.at(place.body);
        const auto &product = file->products.at(body.product);
        const auto name = place.name.empty() ? product : place.name;
        if (body.closed)
            bodies.push_back({body.shape, place.at, name.substr(0, 200)});
        else
            link_.left_out.push_back({"step_body_open", name.substr(0, 200), std::nullopt});
    }
    if (bodies.size() > MOST_LINKED_PARTS)
        return Refusal{"The board in this STEP file has more than " + std::to_string(MOST_LINKED_PARTS) + " parts."};
    auto open = std::move(link_.left_out);
    const auto found = board_in(bodies);
    if (!found)
        return Refusal{"No flat board was found in this STEP file."};
    // The board lies flat then, as KiCad writes it.
    const Motion level = found->thin == 2   ? Motion{}
                         : found->thin == 1 ? kernel::turned({{0, 0, 0}, {1, 0, 0}}, 90)
                                            : kernel::turned({{0, 0, 0}, {0, 1, 0}}, -90);
    for (auto &body : bodies)
        body.at = kernel::then(body.at, level);
    const auto pieces = kernel::solids(bodies[found->body].shape);
    const auto board = kernel::placed(pieces.at(found->solid), bodies[found->body].at);
    if (!board)
        return Refusal{"The board in this STEP file cannot be read."};
    if (auto refused = outline(board->shape))
        return std::move(*refused);
    link_.left_out.insert(link_.left_out.end(), open.begin(), open.end());
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        if (stopped(0.5 + 0.5 * double(i) / double(bodies.size())))
            return Refusal{""};
        if (i != found->body) {
            part(bodies[i].shape, bodies[i].at, bodies[i].name);
            continue;
        }
        for (std::size_t k = 0; k < pieces.size(); ++k)
            if (k != found->solid)
                part(pieces[k], bodies[i].at, "Part");
    }
    shorten(link_.left_out);
    link_.format = "step";
    link_.copper = 0;
    complete(link_);
    return BoardRead{std::move(link_), std::move(models_.shapes)};
}

} // namespace

std::variant<BoardRead, Refusal> read_step_board(const std::string &name, const std::string &bytes, const kernel::Watch &watch) {
    auto read = Reader(watch).read(bytes);
    if (auto *made = std::get_if<BoardRead>(&read)) {
        made->link.file = name;
        made->link.hash = eval::text_of(eval::sha256(bytes));
    }
    return read;
}

} // namespace core::electronics
