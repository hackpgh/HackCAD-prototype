#include "schematic_paper.h"

#include "board_drawing.h"
#include "board_paper_shared.h"
#include "interface_scale.h"
#include "theme.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QApplication>
#include <QFont>
#include <QJsonArray>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QSet>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <utility>

using namespace Qt::StringLiterals;
using namespace board_drawing;

namespace {

constexpr double LEAST = 0.02, MOST = 12; ///< Pixels for a unit.
constexpr double REACH = 6;               ///< How far beside a line a click still takes it, in pixels.
constexpr double GRID_STEP = 10;               ///< A step of the grid of 2.54 mm, in units.
constexpr int FAR_STEPS = 5;              ///< How far an arrow key moves a symbol with Shift.
constexpr double DOT = 3.6;               ///< The radius of a dot where lines are joined, in units.

QRectF boxOf(const QJsonValue &value) { return {QPointF(value[0].toDouble(), value[1].toDouble()), QPointF(value[2].toDouble(), value[3].toDouble())}; }

} // namespace

SchematicPaper::SchematicPaper(QWidget *parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(scaled(QSize(120, 120)));
}

QSize SchematicPaper::sizeHint() const { return scaled(QSize(480, 360)); }

void SchematicPaper::setDrawing(const QJsonObject &drawing) {
    m_drawing = drawing;
    if (!isMoving())
        m_moved.clear(); // it is where it was put now
    if (!m_isMoved)
        fit();
    update();
}

void SchematicPaper::setMark(const CircuitMark &mark) {
    if (mark == m_mark)
        return;
    m_mark = mark;
    update();
}

QStringList SchematicPaper::litParts() const {
    QStringList lit;
    const auto parts = m_drawing[u"parts"].toArray();
    for (const auto &part : parts)
        if (const auto name = part["part"_L1].toString(); m_mark.parts.contains(name))
            lit << name;
    return lit;
}

QJsonObject SchematicPaper::partOf(const QString &designator) const {
    const auto parts = m_drawing[u"parts"].toArray();
    const auto found = std::ranges::find_if(parts, [&](const auto &part) { return part["part"_L1].toString() == designator; });
    return found == parts.end() ? QJsonObject() : found->toObject();
}

// The place of the drawing ------------------------------------------------------------------------------------------------------------

void SchematicPaper::fit() {
    m_isMoved = false;
    const auto bounds = boxOf(m_drawing[u"bounds"]);
    if (bounds.isEmpty() || size().isEmpty())
        return;
    const double margin = scaled(16.0), below = scaled(48.0); // the counts of the status stand in the lower corner
    const double all = std::min((width() - 2 * margin) / bounds.width(), (height() - margin - below) / bounds.height());
    m_zoom = std::clamp(all, LEAST, scaled(2.0)); // two symbols do not fill the window
    m_middle = bounds.center() + QPointF(0, (below - margin) / 2 / m_zoom);
    update();
}

QPointF SchematicPaper::toWidget(const QPointF &at) const { return QPointF(width() / 2.0, height() / 2.0) + (at - m_middle) * m_zoom; }
QPointF SchematicPaper::toDrawing(const QPointF &at) const { return m_middle + (at - QPointF(width() / 2.0, height() / 2.0)) / m_zoom; }

void SchematicPaper::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    if (!m_isMoved)
        fit();
}

void SchematicPaper::wheelEvent(QWheelEvent *event) {
    const double turn = event->angleDelta().y() != 0 ? event->angleDelta().y() : event->pixelDelta().y();
    const auto under = toDrawing(event->position());
    m_zoom = std::clamp(m_zoom * std::pow(1.0015, turn), LEAST, MOST);
    m_middle += under - toDrawing(event->position());
    m_isMoved = true;
    event->accept();
    update();
}

// What is chosen ----------------------------------------------------------------------------------------------------------------------

// trace: SCR-ELEC-03.I3
CircuitMark SchematicPaper::markAt(const QPointF &at) const {
    const auto here = toDrawing(at);
    const double reach = REACH / m_zoom;
    const auto parts = m_drawing[u"parts"].toArray(), nets = m_drawing[u"nets"].toArray();
    for (const auto &part : parts)
        if (boxOf(part["body"_L1]).contains(here))
            return {.part = part["part"_L1].toString()};
    for (const auto &net : nets) {
        const auto id = net["id"_L1].toString();
        for (const auto list : {"labels"_L1, "captions"_L1}) {
            const auto names = net[list].toArray();
            for (const auto &name : names)
                if (boxOf(name["box"_L1]).adjusted(-reach / 2, -reach / 2, reach / 2, reach / 2).contains(here))
                    return {.net = id};
        }
        const auto lines = net["lines"_L1].toArray();
        for (const auto &line : lines)
            if (distance(nearestOn(pointOf(line[0]), pointOf(line[1]), here), here) <= reach)
                return {.net = id};
    }
    for (const auto &part : parts) {
        const auto pins = part["pins"_L1].toArray();
        for (const auto &pin : pins)
            if (const auto net = pin["net"_L1].toString(); !net.isEmpty() && distance(pointOf(pin["at"_L1]), here) <= reach)
                return {.net = net};
        if (boxOf(part["area"_L1]).contains(here))
            return {.part = part["part"_L1].toString()};
    }
    return {};
}

void SchematicPaper::mousePressEvent(QMouseEvent *event) {
    setFocus(Qt::MouseFocusReason);
    m_isDown = true;
    m_isDragged = false;
    m_pressed = event->position();
    const auto mark = markAt(m_pressed);
    m_isOnPart = event->button() == Qt::LeftButton && !mark.isEmpty();
    if (event->button() == Qt::LeftButton)
        emit markPicked(mark);
}

void SchematicPaper::mouseMoveEvent(QMouseEvent *event) {
    if (!m_isDown)
        return;
    const auto moved = event->position() - m_pressed;
    if (!m_isDragged && moved.manhattanLength() < QApplication::startDragDistance())
        return;
    if (m_isOnPart) {
        const auto part = markAt(m_pressed).part;
        if (part.isEmpty()) { // a line cannot be drawn
            if (!m_isDragged)
                emit readOnlyTried();
        } else if (!m_drawing[u"in_rows"].toBool()) {
            const auto by = moved / m_zoom / GRID_STEP;
            m_moved = part;
            m_by = {int(std::lround(by.x())), int(std::lround(by.y()))};
            update();
        } else if (!m_isDragged) {
            putSymbol(part, {1, 0}, 0); // which is refused with the reason
        }
    } else {
        m_middle -= moved / m_zoom;
        m_pressed = event->position();
        m_isMoved = true;
        update();
    }
    m_isDragged = true;
}

void SchematicPaper::mouseReleaseEvent(QMouseEvent *) {
    const bool wasMoving = isMoving();
    m_isDown = false;
    if (!wasMoving)
        return;
    const auto by = std::exchange(m_by, {});
    if (by.isNull())
        giveUp();
    else
        putSymbol(std::exchange(m_moved, {}), by, 0);
}

// Moving and turning a symbol ---------------------------------------------------------------------------------------------------------

/** Asks for a symbol to stand beside its place, and turned to the next of the ways it can stand in. It is shown there until the drawing comes. */
// trace: R-ELEC-046.C4, SCR-ELEC-03.I2
void SchematicPaper::putSymbol(const QString &part, const QPoint &by, int turns) {
    const auto found = partOf(part);
    if (found.isEmpty())
        return;
    m_by = part == m_moved ? m_by + by : by;
    m_moved = part;
    const auto at = found[u"at"].toArray(), ways = found[u"turns"].toArray();
    int turn = found[u"turn"].toInt();
    if (turns > 0 && ways.size() < 2)
        turn = (turn + 90) % 360; // which is refused with the reason
    for (qsizetype i = 0; i < ways.size() && turns > 0; ++i)
        if (ways[i].toInt() == turn) {
            turn = ways[(i + turns) % ways.size()].toInt();
            break;
        }
    update();
    const QPoint to(at[0].toInt() + m_by.x(), at[1].toInt() + m_by.y());
    emit symbolMoved(part, to, turn);
}

void SchematicPaper::giveUp() {
    m_moved.clear();
    m_by = {};
    m_isDown = false; // what is held falls out of the hand
    update();
}

/** How an arrow key moves a symbol; nothing for another key. */
static QPoint stepsOf(const QKeyEvent &event) {
    if (event.modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))
        return {};
    const int step = event.modifiers() & Qt::ShiftModifier ? FAR_STEPS : 1;
    switch (event.key()) {
    case Qt::Key_Left:
        return {-step, 0};
    case Qt::Key_Right:
        return {step, 0};
    case Qt::Key_Up:
        return {0, -step};
    case Qt::Key_Down:
        return {0, step};
    default:
        return {};
    }
}

/** The keys that change a board, which people try here too. */
static bool changesBoards(const QKeyEvent &event) {
    if (event.modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))
        return false;
    return event.key() == Qt::Key_Delete || event.key() == Qt::Key_Backspace || event.key() == Qt::Key_W || event.key() == Qt::Key_R;
}

bool SchematicPaper::event(QEvent *event) {
    if (event->type() == QEvent::ShortcutOverride && changesBoards(*static_cast<QKeyEvent *>(event))) { // of the window otherwise
        event->accept();
        return true;
    }
    return QWidget::event(event);
}

// trace: R-ELEC-015.C7, SCR-ELEC-03.I4
void SchematicPaper::keyPressEvent(QKeyEvent *event) {
    const auto steps = stepsOf(*event);
    if (!m_mark.part.isEmpty() && !steps.isNull())
        putSymbol(m_mark.part, steps, 0);
    else if (!m_mark.part.isEmpty() && event->key() == Qt::Key_R && changesBoards(*event))
        putSymbol(m_mark.part, {}, 1);
    else if (changesBoards(*event))
        emit readOnlyTried();
    else
        QWidget::keyPressEvent(event);
}

// trace: SCR-ELEC-03.A1
QString SchematicPaper::wordsOf(const QString &part) const {
    const auto found = partOf(part);
    QHash<QString, QString> names;
    const auto nets = m_drawing[u"nets"].toArray();
    for (const auto &net : nets)
        names.insert(net["id"_L1].toString(), net["shown"_L1].toString());
    QStringList words{part};
    if (const auto value = found[u"value"].toString(); !value.isEmpty())
        words << value;
    const auto pins = found[u"pins"].toArray();
    for (const auto &pin : pins) {
        const auto name = pin["name"_L1].toString();
        const auto net = names.value(pin["net"_L1].toString());
        words << tr("%1: %2", "a pin and its net").arg(name.isEmpty() ? pin["number"_L1].toString() : name, net.isEmpty() ? tr("not connected") : net);
    }
    return words.join(u", "_s);
}

// trace: SCR-ELEC-03.A1
bool SchematicPaper::focusNextPrevChild(bool next) {
    const auto order = m_drawing[u"order"].toArray();
    if (!hasFocus() || order.isEmpty())
        return QWidget::focusNextPrevChild(next);
    qsizetype now = -1;
    for (qsizetype i = 0; i < order.size() && now < 0; ++i)
        if (order[i].toString() == m_mark.part)
            now = i;
    const auto then = now < 0 ? (next ? 0 : order.size() - 1) : next ? now + 1 : now - 1;
    if (then < 0 || then >= order.size())
        return QWidget::focusNextPrevChild(next); // what is chosen stays so for the other views
    const auto part = order[then].toString();
    m_said = wordsOf(part);
    emit markPicked({.part = part});
    QAccessibleAnnouncementEvent said(this, m_said);
    QAccessible::updateAccessibility(&said);
    return true;
}

// Drawing -----------------------------------------------------------------------------------------------------------------------------

void SchematicPaper::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.fillRect(rect(), palette().color(QPalette::Base));
    painter.setRenderHint(QPainter::Antialiasing);
    const auto parts = m_drawing[u"parts"].toArray(), nets = m_drawing[u"nets"].toArray();
    const auto problem = m_drawing[u"problem"].toString();
    if (parts.isEmpty() || !problem.isEmpty()) {
        painter.setPen(palette().color(QPalette::Text));
        const double margin = scaled(24.0);
        const auto words = !problem.isEmpty() ? problem : tr("Nothing to draw yet. Add a part on a breadboard or board.");
        if (!m_drawing.isEmpty())
            painter.drawText(QRectF(rect()).adjusted(margin, margin, -margin, -margin), Qt::AlignCenter | Qt::TextWordWrap, words);
    }
    painter.save();
    painter.translate(toWidget({}));
    painter.scale(m_zoom, m_zoom);
    for (const bool lit : {false, true}) // what is lit lies over the rest
        for (const auto &net : nets)
            if (isLit(net["id"_L1].toString()) == lit)
                drawNet(painter, net.toObject());
    for (const auto &part : parts)
        if (m_moved.isEmpty() || part["part"_L1].toString() != m_moved)
            drawPart(painter, part.toObject());
    drawMoved(painter);
    painter.restore();
    if (hasFocus()) {
        painter.setPen(QPen(palette().color(QPalette::Highlight), scaled(2.0)));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(QRectF(rect()).adjusted(1, 1, -1, -1));
    }
}

/** The symbol that is beside its place, with a line from each connected pin to where its net is joined now. */
void SchematicPaper::drawMoved(QPainter &painter) const {
    const auto part = partOf(m_moved);
    if (part.isEmpty())
        return;
    const QPointF by = QPointF(m_by) * GRID_STEP;
    painter.setPen(lineOf(viewColours(palette()).accent, 1.3, Qt::DashLine));
    const auto pins = part[u"pins"].toArray();
    for (const auto &pin : pins)
        if (!pin["net"_L1].toString().isEmpty())
            painter.drawLine(pointOf(pin["at"_L1]), pointOf(pin["at"_L1]) + by);
    painter.translate(by);
    drawPart(painter, part);
}

void SchematicPaper::drawStrokes(QPainter &painter, const QJsonValue &strokes, const QColor &colour, double width) const {
    const auto all = strokes.toArray();
    for (const auto &stroke : all) {
        const auto kind = stroke["kind"_L1].toString();
        const auto points = pointsOf(stroke["points"_L1]);
        painter.setPen(lineOf(colour, width, stroke["dashed"_L1].toBool() ? Qt::DashLine : Qt::SolidLine));
        painter.setBrush(kind == "area"_L1 ? QBrush(colour) : QBrush(Qt::NoBrush));
        if (kind == "area"_L1)
            painter.drawPolygon(points);
        else if (kind == "circle"_L1 && !points.isEmpty())
            painter.drawEllipse(points.first(), stroke["radius"_L1].toDouble(), stroke["radius"_L1].toDouble());
        else
            painter.drawPolyline(points);
    }
}

/** Fits the words to the room that the core kept for them, whatever the letters of this computer are like: names never overlap. */
void SchematicPaper::drawText(QPainter &painter, const QJsonValue &text, const QColor &colour) const {
    const auto box = boxOf(text["box"_L1]);
    const auto words = text["text"_L1].toString();
    if (box.isEmpty() || words.isEmpty() || box.height() * m_zoom < 3) // too small to be more than a smear
        return;
    QFont letters = font();
    letters.setPixelSize(100);
    const QFontMetricsF measure(letters);
    const double size = std::min(box.height() / measure.height(), box.width() / std::max(1.0, measure.horizontalAdvance(words)));
    painter.save();
    painter.translate(box.center());
    painter.scale(size, size);
    painter.setFont(letters);
    painter.setPen(colour);
    const QRectF room(-box.width() / size, -box.height() / size, 2 * box.width() / size, 2 * box.height() / size);
    painter.drawText(room, Qt::AlignCenter | Qt::TextDontClip | Qt::TextSingleLine, words);
    painter.restore();
}

// trace: SCR-ELEC-03.E2, S2, S3
void SchematicPaper::drawPart(QPainter &painter, const QJsonObject &part) const {
    const auto colours = viewColours(palette());
    const bool isLit = m_mark.parts.contains(part[u"part"].toString());
    const auto ink = palette().color(QPalette::Text);
    if (isLit) {
        auto tint = colours.accent;
        tint.setAlpha(36);
        painter.setPen(lineOf(colours.accent, 1.6 / std::min(1.0, m_zoom)));
        painter.setBrush(tint);
        painter.drawRoundedRect(boxOf(part[u"body"]).adjusted(-4, -4, 4, 4), 4, 4);
    }
    drawStrokes(painter, part[u"strokes"], isLit ? colours.accent : ink, 1.6);
    const auto pins = part[u"pins"].toArray();
    for (const auto &pin : pins)
        if (m_mark.pins.contains(part[u"part"].toString() + u'.' + pin["number"_L1].toString())) {
            painter.setPen(lineOf(colours.accent, 2 / std::min(1.0, m_zoom)));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(pointOf(pin["at"_L1]), 6, 6);
        }
    const auto texts = part[u"texts"].toArray();
    for (const auto &text : texts)
        drawText(painter, text, isLit ? colours.accent : ink);
}

// trace: SCR-ELEC-03.E3
void SchematicPaper::drawNet(QPainter &painter, const QJsonObject &net) const {
    const bool lit = isLit(net[u"id"].toString());
    const auto colour = lit ? viewColours(palette()).accent : palette().color(QPalette::Text);
    const double width = lit ? 3 : 1.3;
    painter.setPen(lineOf(colour, width));
    const auto lines = net[u"lines"].toArray(), dots = net[u"dots"].toArray(), labels = net[u"labels"].toArray(), captions = net[u"captions"].toArray();
    for (const auto &line : lines)
        painter.drawLine(pointOf(line[0]), pointOf(line[1]));
    painter.setPen(Qt::NoPen);
    painter.setBrush(colour);
    for (const auto &dot : dots)
        painter.drawEllipse(pointOf(dot), DOT, DOT);
    for (const auto &label : labels) {
        drawStrokes(painter, label["strokes"_L1], colour, lit ? 2.4 : 1.3);
        drawText(painter, label, colour);
    }
    for (const auto &caption : captions)
        drawText(painter, caption, colour);
}
