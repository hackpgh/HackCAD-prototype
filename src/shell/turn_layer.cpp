#include "turn_layer.h"

#include "box_shape.h"
#include "camera_turn.h"
#include "ghosts.h"
#include "render_image.h"
#include "theme.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <QEasingCurve>
#include <QGuiApplication>
#include <QImage>
#include <QPalette>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>

namespace {

using namespace Qt::StringLiterals;

constexpr double TYPE = 13;      ///< The height of the words, in units of the desktop at 100 %.
constexpr double BELOW = 6;      ///< How deep a pin stands in the board, in mm, as the core drills its hole.
constexpr int ROUND = 24;        ///< The sides of a hole as it is drawn.

render::Colour colour(const QColor &c, float alpha) { return {c.redF(), c.greenF(), c.blueF(), alpha}; }

/** Whether two turns look the same but for their pins. */
bool isSameTurn(const TurnPicture &one, const TurnPicture &other) { return one.kind == other.kind && one.low == other.low && one.high == other.high; }

/** The rims of a hole through the blank, as the blank has turned. */
void addHole(render::Lines &lines, const TurnPicture &picture, const TurnPicture::Pin &pin, double degrees) {
    for (const double z : {picture.low.z, picture.high.z}) {
        const auto at = [&](int step) {
            const double angle = 2 * std::numbers::pi * step / ROUND;
            return picture.turned({pin.at.x + pin.diameter / 2 * std::cos(angle), pin.at.y + pin.diameter / 2 * std::sin(angle), z}, degrees);
        };
        for (int step = 0; step < ROUND; ++step)
            lines.push_back({at(step), at(step + 1)});
    }
}

} // namespace

TurnLayer::TurnLayer(Viewport &viewport, WorkspaceSwitch &workspaces, QObject *parent)
    : QObject(parent), m_viewport(viewport), m_workspaces(workspaces), m_wantsNoMotion(&CameraTurn::systemWantsNoMotion) {
    m_viewport.addLayer(*this, Rank::Blank);
    m_viewport.keep(*this);
    m_steps.setDuration(TURN);
    m_steps.setStartValue(0.0);
    m_steps.setEndValue(180.0);
    m_steps.setEasingCurve(QEasingCurve::InOutQuad);
    connect(&m_steps, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) { turnTo(value.toDouble()); });
    connect(&workspaces, &WorkspaceSwitch::shown, this, [this] { m_viewport.update(); });
}

void TurnLayer::turnTo(double degrees) {
    m_degrees = degrees;
    m_viewport.update();
    emit moved(degrees);
}

void TurnLayer::showTurn(const std::optional<TurnPicture> &picture) {
    const bool isAnother = picture && (!m_picture || !isSameTurn(*m_picture, *picture));
    m_picture = picture;
    if (!picture)
        m_steps.stop();
    else if (isAnother)
        replay();
    m_viewport.update();
}

// trace: R-CAM-018.C1, R-CAM-018.C2, R-CAM-018.C3
void TurnLayer::replay() {
    m_steps.stop();
    if (!m_picture)
        return;
    if (!m_picture->isTurned() || wantsNoMotion())
        turnTo(0); // as it lies before; the stills show the rest
    else
        m_steps.start();
}

bool TurnLayer::isDrawn() const { return m_picture && m_workspaces.workspace() == WorkspaceSwitch::Cam; }

void TurnLayer::draw(render::View &view, const ViewColours &colours) {
    if (!isDrawn())
        return;
    for (const auto &[id, body] : m_viewport.scene().bodies())
        view.in_front.insert(id);
    const auto &picture = *m_picture;
    const auto corners = picture.corners(m_degrees);
    const auto box = boxShape(corners, render::length(picture.high - picture.low), 0);
    view.layers.push_back({.body = box.sides, .fill = colour(colours.reference, 0.3F), .line = {}, .width = 1, .over = false});
    view.layers.push_back({.body = box.edges, .fill = {}, .line = colour(colours.reference, 1), .width = 1.5, .over = true});
    const auto line = [&](const render::Lines &lines, const QColor &ink, double width) {
        double longest = 0;
        for (const auto &one : lines)
            longest = std::max(longest, render::length(one[1] - one[0]));
        view.layers.push_back({.body = render::dashes(lines, longest, 0), .fill = {}, .line = colour(ink, 1), .width = width, .over = true});
    };
    const auto ink = QGuiApplication::palette().text().color();
    if (picture.isTurned())
        line({{picture.axisFrom, picture.axisTo}}, ink, 1);
    render::Lines pins, holes;
    for (const auto &pin : picture.pins) {
        pins.push_back({{pin.at.x, pin.at.y, picture.low.z - BELOW}, {pin.at.x, pin.at.y, (picture.low.z + picture.high.z) / 2}});
        addHole(holes, picture, pin, m_degrees);
    }
    if (!pins.empty()) {
        line(pins, ink, 4);
        line(holes, ink, 1.5);
    }
    if (ink != m_ink || view.scale != m_scale)
        m_words.clear();
    m_ink = ink;
    m_scale = view.scale;
    for (const auto &mark : picture.marks) {
        const auto from = picture.turned(mark.from, m_degrees), to = picture.turned(mark.to, m_degrees);
        line({{from, to}}, colours.accent, 5);
        auto &word = m_words[mark.edge];
        if (!word)
            word = renderImage(wordPicture(TurnPicture::nameOf(mark), TYPE * view.scale, ink));
        const auto at = view.camera.project((from + to) * 0.5, view.size);
        if (!view.camera.perspective || at.depth > 0)
            view.labels.push_back({{std::round(at.at.x - word->width / 2.0), std::round(at.at.y + TYPE * view.scale / 2)}, word});
    }
}
