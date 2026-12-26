#include "shape_placing.h"

#include "overlay_ghost.h"
#include "project.h"
#include "sketch_command.h"
#include "sketch_geometry.h"
#include "sketch_picks.h"
#include "view_modes.h"

#include <QEvent>
#include <QKeyEvent>
#include <QMouseEvent>

#include <optional>
#include <utility>

ShapePlacing::ShapePlacing(Project &project, SketchPicks &picks, Viewport &viewport, QObject *parent)
    : SketchToolObject(parent), m_project(project), m_picks(picks), m_viewport(viewport) {
    viewport.addLayer(*this, Rank::SketchTools);
}

void ShapePlacing::begin(const PartShape &shape, OverlayUse use, const std::optional<QPointF> &at) {
    if (!m_sketch)
        return;
    m_picks.clear();
    m_held = Held{.shape = shape, .use = use, .at = ghostPlace(m_viewport, *m_sketch, at ? *at : QPointF(m_viewport.rect().center()), m_sketch->originAt())};
    m_viewport.modes().set(ViewMode::Select);
    m_viewport.setFocus(); // for R, M, Enter and Esc
    m_viewport.update();
    emit changed();
}

QString ShapePlacing::hint() const {
    return m_held ? tr("Click where %1 goes · R turns it, M mirrors it · Esc adds nothing").arg(m_held->shape.name) : QString();
}

/** Takes the shape off the pointer, and changes nothing in the sketch. */
void ShapePlacing::end() {
    m_isPressed = false;
    if (!std::exchange(m_held, {}))
        return;
    m_viewport.update();
    emit changed();
}

bool ShapePlacing::escape() {
    const bool was = m_held.has_value();
    end();
    return was;
}

bool ShapePlacing::enter() {
    const bool was = m_held.has_value();
    place();
    return was;
}

void ShapePlacing::setSketch(const std::optional<SketchState> &sketch) {
    const bool isOther = !sketch || !m_sketch || sketch->id != m_sketch->id;
    m_sketch = sketch;
    if (isOther)
        end();
}

void ShapePlacing::place() {
    if (!m_held || !m_sketch)
        return;
    auto args = m_held->shape.part;
    args.insert(QStringLiteral("feature"), m_sketch->id);
    args.insert(QStringLiteral("side"), m_held->shape.side);
    args.insert(QStringLiteral("inner"), m_held->shape.inner);
    args.insert(QStringLiteral("position"), writePoint(m_held->at));
    args.insert(QStringLiteral("rotation"), m_held->turns);
    args.insert(QStringLiteral("mirrored"), m_held->mirrored);
    const auto command = m_held->use == OverlayUse::add ? QStringLiteral("add_part_shape") : QStringLiteral("show_part_shape");
    if (m_project.execute(commandText(command, args, newId())))
        end();
    else
        emit said(m_project.problem()); // it stays on the pointer
}

void ShapePlacing::hover(const std::optional<QPointF> &at) {
    if (!m_held || !m_sketch || !at || !isShown() || m_viewport.isOnCorner(*at))
        return;
    m_held->at = ghostPlace(m_viewport, *m_sketch, *at, m_held->at);
    m_viewport.update();
}

bool ShapePlacing::press(const QMouseEvent &event, bool) {
    if (!m_held || !m_sketch || event.button() != Qt::LeftButton || m_viewport.modes().isOn() || m_viewport.isOnCorner(event.position()))
        return false;
    m_isPressed = true;
    m_held->at = ghostPlace(m_viewport, *m_sketch, event.position(), m_held->at);
    return true;
}

bool ShapePlacing::release(const QMouseEvent &) {
    if (std::exchange(m_isPressed, false))
        place();
    return true;
}

bool ShapePlacing::key(QKeyEvent &event) {
    const bool isTurn = event.key() == Qt::Key_R, isMirror = event.key() == Qt::Key_M;
    if (!m_held || event.type() == QEvent::KeyRelease || event.modifiers() != Qt::NoModifier || !(isTurn || isMirror))
        return false;
    event.accept();
    if (event.type() == QEvent::KeyPress && !event.isAutoRepeat()) {
        if (isTurn) {
            m_held->turns = (m_held->turns + 1) % 4;
        } else { // left becomes right as it is seen now, whichever way it is turned
            m_held->turns = (4 - m_held->turns) % 4;
            m_held->mirrored = !m_held->mirrored;
        }
        m_viewport.update();
    }
    return true;
}

void ShapePlacing::draw(render::View &view, const ViewColours &colours) {
    if (!m_held || !m_sketch || !isShown())
        return;
    drawGhost(view, colours, *m_sketch, m_held->shape.entities, m_held->use == OverlayUse::reference, [this](const render::Vec2 &point) {
        auto way = m_held->mirrored ? render::Vec2{-point.x, point.y} : point;
        for (int i = 0; i < m_held->turns; ++i)
            way = {-way.y, way.x};
        return way + m_held->at;
    });
}
