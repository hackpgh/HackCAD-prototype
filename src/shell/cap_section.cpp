#include "cap_section.h"

#include "interface_scale.h"

#include <QPainter>
#include <QPolygonF>

#include <algorithm>
#include <optional>

using namespace Qt::StringLiterals;

namespace {

constexpr QSize SHEET{246, 130};
constexpr double MARGIN = 10, BOARD = 1.6;
constexpr QRgb GROUND = 0xf7f8fa, LINE = 0x6b7278, WORDS = 0x212529, PLATE = 0xbfe3cb, CONTROL = 0x6a7078, CAP = 0xf1c27a, SHELL = 0x9cc3ee;

} // namespace

std::optional<double> CapStack::above() const { return control && height ? std::optional(*control + *height - outside) : std::nullopt; }

CapSection::CapSection(QWidget *parent) : QWidget(parent) {
    setObjectName(u"capSection"_s);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    whenScaled(*this, [this] {
        setMinimumWidth(scaled(SHEET.width() * 3 / 4));
        updateGeometry();
    });
}

QSize CapSection::sizeHint() const { return scaled(SHEET); }

void CapSection::show(const CapStack &stack, const QString &sizes) {
    setAccessibleName(tr("Section through the opening: %1").arg(sizes));
    if (stack == m_stack)
        return;
    m_stack = stack;
    update();
}

void CapSection::paintEvent(QPaintEvent * /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor(GROUND));
    const auto &all = m_stack;
    if (all.opening <= 0)
        return;
    const double control = all.control.value_or(0), end = control + all.height.value_or(0);
    const double top = std::max(all.outside, end), wide = 1.8 * std::max(all.opening, 6.0), room = scaled(MARGIN);
    const double scale = std::min((width() - 2 * room) / wide, (height() - 2 * room) / (top + BOARD));
    const double reach = (width() / 2.0 - room) / scale; // the plates run to the edges, so that their names stand beside the cap
    const auto x = [&](double at) { return width() / 2.0 + at * scale; };
    const auto y = [&](double at) { return height() - room - (at + BOARD) * scale; };
    painter.setPen(QPen(QColor(LINE), 1));
    const auto box = [&](QRgb fill, double half, double low, double high) {
        painter.setBrush(QColor(fill));
        painter.drawRect(QRectF(QPointF(x(-half), y(high)), QPointF(x(half), y(low))));
    };
    box(PLATE, reach, -BOARD, 0);
    if (all.control)
        box(CONTROL, std::min(all.size, 6.0) * 0.4, 0, control);
    if (all.height && *all.height > 0) {
        const double low = all.neck && all.thick ? std::max(control, end - *all.thick) : control;
        if (low > control)
            box(CAP, *all.neck / 2, control, low);
        box(CAP, all.size / 2, low, end);
    }
    painter.setBrush(QColor(SHELL));
    for (const double side : {-1.0, 1.0}) {
        const double edge = all.opening / 2, cut = std::min(all.chamfer, all.outside - all.inside);
        painter.drawPolygon(QPolygonF({{x(side * edge), y(all.inside)},
                                       {x(side * edge), y(all.outside - cut)},
                                       {x(side * (edge + cut)), y(all.outside)},
                                       {x(side * reach), y(all.outside)},
                                       {x(side * reach), y(all.inside)}}));
    }
    painter.setPen(QColor(WORDS));
    const auto write = [&](const QString &words, double low, double high, int how) {
        painter.drawText(QRectF(QPointF(x(-reach) + 3, y(high)), QPointF(x(reach) - 3, y(low))), how | Qt::AlignVCenter | Qt::TextDontClip | Qt::TextSingleLine, words);
    };
    write(tr("Shell"), all.inside, all.outside, Qt::AlignLeft);
    write(tr("Board"), -BOARD, 0, Qt::AlignRight);
}
