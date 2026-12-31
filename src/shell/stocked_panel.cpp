#include "stocked_panel.h"

#include "project.h"
#include "stock_facts.h"
#include "translations.h"
#include "value_field.h"
#include "wrapped_label.h"

#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

StockedPanel::StockedPanel(Project &project, QWidget *parent, bool sheet)
    : ToolPanel(parent), m_project(project), m_sheet(sheet), m_sizes(*this, project), m_fields(new QWidget(this)), m_form(formOf(*m_fields)),
      m_stock(new WrappedLabel), m_problem(new QLabel), m_shelf(new QPushButton(sheet ? tr("Show the sheets") : tr("Show the lumber"))) {}

QFormLayout &StockedPanel::addGroup(const QString &name, QLatin1StringView clause) {
    auto *group = new QWidget;
    group->setAccessibleName(name);
    m_form->addRow(group);
    m_parts.append({group, clause});
    return *formOf(*group);
}

void StockedPanel::addStock(QFormLayout &group) {
    m_stockGroup = &group;
    m_stock->setObjectName(u"stockToUse"_s);
    showsWordsFrom(*m_stock, WordsFrom::data);
    group.addRow(m_stock);
}

void StockedPanel::addFoot(QLatin1StringView prefix) {
    auto *layout = panelLayout(*this);
    addScrolled(*layout, m_fields);
    m_foot = operation_panel::addFoot(*layout); // so that a refusal is seen however far the fields are scrolled
    m_problem->setObjectName(prefix + u"Problem"_s);
    m_problem->setWordWrap(true);
    showsWordsFrom(*m_problem, WordsFrom::core);
    m_foot->addRow(m_problem);
    m_shelf->setObjectName(prefix + u"Shelf"_s);
    m_shelf->setToolTip(m_sheet ? tr("Opens the shelf Sheet goods, where Use this stock picks a sheet") : tr("Opens the shelf Lumber, where Use this stock picks a board"));
    m_foot->addRow(m_shelf);
    const auto buttons = addOkCancel(*layout, prefix);
    attachStatus(*this, *m_foot, *m_problem, nullptr, *buttons.ok);
    connect(buttons.ok, &QPushButton::clicked, this, &StockedPanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &StockedPanel::cancelled);
    nameParts(false);
}

void StockedPanel::showStep(bool isThere) {
    m_isThere = isThere;
    showRefusal({}, {});
}

void StockedPanel::showRefusal(const QString &problem, const QString &field) {
    refuse(problem);
    m_sizes.showUnfit(field);
    m_foot->setRowVisible(m_shelf, field == "stock"_L1);
    if (!m_stockGroup) // its part is made of nothing from the shelf
        return;
    const auto stocks = m_isThere ? ProjectStocks() : readStocks(m_project); // what is there keeps its own
    const auto *stock = stockFor(stocks, m_sheet);
    m_stock->showText(stock ? tr("Made from %1").arg(stock->name) : QString());
    m_stockGroup->setRowVisible(m_stock, stock != nullptr);
}

void StockedPanel::settle() {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->layout()->invalidate();
    m_form->invalidate();
    m_form->activate();
    for (const auto &[part, clause] : std::as_const(m_parts)) {
        part->layout()->invalidate();
        part->layout()->activate();
    }
}

void StockedPanel::nameParts(bool named) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(named ? QString(clause) : QString());
}

void StockedPanel::enter() { m_sizes.enterFirst(); }
