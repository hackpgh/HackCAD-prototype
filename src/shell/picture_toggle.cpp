#include "picture_toggle.h"

#include "interface_scale.h"

#include <QPainter>
#include <QPainterPath>
#include <QStyleOptionToolButton>
#include <QStylePainter>

#include <algorithm>

namespace {

constexpr int SMALLEST = 24; ///< The side of the picture's button at 100 % at least (SCR-SHELL-05.A2).

} // namespace

PictureToggle::PictureToggle(QWidget *parent) : QToolButton(parent) {
    setAutoRaise(true);
    setToolButtonStyle(Qt::ToolButtonTextOnly); // the picture is drawn instead of the words, so the words keep their width
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
}

void PictureToggle::say(const QString &words, const QString &tip) {
    setText(words);
    setAccessibleName(words);
    m_tip = tip;
    useTip();
}

void PictureToggle::setCompact(bool compact) {
    if (m_compact == compact)
        return;
    m_compact = compact;
    useTip();
    updateGeometry();
    update();
}

/** Without its words on it, the tooltip begins with them. */
void PictureToggle::useTip() {
    if (!m_compact || m_tip.isEmpty()) {
        setToolTip(m_tip);
        return;
    }
    auto rest = m_tip;
    rest[0] = rest[0].toLower();
    setToolTip(tr("%1: %2").arg(text(), rest));
}

int PictureToggle::fullWidth() const { return QToolButton::sizeHint().width(); }

/** As narrow as a hit target may be, since it is compact for want of room; as high as the button with its words. */
QSize PictureToggle::compactSize() const { return {scaled(SMALLEST), std::max(scaled(SMALLEST), QToolButton::sizeHint().height())}; }

QSize PictureToggle::sizeHint() const { return m_compact ? compactSize() : QToolButton::sizeHint(); }

QSize PictureToggle::minimumSizeHint() const { return compactSize(); }

/** The button as the style draws it; without its words, a card with a picture on it in the colour of the words. */
void PictureToggle::paintEvent(QPaintEvent *event) {
    if (!m_compact) {
        QToolButton::paintEvent(event);
        return;
    }
    QStylePainter painter(this);
    QStyleOptionToolButton option;
    initStyleOption(&option);
    option.text.clear();
    painter.drawComplexControl(QStyle::CC_ToolButton, option);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto ink = palette().color(QPalette::ButtonText);
    // A card of 14 x 12 with a hill and a sun, in a square of 16 of the button's 24, larger with the button.
    const double unit = std::min(width(), height()) / double(SMALLEST), left = (width() - 16 * unit) / 2, top = (height() - 16 * unit) / 2;
    const auto at = [&](double x, double y) { return QPointF(left + x * unit, top + y * unit); };
    painter.setPen(QPen(ink, 1.2 * unit, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(QRectF(at(1, 2), at(15, 14)), 2 * unit, 2 * unit);
    QPainterPath hill(at(3, 12));
    hill.lineTo(at(7, 7));
    hill.lineTo(at(10, 10));
    hill.lineTo(at(11.5, 8.5));
    hill.lineTo(at(13, 12));
    hill.closeSubpath();
    auto shade = ink;
    shade.setAlpha(140);
    painter.setBrush(shade);
    painter.drawPath(hill);
    painter.drawEllipse(at(11, 5.5), 1.3 * unit, 1.3 * unit);
}
