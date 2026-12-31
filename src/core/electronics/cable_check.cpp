/**
 * @file
 * A cable is looked at as five lines, its middle and four beside it, against the triangles of every body: where parts stand, and at both
 * ends of the travel of each joint that moves one of its ends, the other joints as they stand. The bodies that its connectors belong to
 * are left out as far as the cable is still in them, the first bit beside each connector.
 */
#include "core/electronics/cable_check.h"

#include "core/assembly/instances.h"
#include "core/assembly/scene.h"
#include "core/electronics/wire_list.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

using assembly::add;
using assembly::cross;
using assembly::dot;
using kernel::Vec3;
using Stop = std::function<bool()>;

/** A bend that is tighter by less counts as allowed, in mm. */
constexpr double ROUNDING = 0.05;
/** How far the four lines beside the middle are from it, of the thickness: a little inside, so that a cable may lie on a face. */
constexpr double BESIDE = 0.45;

/** Whether a line from one point to another meets a triangle. */
bool meets(const Vec3 &from, const Vec3 &way, const std::array<Vec3, 3> &corners) {
    const auto one = add(corners[1], corners[0], -1), two = add(corners[2], corners[0], -1);
    const auto beside = cross(way, two);
    const double size = dot(one, beside);
    if (std::abs(size) < 1e-12)
        return false;
    const auto off = add(from, corners[0], -1);
    const double u = dot(off, beside) / size;
    const auto turned = cross(off, one);
    const double v = dot(way, turned) / size, along = dot(two, turned) / size;
    return u >= 0 && v >= 0 && u + v <= 1 && along >= 0 && along <= 1;
}

/** The lines of a cable, each as the points along it. */
std::vector<std::vector<Vec3>> lines_of(const std::vector<Vec3> &middle, double thickness) {
    std::vector<std::vector<Vec3>> lines{middle};
    for (const auto &[a, b] : {std::array{1.0, 0.0}, std::array{-1.0, 0.0}, std::array{0.0, 1.0}, std::array{0.0, -1.0}}) {
        std::vector<Vec3> line;
        for (std::size_t i = 0; i < middle.size(); ++i) {
            const auto way = assembly::unit(add(middle[std::min(i + 1, middle.size() - 1)], middle[i == 0 ? 0 : i - 1], -1));
            const auto [x, y] = assembly::beside(way);
            line.push_back(add(add(middle[i], x, a * BESIDE * thickness), y, b * BESIDE * thickness));
        }
        lines.push_back(std::move(line));
    }
    return lines;
}

/** Where lines go through a mesh; nothing when they do not. */
std::optional<Vec3> way_through(const kernel::Mesh &mesh, const std::vector<std::vector<Vec3>> &lines) {
    const auto corner = [&](std::uint32_t i) { return mesh.points[i].position; };
    for (const auto &line : lines)
        for (std::size_t i = 0; i + 1 < line.size(); ++i) {
            const auto way = add(line[i + 1], line[i], -1);
            const auto box = assembly::box_around({line[i], line[i + 1]});
            for (const auto &triangle : mesh.triangles) {
                const std::array corners{corner(triangle.points[0]), corner(triangle.points[1]), corner(triangle.points[2])};
                if (assembly::share(assembly::box_around({corners[0], corners[1], corners[2]}), box, -1e-6) && meets(line[i], way, corners))
                    return line[i];
            }
        }
    return std::nullopt;
}

/** The part of a curve that is further than `skip` along it from both ends. */
std::vector<Vec3> between_ends(const std::vector<Vec3> &curve, double skip) {
    auto line = curve;
    for (int end = 0; end < 2; ++end) {
        double left = skip;
        while (line.size() > 1) {
            const auto way = add(line[1], line[0], -1);
            const double length = std::sqrt(dot(way, way));
            if (length > left) {
                line[0] = add(line[0], way, left / length);
                break;
            }
            left -= length;
            line.erase(line.begin());
        }
        std::ranges::reverse(line);
    }
    return line;
}

class Look {
public:
    Look(const Model &model, const Stop &stop) : m_model(model), m_places(model), m_mechanism(model, stop), m_stop(stop) {}

    /** The bodies that a cable goes through at one place of the parts, that are not in `known` yet. */
    void through(const CableReport &report, const CablePose &pose, const assembly::PlacedParts &parts, const Stances &stand, std::set<std::string> &known,
                 std::vector<CableFinding> &findings) {
        const auto &cable = report.cable;
        const auto curve = curve_at(cable, m_places, stand);
        if (!curve)
            return;
        const auto whole = lines_of(curve->points, cable.thickness);
        const auto away = lines_of(between_ends(curve->points, STRAIGHT_LEAD), cable.thickness);
        const auto plugs = lines_of(between_ends(curve->points, STRAIGHT_LEAD + std::max(cable.bend.value_or(0), STRAIGHT_LEAD)), cable.thickness);
        std::vector<Vec3> all;
        for (const auto &line : whole)
            all.insert(all.end(), line.begin(), line.end());
        const auto box = assembly::box_around(all);
        for (const auto &body : parts.bodies) {
            if (!body.mesh || known.contains(body.id()) || !assembly::share(box, body.box, -1e-6))
                continue;
            auto lines = own(cable, body.body) ? plugs : holds(cable, body.body) ? away : whole;
            const auto back = assembly::back(body.at);
            for (auto &line : lines)
                for (auto &point : line)
                    point = kernel::applied(back, point);
            if (const auto at = way_through(*body.mesh, lines)) {
                known.insert(body.id());
                findings.push_back({.kind = CableFinding::Kind::through, .cable = cable.id, .name = cable.name, .other = body.id(), .pose = pose, .at = kernel::applied(body.at, *at)});
            }
        }
    }

    void look(const CableReport &report, const assembly::PlacedParts &parts, std::vector<CableFinding> &findings) {
        std::set<std::string> known;
        for (const auto &pose : report.poses) {
            if (m_stop && m_stop())
                return;
            if (!pose.movement) {
                through(report, pose, parts, stances(m_model), known, findings);
                continue;
            }
            const auto model = m_mechanism.moved({{*pose.movement, pose.position}});
            const auto there = model ? assembly::placed_parts(*model, m_stop) : std::nullopt;
            if (there)
                through(report, pose, *there, stances(*model), known, findings);
        }
    }

private:
    /** Whether a body is one of the two parts that a cable is plugged into. */
    bool own(const Cable &cable, const std::string &body) const {
        return std::ranges::any_of(std::array{cable.from, cable.to}, [&](const std::string &pin) { return part_named(*m_model.netlist, designator_of(pin))->body == body; });
    }
    /** Whether it holds one of them. */
    bool holds(const Cable &cable, const std::string &body) {
        return std::ranges::any_of(std::array{cable.from, cable.to}, [&](const std::string &pin) { return m_places.of(pin)->host == body; });
    }

    const Model &m_model;
    PinPlaces m_places;
    Mechanism m_mechanism;
    const Stop &m_stop;
};

CableFinding about(CableFinding::Kind kind, const CableReport &report, std::string other = {}) {
    return {.kind = kind,
            .cable = report.cable.id,
            .name = report.cable.name,
            .other = std::move(other),
            .mover = report.mover,
            .radius = report.radius,
            .bend = report.cable.bend.value_or(0),
            .pose = report.tightest,
            .at = report.points.empty() ? Vec3{} : report.points[report.points.size() / 2]};
}

} // namespace

std::optional<std::vector<CableFinding>> check_cables(const Model &before, const assembly::PlacedParts &parts, const Stop &stop) {
    using Kind = CableFinding::Kind;
    std::vector<CableFinding> findings;
    const auto list = wire_list(before, stop);
    if (list->cables.cables.empty() && list->cables.wires.empty())
        return findings;
    auto model = before;
    adopt_parts(model);
    Look look(model, stop);
    for (const auto &report : list->cables.cables) {
        if (!report.placed) {
            findings.push_back(about(Kind::unplaced, report));
            continue;
        }
        const auto count = findings.size();
        if (report.asks)
            findings.push_back(about(Kind::asks, report));
        const auto *chain = list->cables.chain_of(report.cable.id);
        if (chain) {
            auto finding = about(chain->problem.empty() ? Kind::chain : Kind::no_chain, report, chain->problem);
            finding.chain = chain->chain;
            finding.travel = chain->travel;
            findings.push_back(std::move(finding));
            if (chain->problem.empty())
                continue; // the chain bends it, and which way the chain takes is not known
        }
        if (!report.cable.bend)
            findings.push_back(about(Kind::no_bend, report));
        else if (report.radius < *report.cable.bend - ROUNDING)
            findings.push_back(about(Kind::tight, report));
        look.look(report, parts, findings);
        for (const auto &joint : report.open_ended)
            findings.push_back(about(Kind::open_ended, report, joint));
        if (findings.size() == count)
            findings.push_back(about(Kind::ok, report));
    }
    for (const auto &wires : list->cables.wires)
        findings.push_back({.kind = Kind::asks, .cable = {}, .name = {}, .mover = wires.mover});
    return stop && stop() ? std::nullopt : std::optional(std::move(findings));
}

} // namespace core::electronics
