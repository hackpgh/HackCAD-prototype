#include "fit_list.h"

#include "interface_scale.h"
#include "translations.h"

#include <QEvent>
#include <QJsonObject>
#include <QPainter>
#include <QResizeEvent>
#include <QSignalBlocker>
#include <QStyledItemDelegate>

namespace {

using namespace Qt::StringLiterals;

constexpr int HOLE = Qt::UserRole, SHAFT = Qt::UserRole + 1, USE = Qt::UserRole + 2, CHOSEN = Qt::UserRole + 3;

/** Two lines or more: the name with its codes in bold, and what the fit does, wrapped. */
class FitDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        const auto *list = qobject_cast<const QListWidget *>(option.widget);
        const int width = list ? list->viewport()->width() : option.rect.width();
        const auto place = QRect(0, 0, width, 10000).adjusted(margin(), margin(), -margin(), 0);
        const auto name = QFontMetrics(bold(option.font)).boundingRect(place, Qt::TextWordWrap, nameOf(index));
        const auto use = QFontMetrics(option.font).boundingRect(place, Qt::TextWordWrap, index.data(USE).toString());
        return {width, name.height() + use.height() + 2 * margin()};
    }
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        auto whole = option;
        initStyleOption(&whole, index);
        whole.widget->style()->drawPrimitive(QStyle::PE_PanelItemViewItem, &whole, painter, whole.widget);
        const auto group = whole.state.testFlag(QStyle::State_Active) ? QPalette::Active : QPalette::Inactive;
        const auto role = whole.state.testFlag(QStyle::State_Selected) ? QPalette::HighlightedText : QPalette::Text;
        painter->save();
        painter->setPen(whole.palette.color(group, role));
        auto place = whole.rect.adjusted(margin(), margin(), -margin(), 0);
        QRect used;
        painter->setFont(bold(whole.font));
        painter->drawText(place, Qt::TextWordWrap, nameOf(index), &used);
        place.setTop(used.bottom() + 1);
        painter->setFont(whole.font);
        painter->drawText(place, Qt::TextWordWrap, index.data(USE).toString());
        painter->restore();
    }

private:
    static int margin() { return scaled(6); }
    static QFont bold(QFont font) {
        font.setBold(true);
        return font;
    }
    /** With a tick when it is the chosen one, so that not only its colour says so. */
    static QString nameOf(const QModelIndex &index) { return (index.data(CHOSEN).toBool() ? u"✓ "_s : QString()) + index.data(Qt::DisplayRole).toString(); }
};

} // namespace

QJsonObject fit_words::limitsOf(const QJsonArray &codes, const QString &code) {
    for (const auto &one : codes)
        if (one.toObject()["code"_L1].toString() == code)
            return one.toObject();
    return {};
}

QString fit_words::span(const QJsonObject &limits) {
    return limits.isEmpty() ? QString() : FitList::tr("%1 to %2").arg(limits["smallest"_L1].toString(), limits["largest"_L1].toString());
}

QString fit_words::gapWords(const QJsonObject &gap) {
    const auto kind = gap["kind"_L1].toString();
    if (kind == "gap"_L1)
        return FitList::tr("gap %1").arg(span(gap));
    if (kind == "overlap"_L1)
        return FitList::tr("overlap %1").arg(span(gap));
    if (kind == "either"_L1)
        return FitList::tr("from %1 overlap to %2 gap").arg(gap["smallest"_L1].toString(), gap["largest"_L1].toString());
    return {};
}

FitList::FitList(QWidget *parent) : QListWidget(parent) {
    showsWordsFrom(*this, WordsFrom::data);
    setItemDelegate(new FitDelegate(this));
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(this, &QListWidget::currentItemChanged, this, [this](const QListWidgetItem *row) {
        if (row)
            emit picked(row->data(HOLE).toString(), row->data(SHAFT).toString());
    });
}

void FitList::showFits(const QJsonArray &fits, const QJsonArray &holes, const QJsonArray &shafts, const QString &source) {
    const QSignalBlocker quiet(this);
    if (count() != fits.size()) {
        clear();
        for (qsizetype i = 0; i < fits.size(); ++i)
            addItem(new QListWidgetItem);
    }
    for (int i = 0; i < count(); ++i) {
        const auto fit = fits.at(i).toObject();
        const auto hole = fit["hole"_L1].toString(), shaft = fit["shaft"_L1].toString(), use = fit["use"_L1].toString();
        auto *row = item(i);
        row->setData(HOLE, hole);
        row->setData(SHAFT, shaft);
        row->setText(QStringLiteral("%1 · %2/%3").arg(fit["name"_L1].toString(), hole, shaft));
        row->setData(USE, use);
        const auto limits = tr("hole %1, shaft %2, %3").arg(fit_words::span(fit_words::limitsOf(holes, hole)), fit_words::span(fit_words::limitsOf(shafts, shaft)),
                                                            fit_words::gapWords(fit["gap"_L1].toObject()));
        row->setData(Qt::AccessibleTextRole, tr("%1, %2/%3, %4, %5").arg(fit["name"_L1].toString(), hole, shaft, limits, use));
        row->setToolTip(limits + u'\n' + source);
    }
    updateGeometry();
}

void FitList::choose(const QString &hole, const QString &shaft) {
    const QSignalBlocker quiet(this);
    QListWidgetItem *chosen = nullptr;
    for (int i = 0; i < count(); ++i) {
        const bool is = item(i)->data(HOLE).toString() == hole && item(i)->data(SHAFT).toString() == shaft;
        item(i)->setData(CHOSEN, is);
        if (is)
            chosen = item(i);
    }
    setCurrentItem(chosen);
    if (!chosen)
        clearSelection();
}

int FitList::rowsHeight() const {
    int height = 2 * frameWidth();
    for (int i = 0; i < count(); ++i)
        height += sizeHintForRow(i);
    return height;
}

QSize FitList::sizeHint() const { return {fontMetrics().averageCharWidth() * 30, rowsHeight()}; }
QSize FitList::minimumSizeHint() const { return {fontMetrics().averageCharWidth() * 16, rowsHeight()}; }

void FitList::changeEvent(QEvent *event) {
    QListWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange)
        updateGeometry();
}

/** Narrower rows are higher. */
void FitList::resizeEvent(QResizeEvent *event) {
    QListWidget::resizeEvent(event);
    if (event->size().width() != event->oldSize().width()) {
        scheduleDelayedItemsLayout();
        updateGeometry();
    }
}
