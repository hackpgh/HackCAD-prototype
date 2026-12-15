#include "view_modes.h"

#include "picture_button.h"
#include "screen_part.h"

#include <QPainter>
#include <QPainterPath>

#include <utility>

namespace {

constexpr int SIDE = PictureButton::SIDE;

/** An open hand: four fingers, the thumb and the palm. */
void drawHand(QPainter &painter, const QColor &colour) {
    painter.setPen(QPen(colour, 2.2, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(6.2, 10), QPointF(6.2, 5.2));
    painter.drawLine(QPointF(9.1, 10), QPointF(9.1, 3.2));
    painter.drawLine(QPointF(12, 10), QPointF(12, 3.6));
    painter.drawLine(QPointF(14.9, 10), QPointF(14.9, 5.8));
    painter.drawLine(QPointF(6.4, 14), QPointF(3, 10.8));
    QPainterPath palm(QPointF(5.1, 9.5));
    palm.lineTo(16, 9.5);
    palm.lineTo(16, 13);
    palm.cubicTo(16, 16.4, 14, 18, 11, 18);
    palm.cubicTo(8, 18, 6.6, 16.6, 5.1, 14);
    palm.closeSubpath();
    painter.fillPath(palm, colour);
}

/** Two arrows that turn around the middle. */
void drawTurning(QPainter &painter, const QColor &colour, double width) {
    const double outline = width - 1.8; // of the halo around the arrows
    for (int i = 0; i < 2; ++i) {
        painter.setPen(QPen(colour, width, Qt::SolidLine, Qt::RoundCap));
        painter.setBrush(Qt::NoBrush);
        painter.drawArc(QRectF(4, 4, 12, 12), 25 * 16, 108 * 16);
        painter.setPen(outline > 0 ? QPen(colour, outline, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin) : QPen(Qt::NoPen));
        painter.setBrush(colour);
        painter.drawPolygon(QPolygonF{{12.4, 8.2}, {19.6, 8.2}, {16, 13}});
        painter.translate(SIDE, SIDE); // the other one, half a turn further
        painter.rotate(180);
    }
}

} // namespace

ViewModes::ViewModes(QWidget &view)
    : QObject(&view), m_pan(makeButton(view, ViewMode::Pan)), m_orbit(makeButton(view, ViewMode::Orbit)) {
    nameScreenPart(*m_pan, QLatin1StringView("SCR-SHELL-06.E9"), tr("Pan"));
    nameScreenPart(*m_orbit, QLatin1StringView("SCR-SHELL-06.E10"), tr("Orbit"));
    m_pan->setToolTip(tr("Drag with the left mouse button to move the view. Esc ends it."));
    m_orbit->setToolTip(tr("Drag with the left mouse button to turn the view. Esc ends it."));
}

QPushButton *ViewModes::makeButton(QWidget &view, ViewMode mode) {
    const auto hand = [](QPainter &painter, const QPalette &palette) { drawHand(painter, palette.color(QPalette::ButtonText)); };
    const auto arrows = [](QPainter &painter, const QPalette &palette) { drawTurning(painter, palette.color(QPalette::ButtonText), 1.8); };
    auto *button = mode == ViewMode::Pan ? new PictureButton(tr("Pan"), hand, &view) : new PictureButton(tr("Orbit"), arrows, &view);
    button->setCheckable(true);
    connect(button, &QPushButton::clicked, this, [this, mode](bool on) { set(on ? mode : ViewMode::Select); });
    return button;
}

void ViewModes::set(ViewMode mode) {
    const bool isNew = std::exchange(m_mode, mode) != mode;
    m_pan->setChecked(mode == ViewMode::Pan);
    m_orbit->setChecked(mode == ViewMode::Orbit);
    if (isNew)
        emit changed();
}

QCursor ViewModes::orbitCursor() {
    static const QPixmap arrows = [] {
        QPixmap picture(48, 48); // for a screen with twice the pixels
        picture.setDevicePixelRatio(2);
        picture.fill(Qt::transparent);
        QPainter painter(&picture);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.translate(2, 2);
        drawTurning(painter, Qt::white, 4.2); // seen on a dark model too
        drawTurning(painter, Qt::black, 1.8);
        return picture;
    }();
    return QCursor(arrows, 12, 12);
}
