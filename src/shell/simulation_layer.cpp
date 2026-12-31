#include "simulation_layer.h"

#include "hackcad/hc_api.h"
#include "print_meshes.h"
#include "simulation_player.h"
#include "theme.h"
#include "viewport.h"

#include <QJsonArray>
#include <QKeyEvent>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <utility>

using namespace Qt::StringLiterals;
using render::Vec3;

namespace {

constexpr int SIDES = 48;          ///< Of a round piece of the tool.
constexpr double ABOVE = 40;       ///< Mm of the holder that are drawn.
constexpr std::uint32_t WHOLE = 1; ///< The face of a tile that is as the blank came; what was cut has the colour of the body.

const QColor AS_IT_CAME(0xd8, 0xb8, 0x88), CUT(0xf0, 0xdc, 0xb4), CUTTER(0x8f, 0x99, 0xa5), SHANK(0xc3, 0xc9, 0xd1), HOLDER(0x6b, 0x74, 0x80), OLD(0xb4, 0xb4, 0xb4), OLD_CUT(0xcc, 0xcc, 0xcc);

render::Colour colourOf(const QColor &tint, float alpha = 1) { return {tint.redF(), tint.greenF(), tint.blueF(), alpha}; }

std::string tileName(quint32 tile) { return "blank-" + std::to_string(tile); }
std::string pieceName(qsizetype piece) { return "tool-" + std::to_string(piece); }

/** A round piece of the tool whose tip is at the origin, with both its ends. */
std::shared_ptr<const render::Body> roundPiece(const Vec3 &up, double from, double to, double radius) {
    const auto across = render::normalized(std::abs(up.x) < 0.9 ? render::cross(up, {1, 0, 0}) : render::cross(up, {0, 1, 0}));
    const auto along = render::cross(up, across);
    const auto rim = [&](int side, double height) {
        const double turn = 2 * std::numbers::pi * side / SIDES;
        return up * height + across * (radius * std::cos(turn)) + along * (radius * std::sin(turn));
    };
    QJsonArray triangles;
    const auto add = [&triangles](const Vec3 &a, const Vec3 &b, const Vec3 &c) {
        for (const auto &corner : {a, b, c})
            for (const double number : {corner.x, corner.y, corner.z})
                triangles.append(number);
    };
    for (int side = 0; side < SIDES; ++side) {
        const auto a = rim(side, from), b = rim(side + 1, from), c = rim(side + 1, to), d = rim(side, to);
        add(a, b, c);
        add(a, c, d);
        add(up * from, b, a);
        add(up * to, d, c);
    }
    return print_meshes::surfaceOf(triangles, {}, {});
}

} // namespace

SimulationLayer::SimulationLayer(Viewport &viewport, SimulationPlayer &player, QObject *parent) : QObject(parent), m_viewport(viewport), m_player(player) {
    m_viewport.addLayer(*this, Rank::Simulation);
    m_viewport.keep(*this);
    connect(&m_player, &SimulationPlayer::moved, this, &SimulationLayer::take);
}

SimulationLayer::~SimulationLayer() {
    if (m_stands)
        m_viewport.setStandIn({});
}

bool SimulationLayer::isStanding() const { return m_on && m_player.isShown(); }

void SimulationLayer::setOn(bool on) {
    if (std::exchange(m_on, on) == on)
        return;
    if (isStanding()) {
        m_stands = true;
        m_viewport.setStandIn(m_scene);
    } else {
        giveUp();
    }
}

// trace: SCR-CAM-03.S5
void SimulationLayer::setFaded(bool faded) {
    if (std::exchange(m_isFaded, faded) != faded)
        m_viewport.update();
}

/** The bodies of the project are shown again; the tiles stay for the next time, as the core names only those that change. */
void SimulationLayer::giveUp() {
    if (std::exchange(m_stands, false))
        m_viewport.setStandIn({});
    m_viewport.update();
}

// trace: R-CAM-021.C1
void SimulationLayer::take() {
    if (!m_player.isShown()) {
        m_scene = {};
        m_operation.clear();
        m_setup.clear();
        m_tool.clear();
        m_holds.clear();
        m_marks.show({});
        giveUp();
        return;
    }
    for (const auto tile : m_player.moment().tiles) {
        const auto mesh = m_player.tile(tile);
        const auto body = mesh ? std::make_shared<const render::Body>(*mesh) : nullptr;
        if (body && !body->triangles.empty())
            m_scene.set(tileName(tile), body);
        else
            m_scene.remove(tileName(tile)); // cut through everywhere
    }
    putTool();
    if (m_on) {
        m_stands = true;
        m_viewport.setStandIn(m_scene);
    }
}

void SimulationLayer::putTool() {
    const auto &moment = m_player.moment();
    const auto &job = m_player.job();
    const auto setup = std::ranges::find(job.setups, moment.setup, &SimulatedSetup::id);
    if (setup != job.setups.end() && m_setup != setup->id) {
        m_setup = setup->id;
        m_holds.set(setup->holds);
    }
    if (const auto *operation = job.operation(moment.operation); operation && setup != job.setups.end() && operation->id != m_operation) {
        for (qsizetype i = 0; i < m_tool.size(); ++i)
            m_scene.remove(pieceName(i));
        m_operation = operation->id;
        m_tool = operation->bit;
        for (qsizetype i = 0; i < m_tool.size(); ++i)
            m_scene.set(pieceName(i), roundPiece(setup->up, m_tool[i].from, i + 1 < m_tool.size() ? m_tool[i + 1].from : m_tool[i].from + ABOVE, m_tool[i].radius));
    }
    for (qsizetype i = 0; i < m_tool.size(); ++i) {
        auto piece = m_scene.bodies().at(pieceName(i));
        piece.at.shift = moment.tip;
        m_scene.set(pieceName(i), std::move(piece));
    }
}

// trace: R-CAM-020.C13, SCR-CAM-03.I2
void SimulationLayer::mark(const std::optional<SimulatedFinding> &finding) {
    if (!finding) {
        m_marks.show({});
    } else {
        FitPlace place{};
        place.overlaps = true; // red with hatching
        place.at = finding->at;
        place.block = boardPiece(finding->around.low, finding->around.high);
        place.label = finding->text;
        m_marks.show({place});
    }
    m_viewport.update();
}

void SimulationLayer::draw(render::View &view, const ViewColours &colours) {
    if (!isStanding())
        return;
    for (const auto &[id, body] : m_scene.bodies())
        if (id.starts_with("blank-")) {
            view.colours[id] = colourOf(m_isFaded ? OLD_CUT : CUT);
            view.face_colours.push_back({.body = id, .face = WHOLE, .colour = colourOf(m_isFaded ? OLD : AS_IT_CAME)});
        }
    for (qsizetype i = 0; i < m_tool.size(); ++i)
        view.colours[pieceName(i)] = colourOf(m_tool[i].cuts ? CUTTER : m_tool[i].isHolder ? HOLDER : SHANK);
    m_holds.draw(view, colours);
    m_marks.draw(view, colours, m_viewport);
}

bool SimulationLayer::key(QKeyEvent &event) {
    if (!isStanding() || event.key() != Qt::Key_Space || event.modifiers() != Qt::NoModifier)
        return false;
    if (event.type() == QEvent::KeyPress && !event.isAutoRepeat())
        m_player.toggle();
    event.accept();
    return true;
}
