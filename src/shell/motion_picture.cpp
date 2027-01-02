#include "motion_picture.h"

#include "interface_scale.h"

#include <QMouseEvent>
#include <QPainter>

#include <cmath>
#include <functional>
#include <numbers>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int WIDE = 84, HIGH = 44, GAP = 6; ///< One picture, and between two, at 100 %.
constexpr int TURN = 2200;                   ///< Milliseconds; twice is less than the five seconds after which motion should stop.

/** Draws the wheel, its spacer and the rail; `turned` from 0, where the wheel is off the rail, to 1, where it touches it. */
void drawSpacer(QPainter &painter, const QRectF &into, double turned, const QPalette &colours) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(into, colours.color(QPalette::Base));
    painter.setClipRect(into);
    const auto ink = colours.color(QPalette::Text), strong = colours.color(QPalette::Highlight);
    const double unit = into.height() / 44, radius = 13 * unit, rail = into.top() + 9 * unit;
    const double beside = 3.5 * unit; // larger than it is, as it could not be seen otherwise
    const double angle = (1 - turned) * std::numbers::pi;
    const QPointF turnsAbout(into.center().x(), rail + radius + beside); // the boss of the spacer, in the hole of the plate
    const QPointF middle = turnsAbout + beside * QPointF(std::sin(angle), -std::cos(angle));
    painter.setPen(QPen(ink, unit));
    painter.setBrush(colours.color(QPalette::Mid));
    painter.drawRect(QRectF(into.left() - unit, into.top() - unit, into.width() + 2 * unit, rail - into.top() + unit));
    painter.setBrush(colours.color(QPalette::Button));
    painter.drawEllipse(middle, radius, radius);
    QPolygonF spacer;
    for (int i = 0; i < 6; ++i) {
        const double at = angle + i * std::numbers::pi / 3;
        spacer << middle + 7 * unit * QPointF(std::sin(at), -std::cos(at));
    }
    painter.setPen(QPen(strong, 1.5 * unit));
    painter.setBrush(colours.color(QPalette::Base));
    painter.drawPolygon(spacer);
    painter.drawLine(middle + 3 * unit * QPointF(std::sin(angle), -std::cos(angle)), spacer.front()); // shows that it turns
    painter.setPen(QPen(ink, unit));
    painter.drawEllipse(middle, 2.5 * unit, 2.5 * unit);
    painter.restore();
}

} // namespace

// trace: R-APP-023.C1, R-APP-023.C3, R-APP-023.C4, SCR-HELP-01.S5, SCR-HELP-01.A2
MotionPicture::MotionPicture(std::function<bool()> wantsNoMotion) : m_wantsNoMotion(std::move(wantsNoMotion)) {
    setObjectName(u"spacerPicture"_s);
    setAccessibleName(tr("A wheel that comes closer to its rail while its spacer is turned"));
    setToolTip(tr("Click to play it again"));
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_turn.setDuration(TURN);
    m_turn.setStartValue(0.0);
    m_turn.setEndValue(1.0);
    m_turn.setLoopCount(2);
    m_turn.setEasingCurve(QEasingCurve::InOutSine);
    connect(&m_turn, &QVariantAnimation::valueChanged, this, qOverload<>(&QWidget::update));
    whenScaled(*this, [this] { updateGeometry(); });
}

QSize MotionPicture::sizeHint() const { return {m_isStill ? 2 * scaled(WIDE) + scaled(GAP) : scaled(WIDE), scaled(HIGH)}; }

void MotionPicture::play() {
    m_isStill = m_wantsNoMotion();
    setToolTip(m_isStill ? QString() : tr("Click to play it again"));
    updateGeometry();
    m_turn.stop();
    if (!m_isStill)
        m_turn.start();
    update();
}

void MotionPicture::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    play();
}

void MotionPicture::hideEvent(QHideEvent *event) {
    QWidget::hideEvent(event);
    m_turn.stop();
}

void MotionPicture::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton)
        play();
}

void MotionPicture::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    if (!m_isStill)
        return drawSpacer(painter, rect(), m_turn.currentValue().toDouble(), palette());
    const double wide = (width() - scaled(GAP)) / 2.0;
    drawSpacer(painter, {0, 0, wide, double(height())}, 0, palette());
    drawSpacer(painter, {width() - wide, 0, wide, double(height())}, 1, palette());
}
