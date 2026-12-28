#include "stock_list.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "translations.h"

#include <QEvent>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QScrollBar>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

namespace {

constexpr int EDGE = 8;      ///< Between the card and the sides of the view.
constexpr int MOST_ROWS = 6; ///< More of them scroll.

} // namespace

StockList::StockList(QWidget &view, bool needsWindow)
    : FloatingCard(view, needsWindow), m_heading(new QToolButton), m_table(new QTableWidget(0, 5)), m_none(new QLabel),
      m_takeAway(new QPushButton(tr("Take the board away"))) {
    nameScreenPart(*this, QLatin1StringView("SCR-WOOD-01.E5"), tr("Stock of the project"));
    m_heading->setObjectName(QStringLiteral("stockFold"));
    m_heading->setText(tr("Stock"));
    m_heading->setToolTip(tr("The boards and sheets this project uses. Click to fold the list or open it"));
    m_heading->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_heading->setAutoRaise(true);
    m_heading->setCheckable(true);
    m_heading->setChecked(true);
    nameScreenPart(*m_table, QLatin1StringView("stockTable"), tr("Stock of the project"));
    showsWordsFrom(*m_table, WordsFrom::data);
    m_table->setHorizontalHeaderLabels({tr("Name"), tr("Rough"), tr("Milled"), tr("Parts"), QString()});
    m_table->horizontalHeaderItem(1)->setToolTip(tr("The true size, as it is bought"));
    m_table->horizontalHeaderItem(2)->setToolTip(tr("The size after planing it flat; — when it is used as it is"));
    m_table->horizontalHeaderItem(3)->setToolTip(tr("How many parts are made of it"));
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setTabKeyNavigation(false);
    m_table->setShowGrid(false);
    m_table->setFrameShape(QFrame::NoFrame);
    m_table->setWordWrap(false);
    m_none->setObjectName(QStringLiteral("noStock"));
    m_none->setText(tr("No stock yet · Pick a board or sheet and click Use this stock"));
    m_none->setWordWrap(true);
    m_takeAway->setObjectName(QStringLiteral("takeBoardAway"));
    m_takeAway->setToolTip(tr("The board at the origin is only there to draw on; it is no part. The project still uses the stock"));

    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 8, 4, 8, 6);
    setScaledSpacing(*layout, 4);
    layout->addWidget(m_heading, 0, Qt::AlignLeft);
    layout->addWidget(m_table);
    layout->addWidget(m_none);
    layout->addWidget(m_takeAway, 0, Qt::AlignLeft);
    const auto choose = [this](int row) {
        if (const auto *item = m_table->item(row, 0))
            emit shownWanted(item->data(Qt::UserRole).toString());
    };
    connect(m_table, &QTableWidget::cellClicked, this, choose);
    connect(m_table, &QTableWidget::currentCellChanged, this, [this, choose](int row) {
        if (m_table->hasFocus())
            choose(row);
    });
    connect(m_takeAway, &QPushButton::clicked, this, &StockList::takeAwayWanted);
    connect(m_heading, &QToolButton::toggled, this, &StockList::fold);
    view.installEventFilter(this);
    whenScaled(*this, [this] { fit(); });
    hide();
    fold();
}

void StockList::showStocks(const ProjectStocks &stocks) {
    m_stocks = stocks;
    const QSignalBlocker quiet(m_table);
    const auto *chosen = m_table->currentItem() ? m_table->item(m_table->currentRow(), 0) : nullptr;
    const auto current = chosen ? chosen->data(Qt::UserRole).toString() : QString();
    m_table->setRowCount(0);
    for (const auto &stock : stocks.all) {
        const int row = m_table->rowCount();
        m_table->insertRow(row);
        QStringList marks;
        if (stock.id == stocks.project)
            marks << tr("✓ project stock");
        if (stock.id == stocks.next)
            marks << tr("parts drawn next");
        if (stock.id == stocks.laid)
            marks << tr("at the origin");
        if (stock.id == stocks.project) // the mark that lasts is the last one
            marks << marks.takeFirst();
        const auto milled = stock.milledKind.isEmpty() ? tr("—") : stock.milledKind == QLatin1StringView("square") ? tr("%1 square").arg(stock.milledText) : stock.milledText;
        const QStringList cells{stock.name, stock.rough.cross, milled, QString::number(stock.parts.size()), marks.join(tr(", "))};
        for (int column = 0; column < cells.size(); ++column) {
            auto *cell = new QTableWidgetItem(cells[column]);
            cell->setData(Qt::UserRole, stock.id);
            cell->setToolTip(stock.milledProblem.isEmpty() ? actualLine(stock, stock.rough) + (stock.rough.exact.isEmpty() ? QString() : u'\n' + stock.rough.exact)
                                                           : stock.milledProblem);
            m_table->setItem(row, column, cell);
        }
        if (stock.id == current)
            m_table->setCurrentCell(row, 0);
    }
    fold();
}

void StockList::fold() {
    const bool open = m_heading->isChecked();
    m_heading->setArrowType(open ? Qt::DownArrow : Qt::RightArrow);
    m_table->setVisible(open && !m_stocks.all.isEmpty());
    m_none->setVisible(open && m_stocks.all.isEmpty());
    m_takeAway->setVisible(open && !m_stocks.laid.isEmpty());
    fit();
}

/** As large as its rows, in the upper left corner of the view. */
void StockList::fit() {
    const auto *view = parentWidget();
    const int edge = scaled(EDGE), most = std::max(scaled(160), view->width() - 2 * edge);
    const int words = std::min(scaled(210), most - scaled(24));
    m_none->setFixedSize(words, m_none->heightForWidth(words));
    m_table->resizeColumnsToContents();
    m_table->resizeRowsToContents();
    int wide = 2, high = m_table->horizontalHeader()->sizeHint().height() + 2;
    for (int column = 0; column < m_table->columnCount(); ++column)
        wide += m_table->columnWidth(column);
    for (int row = 0; row < std::min(m_table->rowCount(), MOST_ROWS); ++row)
        high += m_table->rowHeight(row);
    if (m_table->rowCount() > MOST_ROWS)
        wide += m_table->verticalScrollBar()->sizeHint().width();
    const int room = most - scaled(16);
    if (wide > room)
        high += m_table->horizontalScrollBar()->sizeHint().height();
    m_table->setFixedSize(std::min(wide, room), high);
    layout()->activate();
    adjustSize();
    moveClearOfCorner({edge, edge}, edge);
}

void StockList::showEvent(QShowEvent *event) {
    FloatingCard::showEvent(event);
    fit();
}

/** Its words take another height when the letters change, which it hears of after it was scaled. */
bool StockList::event(QEvent *event) {
    const bool isHandled = FloatingCard::event(event);
    if (event->type() == QEvent::LayoutRequest && isVisible())
        fit();
    return isHandled;
}

bool StockList::eventFilter(QObject *watched, QEvent *event) {
    if (!isAroundIt(watched))
        return FloatingCard::eventFilter(watched, event);
    if ((event->type() == QEvent::Resize || event->type() == QEvent::Move) && isVisible())
        fit();
    return false;
}
