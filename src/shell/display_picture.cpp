#include "display_picture.h"

#include "interface_scale.h"
#include "numbered_measures.h"

#include <QPainter>
#include <QRectF>

#include <algorithm>
#include <cmath>

namespace {

// In units of the desktop at 100 %.
constexpr int WIDTH = 400, HEIGHT = 336;
constexpr double AROUND = 42; ///< Room for the measures beside the display.
constexpr double SIDE = 46;   ///< Room for the display from the side, below it.

// A usual display in mm, drawn in dashes until the real one is measured.
constexpr DisplayPicture::Readings USUAL = {121, 76, 8, 108, 65, 8.6, 4.1};

/** The measure and its number behind its end, as the distance itself may be shorter than the number is wide. */
void measureBeyond(NumberedMeasures &marks, const QPointF &from, const QPointF &to, int number, bool isNext) {
    const double length = std::hypot(to.x() - from.x(), to.y() - from.y());
    marks.measure(from, to, number, isNext, length > 0 ? 1 + 1.7 * marks.ring() / length : 1);
}

} // namespace

DisplayPicture::DisplayPicture(QWidget *parent) : QWidget(parent) { setScaledFixedSize(*this, {WIDTH, HEIGHT}); }

QSize DisplayPicture::sizeHint() const { return scaled(QSize(WIDTH, HEIGHT)); }

void DisplayPicture::showReadings(const Readings &readings, int next) {
    m_readings = readings;
    m_next = next;
    update();
}

void DisplayPicture::paintEvent(QPaintEvent * /*event*/) {
    QPainter painter(this);
    painter.fillRect(rect(), palette().color(QPalette::Base));
    painter.setRenderHint(QPainter::Antialiasing);
    NumberedMeasures marks(painter, *this);
    const auto isNext = [this](Reading reading) { return m_next == reading; };
    const auto isKnown = [this](auto... readings) { return (m_readings[readings].has_value() && ...); };
    const auto size = [this](Reading reading) {
        // What lacks follows the size of the module, so that a small display does not get the picture of a large one.
        const auto of = reading == Height || reading == PictureHeight || reading == Top ? Height : Width;
        const double module = m_readings[of].value_or(*USUAL[of]);
        const double usual = reading == Thickness ? *USUAL[Thickness] : *USUAL[reading] / *USUAL[of] * module;
        const double read = m_readings[reading].value_or(usual);
        return reading == Left || reading == Top || read > 0 ? read : usual;
    };

    const double around = scaled(AROUND), below = scaled(SIDE);
    const double scale = std::min((width() - 2 * around) / size(Width), (height() - 1.6 * around - below) / size(Height));
    const QRectF module((width() - size(Width) * scale) / 2, around, size(Width) * scale, size(Height) * scale);
    painter.setBrush(palette().color(QPalette::AlternateBase));
    painter.setPen(marks.pen(isKnown(Width, Height)));
    painter.drawRect(module);
    const QRectF lit(module.left() + size(Left) * scale, module.top() + size(Top) * scale, size(PictureWidth) * scale, size(PictureHeight) * scale);
    painter.setBrush(palette().color(QPalette::Base));
    painter.setPen(marks.pen(isKnown(PictureWidth, PictureHeight, Left, Top)));
    painter.drawRect(lit);

    const double away = around * 0.55;
    marks.measure({module.left(), module.top() - away}, {module.right(), module.top() - away}, Width + 1, isNext(Width));
    marks.measure({module.left() - away, module.bottom()}, {module.left() - away, module.top()}, Height + 1, isNext(Height));
    const double across = lit.top() + lit.height() * 0.62, down = lit.left() + lit.width() * 0.62;
    marks.measure({lit.left(), across}, {lit.right(), across}, PictureWidth + 1, isNext(PictureWidth), 0.3);
    marks.measure({down, lit.top()}, {down, lit.bottom()}, PictureHeight + 1, isNext(PictureHeight), 0.3);
    const double beside = lit.top() + lit.height() * 0.3, over = lit.left() + lit.width() * 0.3;
    measureBeyond(marks, {module.left(), beside}, {lit.left(), beside}, Left + 1, isNext(Left));
    measureBeyond(marks, {over, module.top()}, {over, lit.top()}, Top + 1, isNext(Top));

    const double thick = std::clamp(size(Thickness) * scale, scaled(3.0), scaled(24.0));
    const QRectF side(module.left(), module.bottom() + around / 2, module.width(), thick);
    painter.setBrush(palette().color(QPalette::AlternateBase));
    painter.setPen(marks.pen(isKnown(Thickness)));
    painter.drawRect(side);
    const double x = side.right() + scaled(9.0);
    painter.setPen(marks.leader(isNext(Thickness), 1.5));
    painter.drawLine(QPointF(x, side.top()), QPointF(x, side.bottom()));
    marks.badge({x + marks.ring() + scaled(6.0), side.center().y()}, Thickness + 1, isNext(Thickness));

    painter.setBrush(Qt::NoBrush);
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setPen(palette().color(QPalette::Mid));
    painter.drawRect(rect().adjusted(0, 0, -1, -1));
}
