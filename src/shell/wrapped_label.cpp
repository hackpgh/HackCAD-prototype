#include "wrapped_label.h"

#include <QEvent>
#include <QPainter>
#include <QPointF>
#include <QTextLayout>
#include <QTextOption>

#include <algorithm>

namespace {

constexpr int LAST_WORDS = 24; ///< So many letters stay at the end of a text that is shortened before them.

/** Breaks a text into lines, and within a word that is wider than a line. */
int breakLines(QTextLayout &layout, int width) {
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    layout.setTextOption(option);
    layout.setText(QString(layout.text()).replace(u'\n', QChar::LineSeparator)); // which is what ends a line in a layout
    layout.beginLayout();
    int count = 0;
    for (auto line = layout.createLine(); line.isValid(); line = layout.createLine(), ++count)
        line.setLineWidth(std::max(1, width));
    layout.endLayout();
    return std::max(1, count);
}

int linesOf(const QString &text, const QFont &font, int width) {
    QTextLayout layout(text, font);
    return breakLines(layout, width);
}

/** The first or the last letters of a text, without half of a letter that takes two places. */
QString firstOf(const QString &text, qsizetype count) {
    return text.left(count > 0 && text[count - 1].isHighSurrogate() ? count - 1 : count);
}
QString lastOf(const QString &text, qsizetype count) {
    return text.right(count > 0 && text[text.size() - count].isLowSurrogate() ? count - 1 : count);
}

} // namespace

WrappedLabel::WrappedLabel(Qt::TextElideMode leftOut, QWidget *parent) : QLabel(parent), m_leftOut(leftOut) {
    setTextFormat(Qt::PlainText);
    setWordWrap(true); // which also says that its height depends on its width
}

void WrappedLabel::showText(const QString &text) {
    setText(text);
    setAccessibleName(text);
    setHidden(text.isEmpty());
    fitLines();
    showTip();
}

void WrappedLabel::keepAllLines() {
    m_keepsLines = true;
    auto policy = sizePolicy();
    policy.setHeightForWidth(false); // its least height says it instead
    setSizePolicy(policy);
    fitLines();
}

void WrappedLabel::fitLines() {
    if (m_keepsLines)
        setMinimumHeight(heightForWidth(width()));
}

void WrappedLabel::setMostLines(int lines) {
    if (m_mostLines == lines)
        return;
    m_mostLines = lines;
    updateGeometry();
    update();
    showTip();
}

int WrappedLabel::heightForWidth(int width) const {
    const auto edges = contentsMargins();
    const int lines = std::min(m_mostLines, linesOf(text(), font(), width - edges.left() - edges.right()));
    return lines * fontMetrics().lineSpacing() + edges.top() + edges.bottom();
}

QSize WrappedLabel::sizeHint() const {
    const int width = std::max(minimumSizeHint().width(), contentsRect().width());
    return {width, heightForWidth(width)};
}

QSize WrappedLabel::minimumSizeHint() const { return {fontMetrics().horizontalAdvance(QStringLiteral("…")) * 4, fontMetrics().lineSpacing()}; }

QString WrappedLabel::shownIn(int width) const {
    const auto all = text();
    const auto fits = [&](const QString &text) { return linesOf(text, font(), width) <= m_mostLines; };
    if (fits(all))
        return all;
    auto last = m_leftOut == Qt::ElideRight ? 0 : std::min<qsizetype>(LAST_WORDS, all.size() / 3);
    while (true) {
        const auto end = QStringLiteral("…") + lastOf(all, last);
        qsizetype from = 0, to = all.size() - last; // the first letters fit for `from`, and not for `to`
        while (to - from > 1) {
            const auto middle = (from + to) / 2;
            (fits(firstOf(all, middle) + end) ? from : to) = middle;
        }
        if (last == 0 || from >= last) // more of the beginning than of the end
            return firstOf(all, from) + end;
        last /= 2;
    }
}

void WrappedLabel::showTip() {
    const auto tip = shownText() == text() ? QString() : text();
    if (tip != toolTip())
        setToolTip(tip);
}

void WrappedLabel::changeEvent(QEvent *event) {
    QLabel::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange) {
        updateGeometry();
        fitLines();
        showTip();
    }
}

void WrappedLabel::resizeEvent(QResizeEvent *event) {
    QLabel::resizeEvent(event);
    fitLines();
    showTip();
}

void WrappedLabel::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setPen(palette().color(foregroundRole()));
    const auto room = contentsRect();
    QTextLayout layout(shownIn(room.width()), font());
    const int lines = std::min(breakLines(layout, room.width()), m_mostLines), step = fontMetrics().lineSpacing();
    const double top = room.top() + std::max(0, room.height() - lines * step) / 2.0;
    for (int i = 0; i < std::min(lines, layout.lineCount()); ++i)
        layout.lineAt(i).draw(&painter, QPointF(room.left(), top + i * step));
}
