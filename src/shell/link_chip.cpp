#include "link_chip.h"

#include "interface_scale.h"
#include "lock.h"
#include "theme.h"

#include <QFontMetrics>
#include <QPainter>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {
constexpr int BESIDE = 5, ABOVE = 1, GAP = 3; ///< In points, around the words, and between them and the padlock.
}

// trace: SCR-ELEC-04.E1, R-ELEC-020.C9
LinkChip::LinkChip(QWidget *parent) : QLabel(tr("Linked · KiCad"), parent) {
    setObjectName(u"linkedChip"_s);
    setAccessibleName(text());
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void LinkChip::showTip(const QString &tip) {
    setToolTip(tip.toHtmlEscaped().replace(u'\n', "<br>"_L1)); // a path can hold anything
    setAccessibleDescription(tip);
}

QSize LinkChip::sizeHint() const {
    const QFontMetrics letters(smallFont(font()));
    const auto lock = scaled(LOCK_SIZE);
    return {lock.width() + letters.horizontalAdvance(text()) + scaled(2 * BESIDE + GAP), std::max(lock.height(), letters.height()) + scaled(2 * ABOVE)};
}

void LinkChip::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setFont(smallFont(font()));
    const double line = scaled(1.0), corner = scaled(4.0);
    painter.setPen(QPen(linkColour(palette()), line));
    painter.setBrush(palette().color(QPalette::Base)); // so that the words can be read on a selected row too
    const QRect chip({0, (height() - sizeHint().height()) / 2}, sizeHint()); // a list gives it the whole width of a row
    painter.drawRoundedRect(QRectF(chip).adjusted(line / 2, line / 2, -line / 2, -line / 2), corner, corner);
    const auto inside = chip.adjusted(scaled(BESIDE), 0, -scaled(BESIDE), 0);
    const auto lock = scaled(LOCK_SIZE);
    lockIcon(*this).paint(&painter, QRect({inside.left(), (height() - lock.height()) / 2}, lock));
    painter.drawText(inside.adjusted(lock.width() + scaled(GAP), 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft, text());
}
