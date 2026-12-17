#include "axis_widget.h"

#include "interface_scale.h"
#include "theme.h"

#include <QAbstractButton>
#include <QEvent>
#include <QPainter>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <optional>
#include <utility>

namespace {

using render::StandardView;
using render::Vec3;

constexpr double LENGTH = 28, LARGE = 8, SMALL = 5; // of an axis, and the radius of its two balls
constexpr double MIDDLE = AxisWidget::SIDE / 2.0;
constexpr double BESIDE = 1.5; // a click that far from a ball counts too

/** An end of an axis, with the view from there. The positive ends are the even ones. */
struct End {
    StandardView view;
    Vec3 outward;
    const char *name;
};
constexpr std::array<End, 6> ENDS{{
    {StandardView::right, {1, 0, 0}, QT_TRANSLATE_NOOP("AxisWidget", "X: Right view")},
    {StandardView::left, {-1, 0, 0}, QT_TRANSLATE_NOOP("AxisWidget", "−X: Left view")},
    {StandardView::back, {0, 1, 0}, QT_TRANSLATE_NOOP("AxisWidget", "Y: Back view")},
    {StandardView::front, {0, -1, 0}, QT_TRANSLATE_NOOP("AxisWidget", "−Y: Front view")},
    {StandardView::top, {0, 0, 1}, QT_TRANSLATE_NOOP("AxisWidget", "Z: Top view")},
    {StandardView::bottom, {0, 0, -1}, QT_TRANSLATE_NOOP("AxisWidget", "−Z: Bottom view")},
}};

bool isPositive(int end) { return end % 2 == 0; }
double radiusOf(int end) { return isPositive(end) ? LARGE : SMALL; }

/** A ball for the keyboard and for screen readers. The widget draws it, as the balls lie over each other. */
class Ball : public QAbstractButton {
public:
    Ball(const QString &name, QWidget *parent) : QAbstractButton(parent) {
        setAccessibleName(name);
        setFocusPolicy(Qt::TabFocus);
    }

protected:
    void paintEvent(QPaintEvent *) override {}
};

} // namespace

AxisWidget::AxisWidget(QWidget *parent) : QWidget(parent) {
    setScaledFixedSize(*this, {SIDE, SIDE});
    for (int end = 0; end < int(ENDS.size()); ++end) {
        auto *ball = m_balls[std::size_t(end)] = new Ball(tr(ENDS[std::size_t(end)].name), this);
        ball->setObjectName(QStringLiteral("axisBall%1").arg(end));
        ball->installEventFilter(this);
        connect(ball, &QAbstractButton::clicked, this, [this, end] { emit chosen(ENDS[std::size_t(end)].view); });
    }
    setCamera(render::Camera{{}, 45, 30});
    whenScaled(*this, [this] { placeBalls(); });
}

/** Puts the balls for the keyboard where they are drawn. */
void AxisWidget::placeBalls() {
    for (int end = 0; end < int(ENDS.size()); ++end) {
        auto &ball = *m_balls[std::size_t(end)];
        const int side = int(scaled(2 * radiusOf(end)));
        ball.resize(side, side);
        ball.move((place(end) * interfaceScale() - QPointF(side, side) / 2).toPoint());
    }
}

void AxisWidget::setCamera(const render::Camera &camera) {
    if (camera.azimuth == m_camera.azimuth && camera.elevation == m_camera.elevation && camera.tilt == m_camera.tilt)
        return;
    m_camera = camera;
    placeBalls();
    update();
}

/** The middle of a ball, at 100 %, as all that is worked out here; only the places that come in and go out are scaled. */
QPointF AxisWidget::place(int end) const {
    const Vec3 at = ENDS[std::size_t(end)].outward * LENGTH;
    return {MIDDLE + dot(at, m_camera.right()), MIDDLE - dot(at, m_camera.up())};
}

QPointF AxisWidget::placeOf(StandardView view) const {
    const auto end = std::find_if(ENDS.begin(), ENDS.end(), [view](const End &e) { return e.view == view; });
    return end == ENDS.end() ? QPointF() : place(int(end - ENDS.begin())) * interfaceScale();
}

/** The numbers of the ends in the order in which they are drawn. */
std::array<int, 6> AxisWidget::farFirst() const {
    std::array<int, 6> order{};
    std::iota(order.begin(), order.end(), 0);
    const Vec3 back = m_camera.back();
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        return dot(ENDS[std::size_t(a)].outward, back) < dot(ENDS[std::size_t(b)].outward, back) - 1e-9;
    });
    return order;
}

int AxisWidget::endAt(const QPointF &at) const {
    const auto order = farFirst();
    const auto end = std::find_if(order.rbegin(), order.rend(), [&](int e) { return QLineF(place(e), at / interfaceScale()).length() <= radiusOf(e) + BESIDE; });
    return end == order.rend() ? -1 : *end;
}

std::optional<StandardView> AxisWidget::ballAt(const QPointF &at) const {
    const int end = endAt(at);
    return end < 0 ? std::nullopt : std::optional(ENDS[std::size_t(end)].view);
}

bool AxisWidget::contains(const QPointF &at) const { return length(onBall(at)) * RADIUS <= RADIUS + 2; }

render::Vec2 AxisWidget::onBall(const QPointF &at) { return {(at.x() / interfaceScale() - MIDDLE) / RADIUS, (MIDDLE - at.y() / interfaceScale()) / RADIUS}; }

bool AxisWidget::isRim(const QPointF &at) const { return length(onBall(at)) >= 0.8 && endAt(at) < 0; }

bool AxisWidget::hover(const std::optional<QPointF> &at) {
    const bool hovered = at && contains(*at);
    const int end = hovered ? endAt(*at) : -1;
    if (hovered == m_hovered && end == m_hoveredEnd)
        return false;
    m_hovered = hovered;
    m_hoveredEnd = end;
    update();
    return true;
}

bool AxisWidget::eventFilter(QObject *object, QEvent *event) {
    if (event->type() == QEvent::FocusIn || event->type() == QEvent::FocusOut) {
        QMetaObject::invokeMethod(this, [this] { // when hasFocus() says so
            update();
            emit changed();
        }, Qt::QueuedConnection);
    }
    return QWidget::eventFilter(object, event);
}

void AxisWidget::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(interfaceScale(), interfaceScale());
    const auto colours = viewColours(palette());
    const QPointF middle(MIDDLE, MIDDLE);
    auto ground = colours.cube;
    ground.setAlphaF(m_hovered ? 0.85F : 0.55F);
    painter.setPen(QPen(m_hovered ? colours.hoverEdge : colours.cubeEdge, m_hovered ? 2.5 : 1.5));
    painter.setBrush(ground);
    painter.drawEllipse(middle, RADIUS, RADIUS);

    auto font = painter.font();
    font.setPixelSize(11);
    font.setBold(true);
    painter.setFont(font);
    for (const int end : farFirst()) {
        const auto &axis = colours.axes[std::size_t(end / 2)];
        const QPointF at = place(end);
        const double radius = radiusOf(end);
        auto line = axis.strong;
        if (!isPositive(end))
            line.setAlphaF(0.45F);
        painter.setPen(QPen(line, 2.4));
        painter.drawLine(middle, at);
        const bool hovered = end == m_hoveredEnd;
        painter.setPen(QPen(hovered ? colours.edge : axis.strong, hovered ? 2 : 1));
        painter.setBrush(isPositive(end) ? axis.strong : axis.pale);
        painter.drawEllipse(at, radius, radius);
        if (!isPositive(end))
            continue;
        painter.setPen(colours.axisLetter);
        painter.drawText(QRectF(at.x() - radius, at.y() - radius, 2 * radius, 2 * radius), Qt::AlignCenter, QString(QLatin1Char("XYZ"[end / 2])));
    }
    for (int end = 0; end < int(ENDS.size()); ++end) { // the focus over all, also of a ball that another one hides
        if (!m_balls[std::size_t(end)]->hasFocus())
            continue;
        painter.setBrush(Qt::NoBrush);
        for (const auto &[colour, width] : {std::pair(colours.background, 4.0), std::pair(colours.edge, 1.5)}) {
            painter.setPen(QPen(colour, width));
            painter.drawEllipse(place(end), radiusOf(end) + 2.5, radiusOf(end) + 2.5);
        }
    }
}

void AxisWidget::drawPicture(QPainter &painter, const QPalette &palette) {
    const auto colours = viewColours(palette);
    const QPointF middle(9, 12);
    const std::array<QPointF, 3> tips{{{16.5, 14.5}, {3.5, 17}, {9, 3.5}}};
    for (std::size_t axis = 0; axis < tips.size(); ++axis) {
        painter.setPen(QPen(colours.axes[axis].strong, 1.8, Qt::SolidLine, Qt::RoundCap));
        painter.setBrush(colours.axes[axis].strong);
        painter.drawLine(middle, tips[axis]);
        painter.drawEllipse(tips[axis], 1.9, 1.9);
    }
}
