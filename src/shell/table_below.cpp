#include "table_below.h"

#include "cards.h"
#include "interface_scale.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QLabel>
#include <QTableWidget>

#include <utility>

TableBelow::TableBelow(const ModeHost &host, const QString &title, QTableWidget *table, QWidget *panel)
    : m_host(host), m_frame(new QFrame), m_panel(panel), m_total(new QLabel) {
    auto *column = new QVBoxLayout(m_frame);
    setScaledMargins(*column, 10, 6, 10, 6);
    setScaledSpacing(*column, 4);
    auto *head = new QHBoxLayout;
    head->addWidget(boldLabel(title));
    head->addStretch(1);
    head->addWidget(m_total);
    column->addLayout(head);
    column->addWidget(table);
    whenScaled(*table, [table] { table->setFixedHeight(scaled(170)); });
    host.aboveView.insertWidget(host.aboveView.indexOf(&host.viewport) + 1, m_frame);
    host.properties.insertWidget(host.properties.count() - 1, panel, 1); // above the free space
    m_frame->hide();
    panel->hide();
    // The panels over the view close when the window becomes narrow or wide, also with larger letters: this one comes back.
    host.onNarrowChanged([this] { m_opened = isShown() && m_host.openProperties(true); });
}

TableBelow::~TableBelow() {
    delete m_frame;
    delete m_panel;
}

bool TableBelow::isShown() const { return m_frame && !m_frame->isHidden(); }

void TableBelow::show() {
    if (isShown())
        return;
    m_frame->show();
    m_panel->show();
    m_opened = m_host.openProperties(true);
}

void TableBelow::hide() {
    if (!isShown())
        return;
    m_frame->hide();
    if (m_panel)
        m_panel->hide();
    if (std::exchange(m_opened, false))
        m_host.openProperties(false);
}
