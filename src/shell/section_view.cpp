#include "section_view.h"

#include "interface_scale.h"
#include "project.h"

#include <QPainter>
#include <QPen>
#include <QPointF>
#include <QRectF>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace {

using Qt::StringLiterals::operator""_s;

} // namespace

SectionView::SectionView(Project &project, QWidget *parent) : QWidget(parent), m_project(project) {
    setAccessibleName(tr("Section through the middle"));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

QSize SectionView::sizeHint() const { return scaled(QSize(220, 130)); }

void SectionView::cut(const render::Body *before, const std::vector<std::uint32_t> &opened, const render::Body *made, const QStringList &names) {
    m_section = {};
    if (before || made) {
        render::Bounds box = made ? made->bounds : before->bounds;
        if (before && made)
            box = {.low = {std::min(box.low.x, before->bounds.low.x), std::min(box.low.y, before->bounds.low.y), std::min(box.low.z, before->bounds.low.z)},
                   .high = {std::max(box.high.x, before->bounds.high.x), std::max(box.high.y, before->bounds.high.y),
                            std::max(box.high.z, before->bounds.high.z)}};
        const auto plane = render::middle_front(box);
        if (before)
            m_section = render::section(*before, plane, opened);
        if (made)
            render::join(m_section, render::section(*made, plane));
    }
    m_left.clear();
    m_callouts.clear();
    if (!isEmpty()) {
        const double middle = (m_section.low.x + m_section.high.x) / 2;
        for (const double x : render::crossings(m_section, (m_section.low.y + m_section.high.y) / 2))
            if (x < middle)
                m_left.push_back(x);
        const QString unit = m_project.units().id == QLatin1String("mm") ? u" mm"_s : u" in"_s;
        for (std::size_t k = 0; k + 1 < m_left.size() && k < std::size_t(names.size()); ++k)
            m_callouts.append(names[qsizetype(k)] + u' ' + m_project.show(m_left[k + 1] - m_left[k]).text + unit);
    }
    setAccessibleDescription(m_callouts.join(u", "_s));
    update();
}

/** The cut fitted into the widget, y up, and beside the left wall at mid height a label for each layer with a line to it. */
void SectionView::paintEvent(QPaintEvent *event) {
    static_cast<void>(event);
    if (isEmpty())
        return;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const double margin = scaled(6.0);
    const QRectF area = QRectF(rect()).adjusted(margin, margin, -margin, -margin);
    const double width = std::max(m_section.high.x - m_section.low.x, 1e-9), height = std::max(m_section.high.y - m_section.low.y, 1e-9);
    const double scale = std::min(area.width() / width, area.height() / height);
    const QPointF origin(area.center().x() - (m_section.low.x + width / 2) * scale, area.center().y() + (m_section.low.y + height / 2) * scale);
    const auto at = [&](double x, double y) { return QPointF(origin.x() + x * scale, origin.y() - y * scale); };
    painter.setPen(QPen(palette().color(QPalette::WindowText), scaled(1.5)));
    for (const auto &[from, to] : m_section.pieces)
        painter.drawLine(at(from.x, from.y), at(to.x, to.y));
    // The labels stand inside the hollow, one under the other, each with a line to the middle of its layer.
    const double middle = (m_section.low.y + m_section.high.y) / 2;
    const QColor accent = palette().color(QPalette::Highlight);
    const double line = fontMetrics().height();
    const double inside = m_left.empty() ? area.left() : at(m_left.back(), middle).x() + scaled(10.0);
    double top = at(0, middle).y() - line * double(m_callouts.size()) / 2;
    for (qsizetype k = 0; k < m_callouts.size(); ++k, top += line) {
        const QPointF layer = at((m_left[std::size_t(k)] + m_left[std::size_t(k) + 1]) / 2, middle);
        const QPointF label(inside, top + line / 2);
        painter.setPen(QPen(accent, scaled(1.0)));
        painter.drawLine(layer, label);
        painter.drawEllipse(layer, scaled(1.5), scaled(1.5));
        painter.setPen(palette().color(QPalette::WindowText));
        painter.drawText(QRectF(label.x() + scaled(2.0), top, area.right() - label.x(), line), Qt::AlignLeft | Qt::AlignVCenter, m_callouts[k]);
    }
}
