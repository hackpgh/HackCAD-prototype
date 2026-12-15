#include "view_modes.h"

#include "screen_part.h"

#include <QEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QStyleOptionButton>

#include <algorithm>
#include <utility>

namespace {

constexpr int SIDE = 20; // of the square in which the pictures are drawn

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

/** An empty picture for a screen with twice the pixels. */
QPixmap emptyPicture(int side) {
    QPixmap picture(side * 2, side * 2);
    picture.setDevicePixelRatio(2);
    picture.fill(Qt::transparent);
    return picture;
}

QIcon picture(ViewMode mode, const QColor &colour, int side) {
    auto picture = emptyPicture(side);
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(double(side) / SIDE, double(side) / SIDE);
    if (mode == ViewMode::Pan)
        drawHand(painter, colour);
    else
        drawTurning(painter, colour, 1.8);
    painter.end();
    return picture;
}

/** A button with its picture beside its name, filled while it is on. */
class ModeButton : public QPushButton {
public:
    ModeButton(const QString &text, ViewMode mode, QWidget *parent) : QPushButton(text, parent), m_mode(mode) {
        setCheckable(true);
        fitIcon();
    }

protected:
    void initStyleOption(QStyleOptionButton *option) const override {
        QPushButton::initStyleOption(option);
        if (isChecked()) {
            option->palette.setColor(QPalette::Button, option->palette.color(QPalette::Highlight).darker(125)); // Fusion makes it lighter
            option->palette.setColor(QPalette::ButtonText, option->palette.color(QPalette::HighlightedText));
        }
        option->icon = picture(m_mode, option->palette.color(QPalette::ButtonText), iconSize().width());
    }
    void changeEvent(QEvent *event) override {
        QPushButton::changeEvent(event);
        if (event->type() == QEvent::FontChange)
            fitIcon();
    }

private:
    void fitIcon() {
        const int side = std::max(16, fontMetrics().height());
        setIconSize({side, side});
        setIcon(picture(m_mode, Qt::black, side)); // for its room; initStyleOption() gives it the colour of the letters
    }

    ViewMode m_mode;
};

} // namespace

ViewModes::ViewModes(QWidget &view)
    : QObject(&view), m_pan(makeButton(view, ViewMode::Pan)), m_orbit(makeButton(view, ViewMode::Orbit)) {
    nameScreenPart(*m_pan, QLatin1StringView("SCR-SHELL-06.E9"), tr("Pan"));
    nameScreenPart(*m_orbit, QLatin1StringView("SCR-SHELL-06.E10"), tr("Orbit"));
    m_pan->setToolTip(tr("Drag with the left mouse button to move the view. Esc ends it."));
    m_orbit->setToolTip(tr("Drag with the left mouse button to turn the view. Esc ends it."));
}

QPushButton *ViewModes::makeButton(QWidget &view, ViewMode mode) {
    auto *button = new ModeButton(mode == ViewMode::Pan ? tr("Pan") : tr("Orbit"), mode, &view);
    button->setFocusPolicy(Qt::TabFocus); // a click leaves the keys with the viewport
    button->setAutoFillBackground(true);
    button->setCursor(Qt::ArrowCursor); // not that of the view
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
        auto picture = emptyPicture(24);
        QPainter painter(&picture);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.translate(2, 2);
        drawTurning(painter, Qt::white, 4.2); // seen on a dark model too
        drawTurning(painter, Qt::black, 1.8);
        return picture;
    }();
    return QCursor(arrows, 12, 12);
}
