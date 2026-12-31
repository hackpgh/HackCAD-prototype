#include "cut_list_page.h"

#include "cards.h"
#include "cut_tables.h"
#include "interface_scale.h"
#include "lumber_order_page.h"
#include "sheet_pdf.h"
#include "stock_cuts.h"
#include "theme.h"
#include "translations.h"

#include <QBrush>
#include <QJsonArray>
#include <QLabel>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

QStringList textsIn(const QJsonValue &value) {
    QStringList all;
    for (const auto &one : value.toArray())
        all << one.toString();
    return all;
}

QStringList bodiesOf(const QTableWidget &table, int row) {
    const auto *first = table.item(row, 0);
    return first ? first->data(Qt::UserRole).toStringList() : QStringList();
}

} // namespace

CutListPage::CutListPage(QWidget *parent)
    : QWidget(parent),
      m_table(CutTables::make(u"SCR-WOOD-08.E1"_s, tr("Cut list"), {tr("Part"), tr("Qty"), tr("Thickness"), tr("Width"), tr("Length"), tr("Grain"), tr("Notes")})),
      m_none(quietLabel(tr("No parts to cut yet · Cut a part from stock"))), m_notes(quietLabel({}, true)) {
    m_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_table->horizontalHeaderItem(5)->setToolTip(tr("The direction in which the fibres of the wood run. A part is strongest along it"));
    m_table->horizontalHeaderItem(6)->setToolTip(tr("What a joint adds to the part. It is in the length already"));
    m_none->setObjectName(u"nothingToCut"_s);
    m_none->setAlignment(Qt::AlignCenter);
    m_notes->setObjectName(u"notInCutList"_s);
    m_notes->setTextFormat(Qt::PlainText);
    m_notes->setWordWrap(true);
    showsWordsFrom(*m_notes, WordsFrom::data);
    auto *rows = new QVBoxLayout(this);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 4);
    rows->addWidget(m_table, 1);
    rows->addWidget(m_none, 1);
    rows->addWidget(m_notes);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &CutListPage::tellChosen);
    connect(m_table, &QTableWidget::cellClicked, this, &CutListPage::wantStock);
    connect(m_table, &QTableWidget::cellActivated, this, [this](int row) {
        if (m_table->hasFocus())
            wantStock(row);
    });
    fill();
}

void CutListPage::showList(const QJsonObject &list) {
    m_list = list;
    fill();
}

void CutListPage::showOrder(const QJsonObject &order) {
    m_order = order;
    fill();
}

QStringList CutListPage::notes() const {
    QStringList lines;
    if (const auto other = textsIn(m_list["madeOtherwise"_L1]); !other.isEmpty())
        lines << tr("Made another way, not listed: %1").arg(other.join(u", "_s));
    if (const auto unfinished = textsIn(m_list["unfinished"_L1]); !unfinished.isEmpty())
        lines << tr("Cannot be computed, not listed: %1").arg(unfinished.join(u", "_s));
    if (const auto left = textsIn(m_list["notPlaced"_L1]); !left.isEmpty())
        lines << tr("Not placed in Assembly, not listed: %1").arg(left.join(u", "_s));
    return lines;
}

// trace: R-WOOD-016.C2, C3, C5, R-WOOD-007.C3
void CutListPage::fill() {
    const QSignalBlocker quiet(m_table);
    const int scrolled = m_table->verticalScrollBar()->value();
    m_table->clearSpans();
    m_table->setRowCount(0);
    const auto orders = m_order["stocks"_L1].toArray();
    for (const auto &group : m_list["groups"_L1].toArray()) {
        const auto stock = group["stock"_L1];
        QStringList all;
        int heading = 0;
        if (stock.isObject()) {
            const auto order = std::ranges::find_if(orders, [&](const auto &one) { return one["stock"_L1]["id"_L1] == stock["id"_L1]; });
            const auto name = stock["name"_L1].toString();
            heading = CutTables::addHeading(*m_table, order == orders.end() ? name : tr("%1 · %2").arg(name, LumberOrderPage::toBuy(order->toObject())));
        } else {
            heading = CutTables::addHeading(*m_table, tr("Pick a stock"));
            m_table->item(heading, 0)->setForeground(QBrush(checkColour(palette())));
            m_table->item(heading, 0)->setToolTip(tr("These parts have no stock yet. Click to select them, then choose a stock in the library"));
        }
        for (const auto &row : group["rows"_L1].toArray()) {
            const auto shown = row["shown"_L1];
            const auto text = [&](QLatin1StringView side) { return shown[side]["text"_L1].toString(); };
            const auto exact = [&](QLatin1StringView side) { return shown[side]["exact"_L1].toString(); };
            const auto length = text("length"_L1), width = text("width"_L1), thickness = text("thickness"_L1);
            const auto number = CutTables::addRow(*m_table,
                                                  {row["name"_L1].toString(), QString::number(row["count"_L1].toInt()), thickness, width, length,
                                                   row["grain"_L1].toBool() ? grainWords(true, length, width) : tr("none"), row["note"_L1].toString()},
                                                  tr("Exactly %1 × %2 × %3").arg(exact("thickness"_L1), exact("width"_L1), exact("length"_L1)));
            const auto bodies = textsIn(row["bodies"_L1]);
            m_table->item(number, 0)->setData(Qt::UserRole, bodies);
            all << bodies;
        }
        if (!stock.isObject())
            m_table->item(heading, 0)->setData(Qt::UserRole, all);
    }
    const auto lines = notes();
    m_notes->setText(lines.join(u'\n'));
    m_notes->setVisible(!lines.isEmpty());
    m_table->setVisible(m_table->rowCount() > 0);
    m_none->setVisible(m_table->rowCount() == 0);
    markBodies(m_marked);
    m_table->verticalScrollBar()->setValue(scrolled); // a change of a size does not move the list
}

// trace: R-WOOD-016.C7
void CutListPage::markBodies(const QSet<QString> &bodies) {
    m_marked = bodies;
    const QSignalBlocker quiet(m_table);
    m_table->clearSelection();
    int first = -1;
    for (int row = 0; row < m_table->rowCount(); ++row) {
        const auto held = bodiesOf(*m_table, row);
        if (CutTables::isHeading(*m_table, row) || std::ranges::none_of(held, [&](const auto &body) { return bodies.contains(body); }))
            continue;
        m_table->setRangeSelected({row, 0, row, m_table->columnCount() - 1}, true);
        first = first < 0 ? row : first;
    }
    if (first >= 0)
        m_table->scrollToItem(m_table->item(first, 0));
    m_table->viewport()->update();
}

void CutListPage::tellChosen() {
    QStringList bodies;
    for (int row = 0; row < m_table->rowCount(); ++row)
        if (!CutTables::isHeading(*m_table, row) && m_table->item(row, 0)->isSelected())
            bodies << bodiesOf(*m_table, row);
    m_marked = QSet<QString>(bodies.begin(), bodies.end());
    emit bodiesChosen(bodies);
}

/** S3: only the heading of the parts without a stock holds bodies. */
void CutListPage::wantStock(int row) {
    if (CutTables::isHeading(*m_table, row))
        if (const auto bodies = bodiesOf(*m_table, row); !bodies.isEmpty())
            emit stockWanted(bodies);
}

QList<PaperPage> CutListPage::pages(const QString &project, bool onLetter) const {
    return CutTables::pages(*m_table, tr("%1 · cut list").arg(project), {0.27, 0.06, 0.11, 0.11, 0.11, 0.17, 0.17}, notes(), onLetter);
}
