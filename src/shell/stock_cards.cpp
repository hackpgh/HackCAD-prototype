#include "stock_cards.h"

#include "interface_scale.h"
#include "project.h"
#include "screen_part.h"
#include "stock_picture.h"
#include "translations.h"

#include <QAbstractScrollArea>
#include <QChar>
#include <QContextMenuEvent>
#include <QCoreApplication>
#include <QDrag>
#include <QKeyEvent>
#include <QMenu>
#include <QMimeData>
#include <QPainter>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStyledItemDelegate>
#include <QVBoxLayout>

#include <memory>

namespace {

constexpr int STOCK = Qt::UserRole;
const QString DRAGGED = QStringLiteral("application/x-hackcad-stock");

/** A stock is dragged within one HackCAD only, as each reads the library for itself. */
QByteArray thisProgram() { return QByteArray::number(QCoreApplication::applicationPid()) + ' '; }

/** Leaves room for the button under the picture and the two lines of a card. */
class CardDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        auto beside = option; // as wide as the shelf: a long size goes on a second line
        const int width = qobject_cast<const QAbstractScrollArea *>(option.widget)->viewport()->width();
        beside.rect = QRect(0, 0, width, option.rect.height() > 0 ? option.rect.height() : width);
        return {width, QStyledItemDelegate::sizeHint(beside, index).height() + rowOfButton()};
    }
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        auto whole = option;
        initStyleOption(&whole, index);
        const auto *style = whole.widget->style();
        style->drawPrimitive(QStyle::PE_PanelItemViewItem, &whole, painter, whole.widget); // behind the button too
        auto upper = option;
        upper.rect.adjust(0, 0, 0, -rowOfButton());
        QStyledItemDelegate::paint(painter, upper, index);
    }

private:
    static int rowOfButton() { return scaled(34); }
};

} // namespace

StockCards::StockCards(const Project &project, QWidget *parent) : QListWidget(parent), m_project(project) {
    nameScreenPart(*this, QLatin1StringView("SCR-WOOD-01.E1"), tr("Lumber and sheet goods"));
    showsWordsFrom(*this, WordsFrom::data);
    setItemDelegate(new CardDelegate(this));
    setWordWrap(true);
    setResizeMode(QListView::Adjust);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setDragEnabled(true);
    setDragDropMode(QAbstractItemView::DragOnly);
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    connect(this, &QListWidget::itemClicked, this, [this](const QListWidgetItem *card) { emit shownWanted(card->data(STOCK).toString()); });
    connect(this, &QListWidget::currentItemChanged, this, [this](const QListWidgetItem *card) {
        if (card)
            emit shownWanted(card->data(STOCK).toString());
    });
    connect(this, &QListWidget::itemDoubleClicked, this, [this](const QListWidgetItem *card) { emit useWanted(card->data(STOCK).toString()); });
    whenScaled(*this, [this] {
        setIconSize(scaled(QSize(56, 40)));
        showStocks(QList(m_stocks));
    });
}

void StockCards::showStocks(const QList<LibraryStock> &stocks) {
    const auto current = currentItem() ? currentItem()->data(STOCK).toString() : QString();
    const QSignalBlocker quiet(this);
    m_stocks = stocks;
    clear();
    for (const auto &stock : stocks)
        addCard(stock);
    if (auto *again = card(current))
        setCurrentItem(again);
}

void StockCards::addCard(const LibraryStock &stock) {
    const auto &texts = stock.texts(m_project);
    const auto line = actualLine(stock, texts);
    auto shown = texts; // on a narrow shelf the unit stays with its number
    if (stock.shelf() == QLatin1StringView("lumber"))
        shown.rest.replace(u' ', QChar::Nbsp);
    auto *card = new QListWidgetItem(stock.name + u'\n' + actualLine(stock, shown), this);
    card->setData(STOCK, stock.id);
    card->setData(Qt::AccessibleTextRole, tr("%1, %2").arg(stock.name, line));
    card->setToolTip(soldAs(stock, texts));
    card->setIcon(stockPicture(stock, iconSize(), devicePixelRatioF()));

    auto *over = new QWidget; // lets the mouse through to the card, but for the button
    over->setToolTip(card->toolTip());
    auto *layout = new QVBoxLayout(over);
    setScaledMargins(*layout, 8, 0, 8, 6);
    layout->addStretch(1);
    auto *use = new QPushButton(tr("Use this stock"));
    nameScreenPart(*use, QLatin1StringView("SCR-WOOD-01.E2"), tr("Use this stock: %1").arg(stock.name));
    use->setToolTip(tr("For the selected parts, or for the parts you draw next; Enter on the card does the same"));
    use->setFocusPolicy(Qt::NoFocus); // a card is one stop of the keyboard, where Enter is this button
    connect(use, &QPushButton::clicked, this, [this, id = stock.id] { emit useWanted(id); });
    layout->addWidget(use, 0, Qt::AlignLeft);
    setItemWidget(card, over);
}

QListWidgetItem *StockCards::card(const QString &id) const {
    for (int row = 0; row < count(); ++row)
        if (item(row)->data(STOCK).toString() == id)
            return item(row);
    return nullptr;
}

QMimeData *StockCards::dragData(const QString &id) {
    auto *data = new QMimeData;
    data->setData(DRAGGED, thisProgram() + id.toUtf8());
    return data;
}

QString StockCards::stockIn(const QMimeData &data) {
    const auto carried = data.data(DRAGGED);
    return carried.startsWith(thisProgram()) ? QString::fromUtf8(carried.mid(thisProgram().size())) : QString();
}

void StockCards::startDrag(Qt::DropActions) {
    const auto *card = currentItem();
    if (!card || m_project.isClosed())
        return;
    auto *drag = new QDrag(this);
    drag->setMimeData(dragData(card->data(STOCK).toString()));
    drag->setPixmap(card->icon().pixmap(iconSize(), devicePixelRatioF()));
    drag->exec(Qt::CopyAction);
}

void StockCards::keyPressEvent(QKeyEvent *event) {
    if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) && currentItem()) {
        emit useWanted(currentItem()->data(STOCK).toString());
        return;
    }
    QListWidget::keyPressEvent(event);
}

void StockCards::contextMenuEvent(QContextMenuEvent *event) {
    const bool byKey = event->reason() == QContextMenuEvent::Keyboard;
    const auto *card = byKey ? currentItem() : itemAt(viewport()->mapFromGlobal(event->globalPos()));
    if (!card)
        return;
    const auto id = card->data(STOCK).toString();
    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setObjectName(QStringLiteral("stockCardMenu"));
    menu->addAction(tr("Use this stock"), this, [this, id] { emit useWanted(id); });
    menu->addAction(tr("Set as project stock"), this, [this, id] { emit projectWanted(id); });
    menu->addAction(tr("Put at the origin"), this, [this, id] { emit placeWanted(id); });
    menu->popup(byKey ? viewport()->mapToGlobal(visualItemRect(card).center()) : event->globalPos());
}

void StockCards::showEvent(QShowEvent *event) {
    QListWidget::showEvent(event);
    emit sightChanged();
}

void StockCards::hideEvent(QHideEvent *event) {
    QListWidget::hideEvent(event);
    emit sightChanged();
}
