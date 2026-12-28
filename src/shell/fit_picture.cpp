#include "fit_picture.h"

#include "interface_scale.h"
#include "theme.h"

#include <QPainter>
#include <QRectF>

#include <algorithm>

FitPicture::FitPicture(QWidget *parent) : QWidget(parent) { setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed); }

void FitPicture::showPair(const Zone &hole, const Zone &shaft, const QString &words) {
    m_hole = hole;
    m_shaft = shaft;
    m_words = words;
    setAccessibleDescription(words);
    update();
}

QSize FitPicture::sizeHint() const { return {fontMetrics().averageCharWidth() * 30, scaled(110) + fontMetrics().height()}; }
QSize FitPicture::minimumSizeHint() const { return {fontMetrics().averageCharWidth() * 16, sizeHint().height()}; }

void FitPicture::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto colours = palette();
    const int line = fontMetrics().height();
    const QRectF picture(1, 1, width() - 2, height() - line - scaled(6));
    // Up is away from the axis: a larger hole ends higher, a larger shaft too.
    const double top = std::max(m_hole.upper, m_shaft.upper), bottom = std::min(m_hole.lower, m_shaft.lower);
    const double solid = picture.height() * 0.22, room = picture.height() - 2 * solid;
    const auto at = [&](double deviation) { return picture.top() + solid + (top - deviation) / std::max(top - bottom, 1e-9) * room; };
    const auto text = colours.color(QPalette::WindowText);
    const QColor wall(0xf7, 0xb9, 0x8b), shaft(0x9c, 0xc3, 0xee); // as in the picture of a printed fit
    const auto band = [&](double from, double to, const QColor &colour) {
        const QRectF place(picture.left(), at(from), picture.width(), at(to) - at(from));
        auto pale = colour;
        pale.setAlphaF(0.35F);
        painter.fillRect(place, pale);
        painter.fillRect(place, QBrush(colour, Qt::BDiagPattern));
    };
    painter.fillRect(QRectF(picture.topLeft(), QPointF(picture.right(), at(m_hole.upper))), wall);
    painter.fillRect(QRectF(QPointF(picture.left(), at(m_shaft.lower)), picture.bottomRight()), shaft);
    band(m_hole.upper, m_hole.lower, wall);
    band(m_shaft.upper, m_shaft.lower, shaft);
    if (m_shaft.upper > m_hole.lower) { // here the shaft can be larger than the hole
        const QRectF place(picture.left(), at(m_shaft.upper), picture.width(), at(m_hole.lower) - at(m_shaft.upper));
        painter.fillRect(place, QBrush(wrongColour(colours), Qt::DiagCrossPattern));
    }
    painter.setPen(QPen(text, 1));
    for (const double edge : {m_hole.upper, m_hole.lower, m_shaft.upper, m_shaft.lower})
        painter.drawLine(QPointF(picture.left(), at(edge)), QPointF(picture.right(), at(edge)));
    const QColor ink(0x20, 0x20, 0x20); // on the two pale colours, in every theme
    painter.setPen(ink);
    const QRectF above(picture.left() + scaled(6), picture.top(), picture.width(), solid), below(above.left(), picture.bottom() - solid, picture.width(), solid);
    painter.drawText(above, Qt::AlignLeft | Qt::AlignVCenter, tr("Hole"));
    painter.drawText(below, Qt::AlignLeft | Qt::AlignVCenter, tr("Shaft"));
    painter.setPen(text);
    painter.drawText(QRectF(0, picture.bottom() + scaled(2), width(), line + 2), Qt::AlignHCenter | Qt::AlignTop | Qt::TextSingleLine,
                     fontMetrics().elidedText(m_words, Qt::ElideRight, width()));
}
