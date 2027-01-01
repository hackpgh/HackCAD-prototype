#include "core/electronics/kicad_read.h"

#include "core/artwork/outlines.h"
#include "core/electronics/board.h"
#include "core/electronics/flat.h"
#include "core/electronics/kicad_outline.h"
#include "core/electronics/loops.h"
#include "core/electronics/sexpr.h"
#include "core/eval/key.h"
#include "core/library/part.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using kernel::Point2;
using sexpr::Node;

/** No number of a place or size in a file is larger, in mm. */
constexpr double LARGEST = 10000;
/** The most bytes of a name that are kept. */
constexpr std::size_t LONGEST_TEXT = 200;
/** The most corners of the block of a part, and points for each of its round pieces. */
constexpr std::size_t MOST_BLOCK_CORNERS = 64;
constexpr int BLOCK_CURVE = 8;
/** From this number on a net is known by its name alone. */
constexpr std::int64_t NETS_BY_NAME = 20251028;
constexpr std::string_view EDGE = "Edge.Cuts";

/** The number in the files of the last release of each version; what is saved by a version in the making belongs to the next one. */
struct Release {
    std::int64_t last;
    int major;
};
constexpr std::array<Release, 5> RELEASES{{{20211014, 6}, {20221018, 7}, {20240108, 8}, {20241229, 9}, {20260206, 10}}};

/** What may stand in a board file; the rest is named as not known. */
constexpr std::array<std::string_view, 24> KNOWN = {"version", "generator", "generator_version", "general", "paper", "title_block", "layers", "setup",
                                                    "property", "variants", "net", "net_class", "footprint", "module", "segment", "via", "arc", "zone",
                                                    "group", "image", "embedded_fonts", "embedded_files", "generated", "target"};

/** A problem that stops the reading: its line and what is wrong. */
struct Broken {
    std::string reason;
};
[[noreturn]] void broken(const Node &at, const std::string &what) { throw Broken{"Line " + std::to_string(at.line()) + ": " + what}; }

/** A text that may be shown: not too long, and cut between two letters. */
std::string shortened(std::string text) {
    if (text.size() > LONGEST_TEXT) {
        std::size_t end = LONGEST_TEXT;
        while (end > 0 && (static_cast<unsigned char>(text[end]) & 0xC0) == 0x80)
            --end;
        text.resize(end);
    }
    return text;
}

double number_in(const Node &list, std::size_t place, double most = LARGEST) {
    const auto number = list.number(place);
    if (!number)
        broken(list, "a number is missing in \"" + shortened(std::string(list.text())) + "\".");
    if (std::abs(*number) > most)
        broken(list, "the number in \"" + shortened(std::string(list.text())) + "\" is too large.");
    return *number;
}

/** A point of a list that holds x and y, with y up. */
Point2 point_of(const Node &list) { return {number_in(list, 0), -number_in(list, 1)}; }

Point2 point_named(const Node &in, std::string_view name) {
    const auto list = in.find(name);
    if (!list)
        broken(in, "\"" + std::string(name) + "\" is missing in \"" + shortened(std::string(in.text())) + "\".");
    return point_of(*list);
}

double size_named(const Node &in, std::string_view name) {
    const auto list = in.find(name);
    return list ? number_in(*list, 0) : 0;
}

/** The identifier of an item; older files have another word for it. */
std::string key_of(const Node &item) {
    for (const auto *name : {"uuid", "tstamp"})
        if (const auto found = item.find(name))
            return shortened(found->word());
    return {};
}

std::string layer_of(const Node &item) {
    const auto found = item.find("layer");
    return found ? found->word() : std::string();
}

/** Whether an item has a switch on, as `locked`, `(hide yes)` or `(hide)`. */
bool has_on(const Node &item, std::string_view name) {
    if (const auto found = item.find(name))
        return found->word() != "no";
    return std::ranges::any_of(item.rest(), [&](const Node &one) { return !one.is_list() && one.text() == name; });
}

/** The pieces of a drawn line, rectangle, circle, arc, area or free curve; nothing when it is none of these. */
std::optional<std::vector<kernel::Curve>> curves_of(const Node &item) {
    const auto kind = item.text().substr(std::min<std::size_t>(3, item.text().size()));
    std::vector<kernel::Curve> curves;
    const auto corners = [&](const std::vector<Point2> &points) {
        for (std::size_t i = 0; i < points.size(); ++i)
            curves.emplace_back(kernel::Line{points[i], points[(i + 1) % points.size()]});
    };
    const auto arc = [&](const Node &from) {
        const kernel::Arc made{point_named(from, "start"), point_named(from, "mid"), point_named(from, "end")};
        if (artwork::turn_of(made))
            curves.emplace_back(made);
        else
            curves.emplace_back(kernel::Line{made.from, made.to});
    };
    if (kind == "line") {
        curves.emplace_back(kernel::Line{point_named(item, "start"), point_named(item, "end")});
    } else if (kind == "rect") {
        const auto a = point_named(item, "start"), b = point_named(item, "end");
        const Point2 low{std::min(a.x, b.x), std::min(a.y, b.y)}, high{std::max(a.x, b.x), std::max(a.y, b.y)};
        const double radius = std::min({size_named(item, "radius"), (high.x - low.x) / 2, (high.y - low.y) / 2});
        if (radius > 0.01) {
            auto made = rectangle(high.x - low.x, high.y - low.y, radius);
            if (!std::holds_alternative<BoardShape>(made))
                broken(item, "the rectangle has a size that cannot be.");
            const artwork::Move move{.e = (low.x + high.x) / 2, .f = (low.y + high.y) / 2};
            return artwork::moved(std::get<BoardShape>(made).outer.line, move);
        }
        corners({low, {high.x, low.y}, high, {low.x, high.y}});
    } else if (kind == "circle") {
        const auto centre = point_named(item, "center"), end = point_named(item, "end");
        const double radius = std::hypot(end.x - centre.x, end.y - centre.y);
        if (radius > 0)
            curves.emplace_back(kernel::Circle{centre, radius});
    } else if (kind == "arc") {
        if (!item.find("mid"))
            return std::nullopt;
        arc(item);
    } else if (kind == "poly") {
        const auto points = item.find("pts");
        std::vector<Point2> path;
        for (const auto &one : points ? points->rest() : std::vector<Node>{}) {
            if (one.text() == "arc") {
                arc(one);
                const auto from = point_named(one, "start");
                if (!path.empty())
                    curves.emplace_back(kernel::Line{path.back(), from});
                path.push_back(point_named(one, "end"));
            } else {
                const auto at = point_of(one);
                if (!path.empty())
                    curves.emplace_back(kernel::Line{path.back(), at});
                path.push_back(at);
            }
        }
        if (path.size() < 2)
            return std::nullopt;
        if (const auto first = artwork::start_of(curves.front()); first.x != path.back().x || first.y != path.back().y)
            curves.emplace_back(kernel::Line{path.back(), first});
    } else if (kind == "curve" || item.text() == "bezier") {
        const auto points = item.find("pts");
        const auto all = points ? points->rest() : std::vector<Node>{};
        if (all.size() != 4)
            return std::nullopt;
        kernel::Bezier free;
        for (std::size_t i = 0; i < all.size(); ++i)
            free.poles.at(i) = point_of(all[i]);
        curves.emplace_back(std::move(free));
    } else {
        return std::nullopt;
    }
    return curves;
}

/** The corners of the largest closed line; its box when it is not closed, has too many corners or crosses itself. */
std::vector<Point2> block_outline(const std::vector<LoosePiece> &pieces, const artwork::Box &box) {
    const auto chains = chains_of(pieces);
    const Chain *largest = nullptr;
    for (const auto &chain : chains.closed)
        if (!largest || std::abs(artwork::area_of(chain.line)) > std::abs(artwork::area_of(largest->line)))
            largest = &chain;
    if (largest && largest->line.size() <= MOST_BLOCK_CORNERS) {
        const auto ring = artwork::points_of(largest->line, largest->line.size() == 1 ? 4 * BLOCK_CURVE : BLOCK_CURVE);
        const auto crossings = crossings_of({ring});
        if (ring.size() >= 3 && crossings && crossings->empty() && std::abs(artwork::area_of(largest->line)) > 0.01)
            return ring;
    }
    return {box.low, {box.high.x, box.low.y}, box.high, {box.low.x, box.high.y}};
}

/** Reads one file; the parts of it throw Broken. */
class Reader {
  public:
    Reader(const FindModel &find, const kernel::Watch &watch) : watch_(watch), models_(find, watch) {}

    BoardRead read(const Node &board, std::int64_t format);

  private:
    /** Where a footprint lies in the file, with y up. */
    struct Frame {
        Point2 at;
        double rotation = 0;
        bool top = true;
        /** A point of it, with y up, in the frame of the part here. */
        [[nodiscard]] Point2 local(Point2 point) const { return top ? point : Point2{point.x, -point.y}; }
        /** Where a point in the frame of the part lies in the file, with y up. */
        [[nodiscard]] Point2 on_board(Point2 point) const { return artwork::turned(rotation, at).of(local(point)); }
    };

    void layers(const Node &board);
    void edge(const Node &item, const artwork::Move &move);
    void drawing(const Node &item);
    void footprint(const Node &item);
    void pad(const Node &item, const Frame &frame, LinkedPart &part, bool &has_copper);
    void track(const Node &item);
    void via(const Node &item);
    std::string net_of_item(const Node &item) const;
    std::string key_once(const Node &item);
    void leave(std::string kind, std::string name, std::optional<Point2> at, int line) { left_out_.push_back({std::move(kind), std::move(name), at, line}); }
    void count(const std::string &kind, const Node &item) {
        auto &one = counted_.try_emplace(kind, LeftOut{kind, "", std::nullopt, item.line(), 0}).first->second;
        ++one.count;
    }
    void finish();

    kernel::Watch watch_;
    LinkedModels models_;
    Linked link_;
    bool by_number_ = false;
    std::map<std::string, std::string> nets_; ///< Their names by their numbers.
    std::set<std::string> layers_;            ///< By their names in the file.
    std::vector<LoosePiece> edges_;
    std::vector<LeftOut> left_out_;
    std::map<std::string, LeftOut> counted_;
    std::set<std::string> keys_, names_;
    std::size_t tracks_ = 0; ///< All of them, also those past the limit.
};

/** Two items with one identifier cannot be told apart, so the second has none. */
std::string Reader::key_once(const Node &item) {
    auto key = key_of(item);
    return key.empty() || keys_.insert(key).second ? key : std::string();
}

std::string Reader::net_of_item(const Node &item) const {
    const auto net = item.find("net");
    if (!net)
        return {};
    if (net->at(1))
        return shortened(net->word(1));
    auto word = net->word();
    if (by_number_) {
        const auto found = nets_.find(word);
        return found == nets_.end() ? std::string() : found->second;
    }
    return shortened(std::move(word));
}

void Reader::layers(const Node &board) {
    const auto list = board.find("layers");
    link_.copper = 0;
    for (const auto &one : list ? list->rest() : std::vector<Node>{}) {
        const auto name = one.word();
        layers_.insert(name);
        if (name.ends_with(".Cu"))
            ++link_.copper;
    }
    if (link_.copper == 0) {
        link_.copper = 2;
        leave("layers_assumed", "", std::nullopt, 0);
    }
}

void Reader::edge(const Node &item, const artwork::Move &move) {
    auto curves = curves_of(item);
    if (!curves) {
        std::optional<Point2> at;
        if (const auto place = item.find("at"))
            at = move.of(point_of(*place));
        else if (const auto start = item.find("start"))
            at = move.of(point_of(*start));
        leave("edge_item", shortened(std::string(item.text())), at, item.line());
        return;
    }
    const auto key = key_once(item);
    kernel::Outline moved;
    for (const auto &curve : *curves)
        artwork::add_moved(moved, curve, move);
    for (std::size_t i = 0; i < moved.size(); ++i)
        edges_.push_back({moved[i], key.empty() || moved.size() == 1 ? key : key + "/" + std::to_string(i + 1), item.line()});
    if (edges_.size() > MOST_ON_BOARD)
        broken(item, "the outline has more than " + std::to_string(MOST_ON_BOARD) + " pieces.");
}

/** Something drawn on the board itself. */
void Reader::drawing(const Node &item) {
    const auto layer = layer_of(item);
    if (layer == EDGE)
        edge(item, {});
    else if (!layer.empty() && !layers_.empty() && !layers_.contains(layer))
        leave("layer_unknown", shortened(layer), std::nullopt, item.line());
    else
        count(layer.ends_with(".Cu") ? "copper_drawing" : "drawing", item);
}

void Reader::pad(const Node &item, const Frame &frame, LinkedPart &part, bool &has_copper) {
    const auto type = item.word(1), shape = item.word(2);
    const auto place = item.find("at"), size = item.find("size");
    if (!place || !size)
        broken(item, "a pad has no place or no size.");
    const Point2 at = point_of(*place);
    const double turn = (place->number(2) ? number_in(*place, 2, 1e6) : 0) - frame.rotation;
    LinkedPad made;
    made.key = key_once(item);
    made.number = shortened(item.word(0));
    made.net = net_of_item(item);
    made.at = frame.local(at);
    made.width = number_in(*size, 0);
    made.height = number_in(*size, size->at(1) ? 1 : 0);
    made.hole_at = made.at;
    made.turn = std::remainder(frame.top ? turn : -turn, 360);
    if (const auto drill = item.find("drill")) {
        const bool is_oval = drill->word() == "oval";
        const std::size_t first = is_oval ? 1 : 0;
        if (drill->number(first)) {
            made.hole_width = number_in(*drill, first);
            made.hole_height = is_oval && drill->number(first + 1) ? number_in(*drill, first + 1) : made.hole_width;
        }
        if (const auto offset = drill->find("offset")) { // the hole stays, the copper moves
            const auto by = artwork::turned(turn).of(point_of(*offset));
            made.at = frame.local({at.x + by.x, at.y + by.y});
        }
    }
    if (made.hole_width < 0 || made.hole_height < 0 || (made.hole_width > 0) != (made.hole_height > 0) || made.width < 0 || made.height < 0)
        broken(item, "a pad has a size that cannot be.");
    if (type == "np_thru_hole") {
        if (made.hole_width <= 0)
            return;
        if (std::abs(made.hole_width - made.hole_height) < 1e-6) {
            part.holes.push_back({"", made.key, {made.hole_at, made.hole_width}});
            return;
        }
        // A slot without copper is kept as a pad that is no larger than its hole.
        made.number.clear();
        made.width = made.hole_width;
        made.height = made.hole_height;
        made.shape = "oval";
        made.at = made.hole_at;
        part.pads.push_back(std::move(made));
        return;
    }
    const auto on = item.find("layers");
    const auto names = on ? on->rest() : std::vector<Node>{};
    if (made.hole_width <= 0 && std::ranges::none_of(names, [](const Node &one) { return one.text().ends_with(".Cu"); })) {
        count("pad_without_copper", item); // an opening in the mask or for paste
        return;
    }
    if (made.width <= 0 || made.height <= 0)
        broken(item, "a pad has a size that cannot be.");
    has_copper = true;
    made.shape = shape == "circle" ? "round" : shape == "oval" ? "oval" : "rect";
    if (shape == "circle")
        made.height = made.width;
    if (shape == "custom" || shape == "trapezoid")
        count("pad_simpler", item);
    part.pads.push_back(std::move(made));
}

/** The height of the part of the library that has the name of a footprint (C3). */
std::optional<double> library_height(const std::string &footprint) {
    const auto colon = footprint.rfind(':');
    const auto name = colon == std::string::npos ? footprint : footprint.substr(colon + 1);
    for (const auto &part : library::builtin_library().parts)
        if (part.electronic && part.electronic->height && (part.id == name || part.name == name))
            return part.electronic->height;
    return std::nullopt;
}

void Reader::footprint(const Node &item) {
    const auto place = item.find("at");
    if (!place)
        broken(item, "a footprint has no place.");
    Frame frame{.at = point_of(*place), .rotation = place->number(2) ? number_in(*place, 2, 1e6) : 0, .top = layer_of(item) != "B.Cu"};
    LinkedPart part;
    part.key = key_once(item);
    part.footprint = shortened(item.word());
    part.at = frame.at;
    part.top = frame.top;
    part.rotation = std::fmod(std::fmod(frame.rotation + (frame.top ? 0 : 180), 360) + 360, 360);

    const auto move = artwork::turned(frame.rotation, frame.at);
    std::vector<ModelWish> wishes;
    std::array<std::vector<LoosePiece>, 2> courtyards; // that of its own side first
    artwork::Box body, pads;
    bool has_copper = false;
    for (const auto &one : item.rest()) {
        if (!one.is_list())
            continue;
        const auto word = one.text();
        if (word == "property" && one.word(0) == "Reference")
            part.name = shortened(one.word(1));
        else if (word == "property" && one.word(0) == "Value")
            part.value = shortened(one.word(1));
        else if (word == "fp_text" && one.word(0) == "reference")
            part.name = shortened(one.word(1));
        else if (word == "fp_text" && one.word(0) == "value")
            part.value = shortened(one.word(1));
        else if (word == "pad")
            pad(one, frame, part, has_copper);
        else if (word == "zone")
            count("zone", one);
        else if (word == "model") {
            if (has_on(one, "hide"))
                continue;
            ModelWish wish;
            wish.path = one.word();
            wish.line = one.line();
            const auto three = [&](const char *name, kernel::Vec3 otherwise) {
                const auto list = one.find(name);
                const auto xyz = list ? list->find("xyz") : std::nullopt;
                return xyz ? kernel::Vec3{number_in(*xyz, 0), number_in(*xyz, 1), number_in(*xyz, 2)} : otherwise;
            };
            wish.offset = three("offset", {});
            if (!one.find("offset") && one.find("at")) { // older files have inches here
                const auto inches = three("at", {});
                wish.offset = {inches.x * 25.4, inches.y * 25.4, inches.z * 25.4};
            }
            wish.scale = three("scale", {1, 1, 1});
            wish.turn = three("rotate", {});
            wishes.push_back(std::move(wish));
        } else if (word.starts_with("fp_")) {
            const auto layer = layer_of(one);
            if (layer == EDGE) {
                edge(one, move);
                continue;
            }
            const bool is_courtyard = layer.ends_with(".CrtYd") || layer.ends_with(".Courtyard");
            if (!is_courtyard && !layer.ends_with(".Fab"))
                continue;
            auto curves = curves_of(one);
            if (!curves)
                continue;
            for (auto &curve : *curves) {
                body.add(artwork::box_of(curve));
                if (is_courtyard)
                    courtyards[layer.starts_with(frame.top ? "F." : "B.") ? 0 : 1].push_back({std::move(curve), "", one.line()});
            }
        }
    }

    // A footprint that is only a hole holds the board; it is no part.
    const auto colon = part.footprint.find(':');
    const auto shelf = part.footprint.substr(0, colon), kind = colon == std::string::npos ? part.footprint : part.footprint.substr(colon + 1);
    const bool has_slot = std::ranges::any_of(part.pads, [](const LinkedPad &one) { return one.hole_width > 0 && one.number.empty(); });
    const bool only_holes = !has_copper && (!part.holes.empty() || has_slot);
    std::set<std::string_view> numbers;
    for (const auto &one : part.pads)
        if (!one.number.empty())
            numbers.insert(one.number);
    if (shelf.starts_with("MountingHole") || kind.starts_with("MountingHole") || (is_numbered(part.name, 'H') && numbers.size() <= 1) || (only_holes && wishes.empty())) {
        std::size_t found = 0;
        const auto add = [&](const std::string &key, Point2 local, double width, double height, double turn) {
            const auto middle = frame.on_board(local);
            const double slot = std::abs(width - height) / 2;
            LinkedHole hole{"", found == 0 ? part.key : key, part.name, middle, middle, std::min(width, height)};
            if (slot > 1e-6) {
                const double way = (turn + (width > height ? 0 : 90)) * std::numbers::pi / 180;
                const Point2 a{local.x - std::cos(way) * slot, local.y - std::sin(way) * slot}, b{local.x + std::cos(way) * slot, local.y + std::sin(way) * slot};
                hole.at = frame.on_board(a);
                hole.to = frame.on_board(b);
            }
            if (found > 0 || hole.name.find('*') != std::string::npos)
                hole.name.clear();
            link_.holes.push_back(std::move(hole));
            ++found;
        };
        // The largest first: the small ones round it join the two sides.
        std::ranges::stable_sort(part.pads, [](const LinkedPad &a, const LinkedPad &b) { return a.hole_width * a.hole_height > b.hole_width * b.hole_height; });
        for (const auto &hole : part.holes)
            add(hole.key, hole.bore.at, hole.bore.size, hole.bore.size, 0);
        for (const auto &one : part.pads)
            if (one.hole_width > 0 && (found == 0 || one.number.empty()))
                add(one.key, one.hole_at, one.hole_width, one.hole_height, one.turn);
        if (found > 0)
            return;
    }

    for (const auto &one : part.pads) {
        const double reach = std::hypot(one.width, one.height) / 2;
        const bool is_square = std::abs(std::remainder(one.turn, 90)) < 0.01;
        const bool is_turned = is_square && std::abs(std::remainder(one.turn, 180)) > 1;
        const double x = !is_square ? reach : (is_turned ? one.height : one.width) / 2, y = !is_square ? reach : (is_turned ? one.width : one.height) / 2;
        const auto q = frame.local(one.at);
        pads.add(Point2{q.x - x, q.y - y});
        pads.add(Point2{q.x + x, q.y + y});
    }
    for (const auto &hole : part.holes) {
        const auto q = frame.local(hole.bore.at);
        pads.add(Point2{q.x - hole.bore.size / 2, q.y - hole.bore.size / 2});
        pads.add(Point2{q.x + hole.bore.size / 2, q.y + hole.bore.size / 2});
    }
    const auto &courtyard = courtyards[0].empty() ? courtyards[1] : courtyards[0];
    if (courtyard.empty())
        body.add(pads);
    if (body.empty() || body.width() < 0.01 || body.height() < 0.01) {
        leave("part_without_outline", part.name.empty() ? part.footprint : part.name, frame.at, item.line());
        return;
    }
    part.outline = block_outline(courtyard, body);
    for (auto &corner : part.outline)
        corner = frame.local(corner);
    if (!part.top)
        std::ranges::reverse(part.outline);

    if (part.name.empty() || part.name.find('*') != std::string::npos)
        part.name = kind.empty() ? "Part" : kind;
    part.name = name_once(names_, part.name);
    part.connector = shelf.starts_with("Connector") || is_numbered(part.name, 'J');
    if (const auto known = models_.body_of(wishes, part.name, left_out_)) {
        part.shape = known->hash;
        part.height = known->height;
        part.estimated = false;
    } else if (const auto height = library_height(part.footprint)) {
        part.height = *height;
    }
    link_.parts.push_back(std::move(part));
    if (link_.parts.size() > MOST_LINKED_PARTS)
        broken(item, "the board has more than " + std::to_string(MOST_LINKED_PARTS) + " parts.");
}

void Reader::track(const Node &item) {
    const auto layer = layer_of(item);
    if (layer != "F.Cu" && layer != "B.Cu") {
        if (layers_.contains(layer) || layers_.empty())
            count("track_inside", item);
        else
            leave("layer_unknown", shortened(layer), std::nullopt, item.line());
        return;
    }
    LinkedTrack made{net_of_item(item), layer == "F.Cu", size_named(item, "width"), {}};
    if (made.width <= 0)
        broken(item, "a trace has no width.");
    const auto from = point_named(item, "start"), to = point_named(item, "end");
    const kernel::Arc arc{from, item.text() == "arc" ? point_named(item, "mid") : from, to};
    if (item.text() == "arc" && artwork::turn_of(arc)) {
        made.points = artwork::points_of({kernel::Curve{arc}}, BLOCK_CURVE);
        made.points.push_back(to);
    } else {
        made.points = {from, to};
    }
    if (std::hypot(from.x - to.x, from.y - to.y) < 1e-6 && made.points.size() == 2)
        return;
    if (++tracks_ <= MOST_ON_BOARD)
        link_.tracks.push_back(std::move(made));
}

void Reader::via(const Node &item) {
    const auto between = item.find("layers");
    const auto a = between ? between->word(0) : std::string("F.Cu"), b = between ? between->word(1) : std::string("B.Cu");
    const auto at = point_named(item, "at");
    if (!((a == "F.Cu" && b == "B.Cu") || (a == "B.Cu" && b == "F.Cu"))) {
        leave("via_inside", "", at, item.line());
        return;
    }
    LinkedVia made{net_of_item(item), at, size_named(item, "drill"), size_named(item, "size")};
    if (made.size <= 0)
        broken(item, "a via has no size.");
    if (made.drill <= 0) // as the board's own rule has it, which is in another file
        made.drill = made.size / 2;
    if (++tracks_ <= MOST_ON_BOARD)
        link_.vias.push_back(std::move(made));
}

/** Puts the outline together, and everything else round its middle. */
void Reader::finish() {
    auto outline = outline_of(edges_);
    if (const auto *refused = std::get_if<Refusal>(&outline))
        throw Broken{refused->reason};
    auto &found = std::get<OutlineFound>(outline);
    const auto box = artwork::box_of(found.outer.rim.line);
    const auto middle = box.middle();
    link_.origin = middle;
    link_.width = box.width();
    link_.height = box.height();
    link_.outer = std::move(found.outer);
    link_.cut_outs = std::move(found.cut_outs);
    link_.holes.insert(link_.holes.end(), found.holes.begin(), found.holes.end());
    if (link_.holes.size() > MOST_LINKED_HOLES)
        throw Broken{"The board has more than " + std::to_string(MOST_LINKED_HOLES) + " mounting holes."};
    if (tracks_ > MOST_ON_BOARD) { // a part of the traces would look like all of them
        link_.tracks.clear();
        link_.vias.clear();
        left_out_.push_back({"tracks_many", "", std::nullopt, 0, int(tracks_)});
    }
    left_out_.insert(left_out_.end(), found.left_out.begin(), found.left_out.end());
    for (const auto &[kind, one] : counted_)
        left_out_.push_back(one);
    // A large board can miss a model for each of its parts: those come last, so that the list still has room for the other things.
    std::ranges::stable_partition(left_out_, [](const LeftOut &one) { return !one.kind.starts_with("model_"); });
    link_.left_out = std::move(left_out_);
    move_by(link_, {-middle.x, -middle.y});
    name_uncut(link_);
    shorten(link_.left_out);
}

BoardRead Reader::read(const Node &board, std::int64_t format) {
    link_.format = "kicad_pcb";
    link_.major = kicad_of(format);
    by_number_ = format < NETS_BY_NAME;
    layers(board);
    const auto general = board.find("general");
    link_.thickness = general ? size_named(*general, "thickness") : 0;
    if (link_.thickness <= 0) {
        link_.thickness = BOARD_THICKNESS;
        leave("thickness_assumed", "", std::nullopt, 0);
    }
    const auto all = board.rest();
    for (const auto &item : all)
        if (item.text() == "net" && item.at(1))
            nets_.emplace(item.word(0), shortened(item.word(1)));
    std::size_t done = 0, pads = 0;
    for (const auto &item : all) {
        if (++done % 64 == 0 && watch_ && watch_(0.3 + 0.7 * double(done) / double(all.size())))
            throw Broken{""};
        if (!item.is_list())
            continue;
        const auto word = item.text();
        if (word == "footprint" || word == "module") {
            footprint(item);
            pads += link_.parts.empty() ? 0 : link_.parts.back().pads.size();
            if (pads > 10 * MOST_ON_BOARD)
                broken(item, "the board has too many pads.");
        } else if (word == "segment" || word == "arc") {
            track(item);
        } else if (word == "via") {
            via(item);
        } else if (word == "zone") {
            count("zone", item);
        } else if (word.starts_with("gr_") || word == "bezier" || word == "dimension") {
            drawing(item);
        } else if (word == "table" || word == "barcode" || word == "image") {
            count("drawing", item);
        } else if (std::ranges::find(KNOWN, word) == KNOWN.end()) {
            leave("item_unknown", shortened(std::string(word)), std::nullopt, item.line());
        }
    }
    finish();
    complete(link_);
    return {std::move(link_), std::move(models_.shapes)};
}

} // namespace

int kicad_of(std::int64_t format) {
    for (const auto &release : RELEASES)
        if (format <= release.last)
            return release.major;
    return 0;
}

std::variant<BoardRead, Refusal> read_kicad(const std::string &name, std::string text, const FindModel &find, const kernel::Watch &watch) {
    auto hash = eval::text_of(eval::sha256(text));
    const auto parsed = sexpr::parse(std::move(text));
    if (const auto *refused = std::get_if<Refusal>(&parsed))
        return *refused;
    const auto board = std::get<sexpr::Tree>(parsed).root();
    if (!board.is_list() || board.text() != "kicad_pcb")
        return Refusal{"Line " + std::to_string(board.line()) + ": This is not a board of KiCad; such a file begins with (kicad_pcb."};
    const auto version = board.find("version");
    const auto format = version ? version->number() : std::nullopt;
    if (!format || *format < 1 || *format > 99999999)
        return Refusal{"Line " + std::to_string(board.line()) + ": The number of the version is missing."};
    const int major = kicad_of(std::int64_t(*format));
    if (major != 0 && major < OLDEST_KICAD)
        return Refusal{"kicad_version_not_supported: This file was saved by KiCad " + std::to_string(major) + (major == RELEASES.front().major ? " or older" : "") + ". HackCAD reads KiCad " +
                       std::to_string(OLDEST_KICAD) + " and " + std::to_string(NEWEST_KICAD) + "."};
    if (major == 0)
        return Refusal{"kicad_version_not_supported: This file was saved by a version of KiCad newer than " + std::to_string(NEWEST_KICAD) + ". HackCAD reads KiCad " + std::to_string(OLDEST_KICAD) +
                       " and " + std::to_string(NEWEST_KICAD) + "."};
    if (watch && watch(0.3))
        return Refusal{""};
    try {
        auto read = Reader(find, watch).read(board, std::int64_t(*format));
        read.link.file = name;
        read.link.hash = std::move(hash);
        // What a project could not keep is refused now and not when it is opened.
        auto kept = linked_of(to_json(read.link));
        if (auto *refused = std::get_if<Refusal>(&kept))
            return std::move(*refused);
        return read;
    } catch (const Broken &problem) {
        return Refusal{problem.reason};
    }
}

} // namespace core::electronics
