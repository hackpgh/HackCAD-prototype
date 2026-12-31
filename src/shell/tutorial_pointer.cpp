#include "tutorial_pointer.h"

#include "render_image.h"
#include "theme.h"
#include "viewport.h"

#include "renderer.h"

#include <QEvent>
#include <QImage>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr double GAP = 3;    ///< Between the area and its ring.
constexpr double ARROW = 26; ///< The length of the arrow.
constexpr double WAY = 70;   ///< How far the hand comes from.
constexpr double WORDS = 24; ///< The height of the words at the hand.
constexpr int SLIDE_MS = 900, REST_MS = 900, READ_MS = 1800;

/** What is painted around the area on each side. */
constexpr double ROOM = GAP + ARROW + WAY + WORDS + 6;
/** How wide the words may be on each side of the middle. */
constexpr double WIDE = 130;

} // namespace

/** Lies over a window, or over a part of it, and is only paint. */
class TutorialPointer::Overlay : public QWidget {
public:
    explicit Overlay(QWidget *window) : QWidget(window) {
        setObjectName(u"tutorialRing"_s);
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        setFocusPolicy(Qt::NoFocus);
    }
    void show(const Mark &mark) {
        const auto place = boundsOf(mark).toAlignedRect();
        if (isVisible() && mark == m_mark && place == geometry())
            return;
        m_mark = mark;
        setGeometry(place);
        QWidget::show();
        raise();
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.translate(-QPointF(pos()));
        paint(painter, m_mark, palette());
    }

private:
    Mark m_mark;
};

TutorialPointer::TutorialPointer(Viewport &viewport, const QWidget &panel) : m_viewport(viewport), m_panel(panel) {
    viewport.addLayer(*this, Rank::Tutorial);
    viewport.keep(*this);
    m_slide.setStartValue(1.0);
    m_slide.setEndValue(0.0);
    m_slide.setDuration(SLIDE_MS);
    m_slide.setEasingCurve(QEasingCurve::OutCubic);
    m_rest.setSingleShot(true);
    m_moved.setSingleShot(true);
    connect(&m_moved, &QTimer::timeout, this, &TutorialPointer::moved);
    connect(&m_slide, &QVariantAnimation::valueChanged, this, &TutorialPointer::look);
    connect(&m_slide, &QVariantAnimation::finished, this, [this] {
        if (isShowing())
            m_rest.start(m_gestures.first().keys.isEmpty() ? REST_MS : READ_MS);
    });
    connect(&m_rest, &QTimer::timeout, this, [this] {
        if (isShowing())
            m_gestures.removeFirst();
        next();
    });
}

TutorialPointer::~TutorialPointer() { delete m_overlay; }

QRectF TutorialPointer::boundsOf(const Mark &mark) {
    auto all = mark.area.adjusted(-ROOM, -ROOM, ROOM, ROOM);
    if (all.width() < 2 * WIDE)
        all.adjust(all.width() / 2 - WIDE, 0, WIDE - all.width() / 2, 0);
    return all;
}

QRectF TutorialPointer::arrowAt(const QRectF &area, const QPointF &away) {
    const QPointF middle(area.center().x() + away.x() * (area.width() / 2 + ARROW / 2 + GAP),
                         area.center().y() + away.y() * (area.height() / 2 + ARROW / 2 + GAP));
    return {middle.x() - ARROW / 2, middle.y() - ARROW / 2, ARROW, ARROW};
}

QRect TutorialPointer::arrow() const { return m_arrow; }

/** The first side on which the arrow lies in the window and on nothing closed: the view paints over it, and the panel is to be read. */
QPointF TutorialPointer::awayFrom(const QRectF &area, const QRectF &room, const QList<QRectF> &closed) {
    const std::initializer_list<QPointF> sides{{0, 1}, {0, -1}, {-1, 0}, {1, 0}};
    for (const auto &side : sides) {
        const auto arrow = arrowAt(area, side);
        if (room.contains(arrow) && std::ranges::none_of(closed, [&](const QRectF &one) { return one.intersects(arrow); }))
            return side;
    }
    return *sides.begin();
}

void TutorialPointer::paint(QPainter &painter, const Mark &mark, const QPalette &palette) {
    const auto colours = viewColours(palette);
    const auto under = palette.color(QPalette::Window);
    const auto ring = mark.area.adjusted(-GAP, -GAP, GAP, GAP);
    // Two lines, a light and a dark one: it is seen on every ground.
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(under, 5));
    painter.drawRoundedRect(ring, 6, 6);
    painter.setPen(QPen(colours.accent, 2.5));
    painter.drawRoundedRect(ring, 6, 6);
    const QPointF side = mark.away;
    const QPointF tip(ring.center().x() + side.x() * (ring.width() / 2 + 2), ring.center().y() + side.y() * (ring.height() / 2 + 2));
    const QPointF from = tip + side * (WAY * mark.slide);
    const QPointF across(side.y(), side.x());
    QPainterPath arrow(from);
    arrow.lineTo(from + side * 11 + across * 9);
    arrow.lineTo(from + side * 11 + across * 3.5);
    arrow.lineTo(from + side * (ARROW - 4) + across * 3.5);
    arrow.lineTo(from + side * (ARROW - 4) - across * 3.5);
    arrow.lineTo(from + side * 11 - across * 3.5);
    arrow.lineTo(from + side * 11 - across * 9);
    arrow.closeSubpath();
    painter.setPen(QPen(under, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(colours.accent);
    painter.drawPath(arrow);
    painter.fillPath(arrow, colours.accent);
    if (!mark.isHand)
        return;
    if (mark.slide <= 0) { // the click
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(colours.accent, 2));
        painter.drawEllipse(tip, 7, 7);
        painter.drawEllipse(tip, 12, 12);
    }
    if (mark.keys.isEmpty())
        return;
    auto font = painter.font();
    font.setBold(true);
    painter.setFont(font);
    const QFontMetricsF metrics(font);
    const double width = std::min(metrics.horizontalAdvance(mark.keys) + 14, 2 * WIDE - 4);
    const auto end = from + side * (ARROW + WORDS / 2);
    QRectF words(end.x() - width / 2, end.y() - WORDS / 2, width, WORDS);
    if (side.x() != 0)
        words.moveCenter(ring.center() + QPointF(0, ring.height() / 2 + WORDS / 2 + 4));
    painter.setPen(QPen(colours.accent, 1.5));
    painter.setBrush(palette.color(QPalette::Base));
    painter.drawRoundedRect(words, 4, 4);
    painter.setPen(palette.color(QPalette::Text));
    painter.drawText(words, Qt::AlignCenter, metrics.elidedText(mark.keys, Qt::ElideRight, width - 8));
}

void TutorialPointer::pointAt(const TutorialPlace &place) {
    m_place = place;
    watch();
    look();
}

/** A control does not say when something it lies in moves, so each of them is asked. */
void TutorialPointer::watch() {
    QList<QPointer<QWidget>> now;
    for (auto *part = m_place.widget.data(); part; part = part->isWindow() ? nullptr : part->parentWidget())
        now << part;
    if (now == m_watched)
        return;
    for (const auto &part : std::as_const(m_watched))
        if (part)
            part->removeEventFilter(this);
    m_watched = now;
    for (const auto &part : std::as_const(m_watched))
        part->installEventFilter(this);
}

bool TutorialPointer::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::Move || event->type() == QEvent::Resize)
        m_moved.start();
    return QObject::eventFilter(watched, event);
}

void TutorialPointer::show(const QList<TutorialGesture> &gestures) {
    m_slide.stop();
    m_rest.stop();
    m_gestures = gestures;
    next();
}

void TutorialPointer::stop() {
    if (isShowing())
        show({});
}

void TutorialPointer::next() {
    if (isShowing()) {
        if (m_viewport.wantsNoMotion()) {
            m_slide.setCurrentTime(SLIDE_MS);
            m_rest.start(READ_MS);
        } else {
            m_slide.start();
        }
    } else {
        emit shown();
    }
    look();
}

/** Puts the mark where the place is now. */
void TutorialPointer::look() {
    const auto &place = isShowing() ? m_gestures.first().place : m_place;
    const bool isIn = place && (place.widget == &m_viewport || m_viewport.isAncestorOf(place.widget));
    std::optional<Mark> mark;
    m_arrow = {};
    if (place && place.widget->isVisible()) {
        auto *window = isIn ? static_cast<QWidget *>(&m_viewport) : place.widget->window();
        mark.emplace();
        mark->area = place.area.translated(place.widget->mapTo(window, QPoint()));
        QList<QRectF> closed;
        for (const QWidget *part : {static_cast<const QWidget *>(&m_viewport), &m_panel})
            if (!isIn && part->isVisible() && part->window() == window && !part->isAncestorOf(place.widget))
                closed << QRectF(part->mapTo(window, QPoint()), QSizeF(part->size()));
        if (mark->area.contains(QRectF(window->rect()))) // all of the view: inside its edge
            mark->area = QRectF(window->rect()).adjusted(8, 8, -8, -8 - ARROW - GAP);
        mark->away = awayFrom(mark->area, QRectF(window->rect()), closed);
        const auto arrow = arrowAt(mark->area, mark->away).toAlignedRect();
        m_arrow = {window->mapToGlobal(arrow.topLeft()), arrow.size()};
        mark->isHand = isShowing();
        if (isShowing()) {
            mark->slide = m_slide.currentValue().toDouble();
            mark->keys = mark->slide <= 0 ? m_gestures.first().keys : QString();
        }
        if (!isIn) {
            if (m_overlay && m_overlay->parentWidget() != window)
                delete m_overlay;
            if (!m_overlay)
                m_overlay = new Overlay(window);
            m_overlay->show(*mark);
        }
    }
    if (m_overlay && (isIn || !mark))
        delete m_overlay;
    auto inView = isIn ? mark : std::nullopt;
    if (inView == m_inView)
        return;
    m_inView = std::move(inView);
    m_image.reset();
    m_viewport.update();
}

void TutorialPointer::draw(render::View &view, const ViewColours &) {
    if (!m_inView)
        return;
    const auto bounds = boundsOf(*m_inView);
    const double pixels = m_viewport.devicePixelRatio();
    if (!m_image)
        m_image = renderImage(paintedPicture(bounds.size(), pixels, [&](QPainter &painter) {
            painter.translate(-bounds.topLeft());
            paint(painter, *m_inView, m_viewport.palette());
        }));
    view.labels.push_back({{std::round(bounds.left() * pixels), std::round(bounds.top() * pixels)}, m_image});
}
