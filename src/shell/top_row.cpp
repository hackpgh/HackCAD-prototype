#include "top_row.h"

#include "command_search.h"
#include "workspace_tabs.h"

#include <QStyle>

#include <algorithm>

TopRow::TopRow(WorkspaceTabs &tabs, QWidget &type, SearchField &search, QWidget *parent)
    : QHBoxLayout(parent), m_tabs(tabs), m_type(type), m_search(search) {
    addWidget(&tabs);
    addWidget(&type);
    addStretch(1);
    addWidget(&search, 4);
    addStretch(1);
}

// Asked of the widgets themselves, not of the layout's items: those keep the sizes from before a change of letters until the next
// round of events, and the window's least width must follow the letters at once (#172).
QSize TopRow::minimumSize() const {
    auto least = QHBoxLayout::minimumSize(); // for the height
    const auto margins = contentsMargins();
    least.setWidth(margins.left() + m_tabs.leastWidth() + spacing() + m_type.minimumSizeHint().expandedTo(m_type.minimumSize()).width() +
                   spacing() + m_search.iconWidth() + margins.right());
    return least;
}

void TopRow::setGeometry(const QRect &rect) {
    if (rect.width() >= QHBoxLayout::minimumSize().width()) {
        QHBoxLayout::setGeometry(rect);
        return;
    }
    QLayout::setGeometry(rect); // the stretches get nothing
    const auto inside = contentsRect();
    const int gap = spacing(), icon = m_search.iconWidth(), type = m_type.sizeHint().width();
    const int tabs = std::clamp(inside.width() - type - icon - 2 * gap, m_tabs.leastWidth(), m_tabs.sizeHint().width());
    int x = inside.left();
    const auto place = [&](QWidget &widget, int width) {
        const QRect at(x, inside.top(), width, inside.height());
        itemAt(indexOf(&widget))->setGeometry(QStyle::visualRect(parentWidget()->layoutDirection(), inside, at));
        x += width + gap;
    };
    place(m_tabs, tabs);
    place(m_type, type);
    place(m_search, icon);
}
