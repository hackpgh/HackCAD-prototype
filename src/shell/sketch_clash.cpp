#include "sketch_clash.h"

#include "drawing.h"
#include "interface_scale.h"
#include "place_beside.h"
#include "sketch_geometry.h"
#include "sketch_marks.h"
#include "theme.h"
#include "view_modes.h"

#include <QEvent>
#include <QKeyEvent>
#include <QMouseEvent>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

SketchClash::SketchClash(SketchRules &rules, SketchMarks &marks, Viewport &viewport, QObject *parent)
    : QObject(parent), m_rules(rules), m_marks(marks), m_viewport(viewport), m_card(viewport, viewport.drawsIntoWindow()) {
    viewport.addLayer(*this, Rank::SketchEdits); // over every tool
    viewport.installEventFilter(this);
    connect(&rules, &SketchRules::changed, this, &SketchClash::read);
    connect(&rules, &SketchRules::waysFound, this, [this] {
        if (m_rules.question())
            m_card.askWays(*m_rules.question());
        place();
    });
    connect(&m_card, &ClashCard::previewed, this, &SketchClash::preview);
    connect(&m_card, &ClashCard::wayKept, &rules, [&rules](int way) { rules.keepNew(way); });
    connect(&m_card, &ClashCard::oldKept, &rules, [&rules] { rules.keepOld(); });
    connect(&m_card, &ClashCard::measureWanted, &rules, [&rules] { rules.makeReference(); });
    connect(&m_card, &ClashCard::pointedAt, &rules, [&rules](const QString &rule) {
        const auto *row = rules.row(rule);
        rules.light(row ? row->id() : QString());
    });
    // what Qt draws is in the middle of it, and a card that moved then would leave a hole
    connect(&viewport, &Viewport::drawn, this, &SketchClash::place, viewport.drawsIntoWindow() ? Qt::AutoConnection : Qt::QueuedConnection);
    whenScaled(*this, [this] { placeLater(); });
}

void SketchClash::read() {
    m_ghost.reset();
    if (isAsking()) {
        m_card.ask(*m_rules.question());
        m_marks.layOut(); // with what is red now
        placeAnew();
        m_card.show();
        m_card.raise();
        m_card.enter();
    } else if (!m_card.isHidden()) {
        if (m_card.isEntered()) // before it is hidden, or Qt looks for another one
            m_viewport.setFocus();
        m_card.hide();
    }
    m_viewport.update();
}

bool SketchClash::enter() {
    if (isAsking())
        m_card.enter();
    return isAsking();
}

/** Shows where the shapes would go; nothing for -1. */
void SketchClash::preview(int way) {
    m_ghost.reset();
    const auto &question = m_rules.question();
    if (m_sketch && question && way >= 0 && way < question->ways.size()) {
        render::Drawing ghost(m_sketch->place);
        for (const auto &entity : question->ways[way].entities)
            ghost.line(outlineOf(entity.toObject()));
        if (!ghost.empty())
            m_ghost = ghost.body();
    }
    m_viewport.update();
}

void SketchClash::draw(render::View &view, const ViewColours &colours) {
    if (!isAsking())
        return;
    view.hovered.reset(); // nothing in the view can be clicked
    const auto &c = colours.accent;
    if (m_ghost)
        view.layers.push_back({.body = m_ghost, .fill = {}, .line = {c.redF(), c.greenF(), c.blueF(), c.alphaF()}, .width = 2, .over = true});
}

bool SketchClash::press(const QMouseEvent &event, bool) {
    return isAsking() && event.button() == Qt::LeftButton && !event.modifiers().testFlag(Qt::AltModifier) && !m_viewport.modes().isOn() &&
           !m_viewport.isOnCorner(event.position());
}

/** The keys that would do something to the sketch are for the card, also when the focus went back to the view. */
bool SketchClash::key(QKeyEvent &event) {
    const bool isWay = event.key() == Qt::Key_Tab || event.key() == Qt::Key_Space;
    if (!isAsking() || event.type() == QEvent::KeyRelease || (!isWay && event.key() != Qt::Key_Delete && event.key() != Qt::Key_Backspace) ||
        event.modifiers() & ~Qt::KeypadModifier)
        return false;
    event.accept();
    if (isWay && event.type() == QEvent::KeyPress)
        m_card.enter();
    return true;
}

/** Finds the place as if the card had just opened. */
void SketchClash::placeAnew() {
    m_place = {};
    place();
}

/** The buttons over the view move after the view itself did, and the card keeps off them. */
void SketchClash::placeLater() {
    placeAnew();
    QMetaObject::invokeMethod(this, &SketchClash::placeAnew, Qt::QueuedConnection);
}

bool SketchClash::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::Resize)
        placeLater();
    return QObject::eventFilter(watched, event);
}

/** Puts the card beside what is red, and off it and the shapes if there is room. */
void SketchClash::place() {
    if (!isAsking() || !m_sketch)
        return;
    const QRect room({}, m_viewport.size());
    QList<QRect> red, seen;
    for (const auto &mark : m_marks.marks())
        if (mark.sign.tone == SketchSign::Tone::wrong && room.intersects(mark.box.toAlignedRect()))
            red << mark.box.toAlignedRect();
    const SketchSight sight(m_viewport.camera(), {double(room.width()), double(room.height())}, m_sketch->place);
    const int step = scaled(16), around = scaled(6);
    for (const auto &value : std::as_const(m_sketch->entities)) {
        const auto entity = value.toObject();
        if (m_rules.stateOf(entity[QLatin1String("id")].toString()) != ShapeState::Conflict)
            continue;
        const auto line = outlineOf(entity);
        for (std::size_t i = 1; i < line.size(); ++i) {
            const auto from = sight.seen(line[i - 1]), to = sight.seen(line[i]);
            const int steps = int(std::clamp(std::hypot(to.x() - from.x(), to.y() - from.y()) / step, 1.0, 500.0));
            for (int k = 0; k <= steps; ++k) {
                const auto at = from + (to - from) * (double(k) / steps);
                if (QRectF(room).contains(at))
                    seen << QRect(int(at.x()) - around / 2, int(at.y()) - around / 2, around, around);
            }
        }
    }
    QRect about;
    for (const auto &one : red.isEmpty() ? std::as_const(seen) : std::as_const(red))
        about |= one;
    about &= room;
    if (about.isEmpty()) // all of it is out of sight
        about = {room.center(), QSize(1, 1)};
    const auto size = m_card.sizeIn(room.size());
    m_place = placeBeside(about, size, room.size(), pressedOver(m_viewport, m_card), red + seen, m_place);
    if (m_place != m_card.geometry())
        m_card.setGeometry(m_place);
}
