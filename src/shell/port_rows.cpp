#include "port_rows.h"

#include "operation_panel_parts.h"
#include "stock_facts.h"

#include <QEvent>
#include <QJsonObject>
#include <QListWidget>
#include <QScopedValueRollback>

#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int PORT = Qt::UserRole, IS_NOTCH = Qt::UserRole + 1;
constexpr double NEARLY = 0.05; ///< Less than this is no distance that people can measure, in mm.

} // namespace

PortRows::PortRows(Project &project, const QString &name, QObject *parent) : QObject(parent), m_project(project), m_list(operation_panel::rowList(name, tr("Openings"))) {
    m_list->setToolTip(tr("Each ticked row is an opening. Point at a row to see where it is"));
    m_list->setMouseTracking(true);
    m_list->viewport()->installEventFilter(this);
    connect(m_list, &QListWidget::itemEntered, this, [this](const QListWidgetItem *item) {
        if (std::exchange(m_hovered, item->data(PORT).toString()) != m_hovered)
            emit pointedChanged();
    });
    connect(m_list, &QListWidget::currentRowChanged, this, [this] {
        if (!m_loads)
            emit pointedChanged();
    });
    connect(m_list, &QListWidget::itemChanged, this, [this](const QListWidgetItem *item) {
        if (m_loads)
            return;
        const bool isTicked = item->checkState() == Qt::Checked, isNotch = item->data(IS_NOTCH).toBool();
        auto &all = isNotch ? m_notches : m_off;
        all.removeAll(item->data(PORT).toString());
        if (isTicked == isNotch) // the one list holds what is ticked, the other what is not
            all << item->data(PORT).toString();
        emit edited();
    });
}

bool PortRows::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::Leave && !std::exchange(m_hovered, {}).isEmpty())
        emit pointedChanged();
    return QObject::eventFilter(watched, event);
}

void PortRows::load(const QStringList &off, const QStringList &notches) {
    m_off = off;
    m_notches = notches;
    show({});
}

QString PortRows::pointed() const {
    if (!m_hovered.isEmpty())
        return m_hovered;
    const auto *item = m_list->hasFocus() ? m_list->currentItem() : nullptr;
    return item ? item->data(PORT).toString() : QString();
}

QString PortRows::words(const QJsonObject &port) const {
    const auto name = port["name"_L1].toString(), state = port["state"_L1].toString();
    const double gap = port["gap"_L1].toDouble();
    if (state == "far"_L1)
        return tr("%1 is %2 from the wall").arg(name, lengthWords(m_project, gap));
    if (state == "unknown"_L1)
        return tr("%1: its height is not known").arg(name);
    if (state == "none"_L1)
        return tr("%1 faces no wall").arg(name);
    return gap < -NEARLY ? tr("%1 · reaches %2 into the wall", "a port, and a length").arg(name, lengthWords(m_project, -gap))
                         : tr("%1 · %2 × %3", "a port, and the width and height of its opening")
                               .arg(name, lengthWords(m_project, port["width"_L1].toDouble()), lengthWords(m_project, port["height"_L1].toDouble()));
}

void PortRows::show(const QJsonArray &ports) {
    if (ports == m_shown && m_list->count() > 0)
        return;
    m_shown = ports;
    const QScopedValueRollback loads(m_loads, true);
    const int row = m_list->currentRow();
    m_list->clear();
    const auto add = [this](const QString &text, const QString &id, bool isNotch, bool isTicked, bool mayTick) {
        auto *item = new QListWidgetItem(text, m_list);
        item->setData(PORT, id);
        item->setData(IS_NOTCH, isNotch);
        item->setFlags(mayTick ? item->flags() | Qt::ItemIsUserCheckable : item->flags() & ~Qt::ItemIsUserCheckable);
        item->setCheckState(isTicked ? Qt::Checked : Qt::Unchecked);
    };
    for (const auto &value : ports) {
        const auto port = value.toObject();
        const auto id = port["id"_L1].toString();
        const bool isOpening = port["state"_L1] == "opening"_L1, isOn = isOpening && port["on"_L1].toBool();
        add(words(port), id, false, isOn, isOpening);
        if (isOn && port["card"_L1].toBool())
            add(tr("Finger notch · %1", "under the row of a card socket").arg(port["name"_L1].toString()), id, true, port["notch"_L1].toBool(), true);
    }
    m_list->setCurrentRow(row);
    m_list->setVisible(m_list->count() > 0);
    operation_panel::fitRows(*m_list);
}
