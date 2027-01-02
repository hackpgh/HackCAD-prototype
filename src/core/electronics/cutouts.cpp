#include "core/electronics/cutouts.h"

#include "core/electronics/modules.h"
#include "core/electronics/placed.h"
#include "core/electronics/settings.h"
#include "core/eval/model_steps.h"
#include "core/kernel/thread.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using kernel::Point2;
using kernel::Vec3;

constexpr double NEARLY = 1e-6;
constexpr double LEVEL = 0.05; ///< How much the outside of a level shell may differ around an opening.
constexpr double TURN = std::numbers::pi / 180;
constexpr std::array<const char *, 4> SHAPES = {"round", "cross", "stick", "window"};
constexpr std::array<const char *, 3> KINDS = {"controls", "ports", "displays"};
/** The sizes of a cap by their names in files. */
constexpr std::array<std::pair<const char *, std::optional<double> Cap::*>, 7> SIZES = {
    {{"size", &Cap::size}, {"arm", &Cap::arm}, {"height", &Cap::height}, {"neck", &Cap::neck}, {"thick", &Cap::thick}, {"pivot", &Cap::pivot}, {"tilt", &Cap::tilt}}};

Cap cap_from(const json::Value &value) {
    Cap cap;
    const auto *fields = value.as<json::Object>();
    if (!fields)
        return cap;
    cap.controls = names(*fields, "controls");
    const auto *shape = eval::model_steps::text_of(*fields, "shape");
    for (std::size_t i = 0; shape && i < SHAPES.size(); ++i)
        if (*shape == SHAPES[i])
            cap.shape = static_cast<CapShape>(i);
    for (const auto &[name, size] : SIZES)
        if (const double read = number(*fields, name, -1); read >= 0)
            cap.*size = read;
    return cap;
}
json::Object json_of(const Cap &cap) {
    json::Object all{{"controls", {json::Array(cap.controls.begin(), cap.controls.end())}}, {"shape", {std::string(name_of(cap.shape))}}};
    for (const auto &[name, size] : SIZES)
        if (cap.*size)
            all.emplace(name, json::Value{*(cap.*size)});
    return all;
}

/** What people typed as the value of a control on a board, in small letters. */
std::string value_of(const Model &model, const std::string &control) {
    const auto *part = model.netlist ? part_named(*model.netlist, control) : nullptr;
    auto text = part ? part->value : std::string{};
    std::ranges::transform(text, text.begin(), [](unsigned char letter) { return letter < 128 ? static_cast<char>(std::tolower(letter)) : static_cast<char>(letter); });
    return text;
}
/** What people call a control: its value, such as `Start`, or else its kind and its name on the board. */
std::string called(const Model &model, const CarrierBody &body) {
    const auto *part = model.netlist ? part_named(*model.netlist, body.id) : nullptr;
    if (part && !part->value.empty())
        return part->value;
    const auto kind = electronic_part(model, body.library);
    return kind ? kind->name + " " + body.id : body.name;
}
/** Puts the controls under one cap together. */
Capped together(const Model &model, const Carrier &carrier, Cap cap, const std::vector<const CarrierBody *> &under) {
    Capped one{.cap = std::move(cap), .id = under.front()->id, .top = under.front()->top, .face = under.front()->top ? carrier.thickness : 0};
    const auto pad = dpad_of(model, carrier);
    bool whole = under.size() == 4 && pad.size() == 4, known = true;
    for (const auto *control : under) {
        one.at.x += control->at.x / static_cast<double>(under.size());
        one.at.y += control->at.y / static_cast<double>(under.size());
        one.name += (one.name.empty() ? "" : ", ") + called(model, *control);
        whole = whole && has(pad, control->id);
        known = known && control->height;
        if (control->height)
            one.stands = std::max(one.stands.value_or(0), *control->height);
    }
    if (!known)
        one.stands.reset();
    one.turn = under.front()->rotation;
    if (!whole)
        return one;
    one.name = "D-pad";
    const auto place = [&](const std::string &id) { return (*std::ranges::find(under, id, [](const CarrierBody *body) { return body->id; }))->at; };
    const auto left = place(pad[2]), right = place(pad[3]);
    one.turn = std::atan2(right.y - left.y, right.x - left.x) / TURN;
    return one;
}

OpeningsFor kind_from(const std::string &name) {
    const auto found = std::ranges::find(KINDS, name);
    return found == KINDS.end() ? OpeningsFor::controls : static_cast<OpeningsFor>(found - KINDS.begin());
}

/** The window for a display: as large as its picture, and around the middle of it (R-ELEC-038 C2). */
Capped window_of(const Model &model, const Carrier &carrier, const CarrierBody &display) {
    const auto &picture = *display.picture;
    return {.cap = {.controls = {display.id}, .shape = CapShape::window, .size = picture.width, .arm = picture.height}, .id = display.id, .name = called(model, display), .at = picture.at,
            .turn = picture.turn, .top = display.top, .face = display.top ? carrier.thickness : 0, .stands = display.height};
}

std::optional<std::string> bad(const Cap &cap) {
    if (cap.arm && cap.size && cap.shape == CapShape::cross && *cap.arm >= *cap.size)
        return "The arms of a cross are less wide than the cross is long.";
    if (cap.size && *cap.size <= 0)
        return "A cap is wider than 0 mm.";
    if (cap.arm && *cap.arm <= 0)
        return "The arms of a cross are wider than 0 mm.";
    if (cap.tilt && *cap.tilt >= 90)
        return "A stick tilts by less than 90 degrees.";
    return std::nullopt;
}

/** The corners of a box around a point, turned. */
std::vector<Point2> box(Point2 at, double turn, double wide, double high) {
    const double c = std::cos(turn * TURN), s = std::sin(turn * TURN);
    std::vector<Point2> corners;
    for (const auto &[a, b] : {std::pair{1, 1}, {-1, 1}, {-1, -1}, {1, -1}}) {
        const double x = a * wide / 2, y = b * high / 2;
        corners.push_back({at.x + c * x - s * y, at.y + s * x + c * y});
    }
    return corners;
}

/** The points at the edge of an opening. */
std::vector<Point2> rim_of(const std::vector<Flat> &opening) {
    std::vector<Point2> points;
    for (const auto &flat : opening)
        if (flat.radius > 0)
            for (int i = 0; i < 8; ++i)
                points.push_back({flat.core[0].x + flat.radius * std::cos(i * 45 * TURN), flat.core[0].y + flat.radius * std::sin(i * 45 * TURN)});
        else
            points.insert(points.end(), flat.core.begin(), flat.core.end());
    return points;
}

/** The first stretch of material that a line meets beyond its start; it may begin before it. */
struct Stretch {
    double from = 0, to = 0;
};
kernel::Result<std::optional<Stretch>> first_wall(const kernel::Shape &shell, const Vec3 &from, const Vec3 &way, const Vec3 &aside) {
    for (const double by : {0.0, 0.0137}) { // a line along an edge meets it once too often or too little
        const auto met = kernel::crossings(shell, {from.x + aside.x * by, from.y + aside.y * by, from.z + aside.z * by}, way);
        if (!met)
            return met.failure();
        if (met->size() % 2)
            continue;
        for (std::size_t i = 0; i < met->size(); i += 2)
            if ((*met)[i + 1] > NEARLY)
                return std::optional(Stretch{(*met)[i], (*met)[i + 1]});
        return std::optional<Stretch>{};
    }
    return std::optional<Stretch>{};
}

kernel::Result<CapFound> look_at(const Cutouts &all, const Capped &control, const kernel::Shape &shell) {
    CapFound found;
    if (!control.on) {
        found.state = CapFound::State::off;
        return found;
    }
    if (!control.cap.sized()) {
        found.state = CapFound::State::size;
        return found;
    }
    const double up = control.top ? 1 : -1;
    const auto way = kernel::turned_by(all.at, {0, 0, up}), aside = kernel::turned_by(all.at, {0.8, 0.6, 0});
    const auto measure = [&](Point2 at) { return first_wall(shell, kernel::applied(all.at, {at.x, at.y, up * control.face}), way, aside); };
    const auto middle = measure(control.at);
    if (!middle)
        return middle.failure();
    if (!*middle) {
        found.state = CapFound::State::none;
        return found;
    }
    double least = (*middle)->to;
    found.inside = std::max(0.0, (*middle)->from);
    found.outside = (*middle)->to;
    for (const auto &at : rim_of(opening_of(control, all.clearance, all.chamfer))) {
        const auto met = measure(at);
        if (!met)
            return met.failure();
        if (!*met) {
            found.beside = true;
            continue;
        }
        found.inside = std::min(found.inside, std::max(0.0, (*met)->from));
        found.outside = std::max(found.outside, (*met)->to);
        least = std::min(least, (*met)->to);
    }
    found.curved = found.outside - least > LEVEL;
    found.inside += control.face;
    found.outside += control.face;
    if (control.stands && control.cap.height)
        found.above = *control.stands + *control.cap.height - found.outside;
    if (control.cap.shape == CapShape::stick && control.cap.tilts() && control.stands)
        found.touches = touching_angle(control, all.clearance, all.chamfer, found.inside, found.outside);
    return found;
}

kernel::Result<PortFound> look_at(const Cutouts &all, const Ported &ported, const kernel::Shape &shell) {
    const auto &port = ported.port;
    PortFound found;
    found.made.on = ported.on;
    found.made.notch = ported.notch;
    const double z = port.up.value_or(0);
    const auto way = kernel::turned_by(all.at, {port.out.x, port.out.y, 0}), slant = kernel::turned_by(all.at, {-port.out.y * 0.8, port.out.x * 0.8, 0.6});
    const auto measure = [&](double along, double high) {
        return first_wall(shell, kernel::applied(all.at, {port.at.x - port.out.y * along, port.at.y + port.out.x * along, z + high}), way, slant);
    };
    std::optional<Stretch> middle, rest;
    const auto span = [&](const std::vector<Point2> &points) -> std::optional<kernel::Failure> {
        for (const auto &[along, high] : points) {
            const auto met = measure(along, high);
            if (!met)
                return met.failure();
            if (!*met)
                continue;
            const auto one = **met;
            if (!rest || one.from < rest->from - PORT_REACH)
                rest = one;
            else if (one.from <= rest->from + PORT_REACH)
                rest = Stretch{std::min(one.from, rest->from), std::max(one.to, rest->to)};
        }
        return std::nullopt;
    };
    const auto first = measure(0, 0);
    if (!first)
        return first.failure();
    middle = rest = *first;
    const double w = port.width / 2 + PORT_ROOM, h = port.height / 2 + PORT_ROOM;
    if (auto failed = span({{w, h}, {-w, h}, {-w, -h}, {w, -h}}))
        return *failed;
    if (!rest)
        return found;
    found.made.facing.gap = middle ? middle->from : rest->from;
    found.outside = middle ? middle->to : rest->to;
    found.made.state = state_of(port, found.made.facing.gap);
    found.from = rest->from - 0.5;
    found.to = rest->to + 1;
    if (ported.notch) {
        if (auto failed = span({{NOTCH, 0}, {-NOTCH, 0}, {0, z < 0 ? -NOTCH : NOTCH}}))
            return *failed;
        found.notch_from = rest->from - 0.5;
        found.notch_to = rest->to + 1;
    }
    return found;
}

std::string mm(double length) { return stock::decimals(std::round(length * 100) / 100) + " mm"; }

} // namespace

const char *name_of(CapShape shape) { return SHAPES[static_cast<std::size_t>(shape)]; }

std::vector<const CarrierBody *> controls_of(const Model &model, const Carrier &carrier) {
    std::vector<const CarrierBody *> all;
    for (const auto &body : carrier.bodies) {
        const auto part = body.library.empty() ? nullptr : electronic_part(model, body.library);
        if (part && part->shelf == "controls")
            all.push_back(&body);
    }
    return all;
}

std::vector<const CarrierBody *> displays_of(const Carrier &carrier) {
    std::vector<const CarrierBody *> all;
    for (const auto &body : carrier.bodies)
        if (body.picture)
            all.push_back(&body);
    return all;
}

std::vector<std::string> dpad_of(const Model &model, const Carrier &carrier) {
    std::vector<std::string> four;
    for (const char *way : {"up", "down", "left", "right"}) {
        const CarrierBody *found = nullptr;
        for (const auto *control : controls_of(model, carrier))
            if (value_of(model, control->id) == way) {
                if (found)
                    return {}; // two of them: nobody knows which
                found = control;
            }
        if (!found)
            return {};
        four.push_back(found->id);
    }
    return four;
}

std::variant<Cutouts, Refusal> cutouts_of(const Model &model, const Feature &feature) {
    const auto text = [&](const char *name) {
        const auto *found = eval::model_steps::text_of(feature.params, name);
        return found ? *found : std::string{};
    };
    Cutouts all{.body = text("body"), .board = text("board"), .from = kind_from(text("from"))};
    auto read = carrier_of(model, all.board);
    if (auto *refusal = std::get_if<Refusal>(&read))
        return std::move(*refusal);
    const auto &carrier = std::get<Carrier>(read);
    all.name = carrier.name;
    all.at = carrier.at;
    all.clearance = number(feature.params, "clearance", all.from == OpeningsFor::displays ? 0 : CAP_CLEARANCE);
    all.chamfer = number(feature.params, "chamfer", CAP_CHAMFER);
    const auto off = names(feature.params, "off"), notches = names(feature.params, "notches");
    if (all.from == OpeningsFor::ports) {
        for (const auto &port : carrier.ports)
            all.openings.push_back({.port = port, .on = !has(off, port.id), .notch = has(notches, port.id)});
        if (all.openings.empty())
            return Refusal{"Nothing is known of ports on " + carrier.name + ". Ports come from modules, and from a reference board on which you typed them."};
        return all;
    }
    if (all.from == OpeningsFor::displays) {
        for (const auto *display : displays_of(carrier)) {
            all.controls.push_back(window_of(model, carrier, *display));
            all.controls.back().on = !has(off, display->id);
        }
        if (all.controls.empty())
            return Refusal{"Nothing is known of the picture of a display on " + carrier.name + ". Measure the display, and put it into the project from My library."};
        return all;
    }
    const auto controls = controls_of(model, carrier);
    if (controls.empty())
        return Refusal{carrier.name + " has no buttons, switches or other controls from the library on it."};
    std::vector<Cap> caps;
    std::vector<std::string> covered;
    const auto found = feature.params.find("caps");
    if (const auto *list = found == feature.params.end() ? nullptr : found->second.as<json::Array>())
        for (const auto &one : *list) {
            auto cap = cap_from(one);
            if (auto reason = bad(cap))
                return Refusal{*reason};
            for (const auto &id : cap.controls) {
                if (has(covered, id))
                    return Refusal{"A control has one cap only."};
                covered.push_back(id);
            }
            caps.push_back(std::move(cap));
        }
    std::vector<std::string> done;
    for (const auto *control : controls) {
        if (has(done, control->id))
            continue;
        const auto with = std::ranges::find_if(caps, [&](const Cap &cap) { return has(cap.controls, control->id); });
        Cap cap;
        std::vector<const CarrierBody *> under{control};
        if (with != caps.end()) {
            cap = *with;
            under.clear();
            for (const auto *other : controls)
                if (has(cap.controls, other->id) && other->top == control->top) // those that were taken off the board are left out
                    under.push_back(other);
        } else if (control->library == "analog-stick")
            cap.shape = CapShape::stick;
        for (const auto *one : under)
            done.push_back(one->id);
        cap.controls.clear();
        for (const auto *one : under)
            cap.controls.push_back(one->id);
        auto made = together(model, carrier, std::move(cap), under);
        made.on = !std::ranges::all_of(made.cap.controls, [&](const std::string &id) { return has(off, id); });
        all.controls.push_back(std::move(made));
    }
    return all;
}

std::string cutouts_text(const Cutouts &all) {
    json::Array controls, ports, at;
    for (const auto &one : all.controls) {
        auto row = json_of(one.cap);
        row.emplace("id", json::Value{one.id});
        row.emplace("name", json::Value{one.name});
        row.emplace("place", eval::model_steps::numbers({one.at.x, one.at.y, one.turn, one.top ? 1.0 : 0.0, one.face, one.on ? 1.0 : 0.0}));
        if (one.stands)
            row.emplace("stands", json::Value{*one.stands});
        controls.push_back({std::move(row)});
    }
    for (const auto &[port, on, notch] : all.openings)
        ports.push_back({json::Object{{"id", {port.id}}, {"name", {port.name}},
                                      {"place", eval::model_steps::numbers({port.at.x, port.at.y, port.out.x, port.out.y, port.width, port.height, port.up.value_or(0), port.up ? 1.0 : 0.0,
                                                                            on ? 1.0 : 0.0, notch ? 1.0 : 0.0})}}});
    return json::write({json::Object{{"from", {std::string(KINDS[static_cast<std::size_t>(all.from)])}}, {"clearance", {all.clearance}}, {"chamfer", {all.chamfer}}, {"controls", {std::move(controls)}}, {"openings", {std::move(ports)}}}});
}

std::optional<Cutouts> cutouts_from(const std::string &text) {
    const auto read = json::parse(text);
    const auto *fields = read ? read->as<json::Object>() : nullptr;
    if (!fields)
        return std::nullopt;
    Cutouts all{.clearance = number(*fields, "clearance", CAP_CLEARANCE), .chamfer = number(*fields, "chamfer", CAP_CHAMFER)};
    all.from = kind_from(*read->member("from")->as<std::string>());
    for (const auto &one : *read->member("controls")->as<json::Array>()) {
        const auto n = eval::model_steps::numbers_of(one.member("place"), 6);
        if (n.size() != 6)
            return std::nullopt;
        Capped control{.cap = cap_from(one), .id = *one.member("id")->as<std::string>(), .name = *one.member("name")->as<std::string>(),
                       .at = {n[0], n[1]}, .turn = n[2], .top = n[3] > 0, .face = n[4], .on = n[5] > 0};
        if (const auto *stands = one.member("stands"))
            control.stands = *stands->as<double>();
        all.controls.push_back(std::move(control));
    }
    for (const auto &one : *read->member("openings")->as<json::Array>()) {
        const auto n = eval::model_steps::numbers_of(one.member("place"), 10);
        if (n.size() != 10)
            return std::nullopt;
        CarrierPort port{.id = *one.member("id")->as<std::string>(), .name = *one.member("name")->as<std::string>(), .at = {n[0], n[1]}, .out = {n[2], n[3]}, .width = n[4], .height = n[5]};
        if (n[7] > 0)
            port.up = n[6];
        all.openings.push_back({.port = std::move(port), .on = n[8] > 0, .notch = n[9] > 0});
    }
    return all;
}

std::vector<Flat> opening_of(const Capped &control, double clearance, double more) {
    const double across = *control.cap.size + clearance + 2 * more;
    if (control.cap.shape == CapShape::round || control.cap.shape == CapShape::stick)
        return {{.core = {control.at}, .radius = across / 2}};
    const double arm = *control.cap.arm + clearance + 2 * more;
    if (control.cap.shape == CapShape::window)
        return {{.core = box(control.at, control.turn, across, arm)}};
    return {{.core = box(control.at, control.turn, across, arm)}, {.core = box(control.at, control.turn, arm, across)}};
}

double touching_angle(const Capped &control, double clearance, double chamfer, double inside, double outside) {
    const auto &cap = control.cap;
    const double half = (*cap.size + clearance) / 2, wide = half + 1000, top = *control.stands + *cap.height, under = top - *cap.thick, pivot = control.face + *cap.pivot;
    const double bevel = std::max(inside, outside - chamfer);
    std::vector<Point2> right{{half, inside}, {wide, inside}, {wide, outside}, {half + chamfer, outside}, {half, bevel}}, left;
    for (const auto &[x, s] : right)
        left.push_back({-x, s});
    const std::vector<Point2> neck{{-*cap.neck / 2, pivot}, {*cap.neck / 2, pivot}, {*cap.neck / 2, under}, {-*cap.neck / 2, under}};
    const std::vector<Point2> head{{-*cap.size / 2, under}, {*cap.size / 2, under}, {*cap.size / 2, top}, {-*cap.size / 2, top}};
    const auto meets = [&](double angle) {
        const double c = std::cos(angle * TURN), s = std::sin(angle * TURN);
        for (const auto *piece : {&neck, &head}) {
            std::vector<Point2> leant;
            for (const auto &[x, up] : *piece)
                leant.push_back({x * c + (up - pivot) * s, pivot + (up - pivot) * c - x * s});
            if (overlap(leant, right) || overlap(leant, left))
                return true;
        }
        return false;
    };
    constexpr double STEP = 0.5;
    for (double angle = 0;; angle += STEP) {
        const double now = std::min(angle, *cap.tilt);
        if (meets(now)) {
            double free = std::max(0.0, now - STEP), met = now;
            for (int i = 0; i < 12 && met > free; ++i)
                (meets((free + met) / 2) ? met : free) = (free + met) / 2;
            return met;
        }
        if (now >= *cap.tilt)
            return *cap.tilt;
    }
}

std::size_t CutoutsFound::count() const {
    return static_cast<std::size_t>(std::ranges::count(controls, CapFound::State::opening, &CapFound::state) +
                                    std::ranges::count_if(ports, [](const PortFound &port) { return port.made.on && port.made.state == CasePort::State::opening; }));
}

kernel::Result<CutoutsFound> look(const Cutouts &all, const kernel::Shape &shell) {
    CutoutsFound found;
    for (const auto &control : all.controls) {
        auto one = look_at(all, control, shell);
        if (!one)
            return one.failure();
        found.controls.push_back(std::move(*one));
    }
    for (const auto &port : all.openings) {
        auto one = look_at(all, port, shell);
        if (!one)
            return one.failure();
        found.ports.push_back(std::move(*one));
    }
    for (std::size_t i = 0; i < all.controls.size(); ++i)
        for (std::size_t j = 0; j < all.controls.size(); ++j) {
            auto &one = found.controls[i];
            if (i == j || one.state != CapFound::State::opening || found.controls[j].state != CapFound::State::opening || all.controls[i].top != all.controls[j].top)
                continue;
            double apart = std::numeric_limits<double>::max();
            for (const auto &a : opening_of(all.controls[i], all.clearance))
                for (const auto &b : opening_of(all.controls[j], all.clearance))
                    apart = std::min(apart, distance(a, b));
            if (apart < LEAST_BETWEEN - NEARLY && apart < one.wall.value_or(LEAST_BETWEEN)) {
                one.wall = apart;
                one.nearest = j;
            }
        }
    return found;
}

std::optional<std::string> impossible(const Cutouts &all, const CutoutsFound &found) {
    for (std::size_t i = 0; i < found.controls.size(); ++i)
        if (const auto &one = found.controls[i]; one.state == CapFound::State::opening && all.chamfer > 0 && all.chamfer >= one.outside - one.inside - NEARLY)
            return "The chamfer is as deep as the case is thick at " + all.controls[i].name + ", " + mm(one.outside - one.inside) + ". Type a smaller one.";
    if (found.count())
        return std::nullopt;
    if (all.from == OpeningsFor::displays)
        return "This part is over none of the displays that are ticked. Pick the shell that is above them.";
    if (all.from == OpeningsFor::controls) {
        const bool sizes = std::ranges::any_of(found.controls, [](const CapFound &one) { return one.state == CapFound::State::size; });
        return sizes ? "Type the size of a cap to get its opening." : "This part is over none of the controls that are ticked. Pick the shell that is above them.";
    }
    return "No ticked port ends within " + mm(PORT_REACH) + " of this part. Pick the shell that is in front of them, or move the board closer to it.";
}

std::string worth_a_look(const Cutouts &all, const CutoutsFound &found) {
    std::vector<std::string> lines;
    for (std::size_t i = 0; i < found.controls.size(); ++i) {
        const auto &name = all.controls[i].name;
        const auto &one = found.controls[i];
        if (one.state == CapFound::State::size)
            lines.push_back(name + " has no opening yet: type the size of its cap.");
        if (one.state == CapFound::State::none)
            lines.push_back("This part is not over " + name + ", which gets no opening.");
        if (one.beside)
            lines.push_back("The opening for " + name + " reaches over the edge of this part or into another hole.");
        if (one.above && *one.above < NEARLY)
            lines.push_back(*one.above > -0.005 ? "The cap of " + name + " is level with the case. Use a taller cap or a thinner shell."
                                               : "The cap of " + name + " is " + mm(-*one.above) + " below the case. Use a taller cap or a thinner shell.");
        if (one.touches && *one.touches < *all.controls[i].cap.tilt - NEARLY)
            lines.push_back(name + " touches the case at " + stock::decimals(std::round(*one.touches * 10) / 10) + " degrees, before its full tilt.");
        if (one.wall && one.nearest > i)
            lines.push_back("Only " + mm(*one.wall) + " of wall is between the openings for " + name + " and " + all.controls[one.nearest].name + ".");
    }
    for (std::size_t i = 0; i < found.ports.size(); ++i)
        if (all.openings[i].on && found.ports[i].made.state == CasePort::State::unknown)
            lines.push_back(all.openings[i].port.name + " has no opening: nobody knows how high it is on the board.");
    std::string text;
    for (const auto &line : lines)
        text += (text.empty() ? "" : " ") + line;
    return text;
}

} // namespace core::electronics
