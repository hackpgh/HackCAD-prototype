#include "page_preview.h"

#include "interface_scale.h"

#include <QPainter>
#include <QPalette>

#include <algorithm>

PagePreview::PagePreview() { setScaledMinimumSize(*this, {504, 396}); }

void PagePreview::setPages(const QList<PaperPage> &pages) {
    m_pages = pages;
    update();
}

void PagePreview::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.fillRect(rect(), palette().color(QPalette::Mid));
    if (m_pages.isEmpty())
        return;
    painter.setRenderHint(QPainter::Antialiasing);
    const auto columns = std::min<qsizetype>(2, m_pages.size()), rows = (m_pages.size() + columns - 1) / columns;
    const double around = scaled(10.0);
    const auto paper = m_pages.first().size;
    const auto perMm = std::max(0.01, std::min((width() - double(columns + 1) * around) / (double(columns) * paper.width()),
                                               (height() - double(rows + 1) * around) / (double(rows) * paper.height())));
    const auto page = paper * perMm;
    const double left = (width() - double(columns) * page.width() - double(columns - 1) * around) / 2;
    const double top = (height() - double(rows) * page.height() - double(rows - 1) * around) / 2;
    for (qsizetype i = 0; i < m_pages.size(); ++i) {
        painter.save();
        painter.translate(left + double(i % columns) * (page.width() + around), top + double(i / columns) * (page.height() + around));
        painter.fillRect(QRectF(QPointF(), page), Qt::white);
        // Drawn large and made smaller, so that each word breaks and ends where it does on paper.
        constexpr double FINE = 100;
        painter.scale(perMm / FINE, perMm / FINE);
        m_pages[i].draw(painter, FINE);
        painter.restore();
    }
}
