#include "bodies_button.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "settings.h"

#include <QFocusEvent>
#include <QPainter>
#include <QPolygonF>
#include <QToolTip>

namespace {

constexpr int SIDE = 24; // at 100 % (R-SKT-048 C1)

} // namespace

BodiesButton::BodiesButton(Settings &settings, QWidget *parent) : QAbstractButton(parent) {
    nameScreenPart(*this, QLatin1StringView("SCR-SKETCH-01.E13"), tr("Show bodies"));
    setCheckable(true);
    setFocusPolicy(Qt::TabFocus); // a click leaves the keys with the view
    setCursor(Qt::ArrowCursor);
    setScaledFixedSize(*this, {SIDE, SIDE});
    connect(this, &QAbstractButton::clicked, &settings, [&settings](bool on) { settings.setShowsBodiesInSketch(on); });
    connect(&settings, &Settings::bodiesInSketchChanged, this, [this, &settings] { showState(settings.showsBodiesInSketch()); });
    showState(settings.showsBodiesInSketch());
}

QSize BodiesButton::sizeHint() const { return scaled(QSize(SIDE, SIDE)); }

void BodiesButton::showState(bool shown) {
    setChecked(shown);
    const auto tip = shown ? tr("Hide bodies: see only the sketch") : tr("Show bodies: see the sketch on the model");
    if (QToolTip::isVisible() && QToolTip::text() == toolTip())
        QToolTip::hideText(); // the old words would stay until the pointer moves
    setToolTip(tip);
    update();
}

void BodiesButton::focusInEvent(QFocusEvent *event) {
    QAbstractButton::focusInEvent(event);
    if (event->reason() != Qt::TabFocusReason && event->reason() != Qt::BacktabFocusReason)
        return;
    // Under it, as with the pointer; after the key is let go, which would take a tooltip away.
    QMetaObject::invokeMethod(this, [this] {
        if (hasFocus())
            QToolTip::showText(mapToGlobal(QPoint(0, height() + scaled(4))), toolTip(), this);
    }, Qt::QueuedConnection);
}

/** A frame and a background when on, none when off; a box seen from above at a corner, its top lighter than its sides. */
void BodiesButton::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF inside = QRectF(rect()).adjusted(scaled(0.5), scaled(0.5), -scaled(0.5), -scaled(0.5));
    auto ink = palette().color(QPalette::ButtonText);
    if (isChecked()) {
        painter.setPen(QPen(palette().color(QPalette::Mid), scaled(1.0)));
        painter.setBrush(isDown() ? palette().color(QPalette::Highlight).darker(115) : palette().color(QPalette::Highlight));
        painter.drawRoundedRect(inside, scaled(3.0), scaled(3.0));
        ink = palette().color(QPalette::HighlightedText);
    } else if (isDown()) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(palette().color(QPalette::Button));
        painter.drawRoundedRect(inside, scaled(3.0), scaled(3.0));
    }
    if (hasFocus()) { // inside the frame, so that both are seen
        painter.setPen(QPen(isChecked() ? ink : palette().color(QPalette::Highlight), scaled(1.5)));
        painter.setBrush(Qt::NoBrush);
        const double by = scaled(2.0);
        painter.drawRoundedRect(inside.adjusted(by, by, -by, -by), scaled(2.0), scaled(2.0));
    }
    // The box in a square of 16 at 100 %: a hexagon of three faces.
    const double unit = scaled(1.0), left = (width() - 16 * unit) / 2, top = (height() - 16 * unit) / 2;
    const auto at = [&](double x, double y) { return QPointF(left + x * unit, top + y * unit); };
    const QPolygonF upper{at(8, 2), at(14, 5), at(8, 8), at(2, 5)}, front{at(2, 5), at(8, 8), at(8, 15), at(2, 12)},
        side{at(8, 8), at(14, 5), at(14, 12), at(8, 15)};
    const auto shade = [&](int alpha) {
        auto colour = ink;
        colour.setAlpha(alpha);
        return colour;
    };
    painter.setPen(QPen(ink, scaled(1.2), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(shade(90));
    painter.drawPolygon(upper);
    painter.setBrush(shade(170));
    painter.drawPolygon(front);
    painter.setBrush(shade(130));
    painter.drawPolygon(side);
}
