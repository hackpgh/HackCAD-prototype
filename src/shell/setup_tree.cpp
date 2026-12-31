#include "setup_tree.h"

#include "bit_words.h"
#include "interface_scale.h"
#include "rebuild_state.h"
#include "translations.h"

#include <QContextMenuEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QSignalBlocker>
#include <QTreeWidgetItemIterator>

#include <algorithm>
#include <optional>
#include <utility>

namespace {

using namespace Qt::StringLiterals;

constexpr int ID = Qt::UserRole, IS_ON = Qt::UserRole + 1;

/** What an operation lacks, in words and as a mark; no mark for one that lacks nothing that the member can give it now. */
std::pair<QString, std::optional<StepMark::Kind>> stateOf(const CamOperation &operation) {
    switch (operation.state) {
    case OperationState::NeedsBit:
        return {SetupTree::tr("needs a bit"), StepMark::Kind::Check};
    case OperationState::Problem:
        return {operation.problem, StepMark::Kind::Failed};
    case OperationState::Off:
        return {SetupTree::tr("off"), StepMark::Kind::Off};
    case OperationState::Calculating:
        return {SetupTree::tr("calculating"), std::nullopt};
    case OperationState::Ready: {
        const auto ready = operation.time.isEmpty() ? SetupTree::tr("ready") : SetupTree::tr("ready, %1").arg(operation.time);
        if (operation.warnings.isEmpty() && operation.cannotReach.isEmpty())
            return {ready, std::nullopt};
        return {SetupTree::tr("%1, has a note").arg(ready), StepMark::Kind::Check};
    }
    case OperationState::NoToolpath:
        break;
    }
    return {SetupTree::tr("no toolpath yet"), std::nullopt};
}

QString titleOf(const CamSetup &setup) {
    const auto side = setup.isBottom ? SetupTree::tr("bottom") : SetupTree::tr("top");
    if (setup.flip == "x"_L1)
        return SetupTree::tr("Setup %1 · %2, flipped on X").arg(setup.name, side);
    if (setup.flip == "y"_L1)
        return SetupTree::tr("Setup %1 · %2, flipped on Y").arg(setup.name, side);
    return SetupTree::tr("Setup %1 · %2").arg(setup.name, side);
}

} // namespace

SetupTree::SetupTree(QWidget *parent) : QTreeWidget(parent) {
    setHeaderHidden(true);
    setColumnCount(1);
    setIndentation(scaled(14));
    setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
    showsWordsFrom(*this, WordsFrom::data);
    connect(this, &QTreeWidget::currentItemChanged, this, &SetupTree::setupChosen);
    setExpandsOnDoubleClick(false);
    connect(this, &QTreeWidget::itemDoubleClicked, this, [this](const QTreeWidgetItem *item) {
        if (item->parent())
            emit openWanted(idOf(item));
    });
}

QString SetupTree::idOf(const QTreeWidgetItem *item) { return item ? item->data(0, ID).toString() : QString(); }

void SetupTree::showSetups(const QList<CamSetup> &setups) {
    const auto before = idOf(currentItem());
    {
        const QSignalBlocker quiet(this);
        m_setups = setups;
        clear();
        for (const auto &setup : setups) {
            auto *row = new QTreeWidgetItem(this, {titleOf(setup)});
            row->setData(0, ID, setup.id);
            int number = 0;
            for (const auto &operation : setup.operations) {
                const auto [state, mark] = stateOf(operation);
                auto name = tr("%1 %2").arg(++number).arg(operation.name);
                if (operation.toolNumber > 0)
                    name = tr("%1 · T%2 %3").arg(name).arg(operation.toolNumber).arg(operation.toolName);
                auto *line = new QTreeWidgetItem(row, {tr("%1 · %2").arg(name, state)});
                line->setData(0, ID, operation.id);
                line->setData(0, IS_ON, operation.state != OperationState::Off);
                line->setData(0, Qt::AccessibleTextRole, tr("%1, %2").arg(operation.name, state));
                line->setToolTip(0, line->text(0)); // the list is narrow
                if (const auto *kind = cutKind(operation.type))
                    line->setToolTip(0, tr("%1\n%2\n%3").arg(kind->name, kind->line, line->text(0)));
                if (mark)
                    line->setIcon(0, markIcon(*mark));
                if (operation.id == before)
                    setCurrentItem(line);
            }
            if (setup.id == before)
                setCurrentItem(row);
        }
        expandAll();
        if (!currentItem() && topLevelItemCount() > 0)
            setCurrentItem(topLevelItem(0));
    }
    updateGeometry();
    emit setupChosen();
}

QString SetupTree::setup() const {
    const auto *item = currentItem();
    if (item && item->parent())
        item = item->parent();
    return idOf(item ? item : topLevelItem(0));
}

QString SetupTree::operation() const { return currentItem() && currentItem()->parent() ? idOf(currentItem()) : QString(); }

void SetupTree::choose(const QString &id) {
    for (QTreeWidgetItemIterator item(this); *item; ++item)
        if (idOf(*item) == id)
            return setCurrentItem(*item);
}

/** As high as its rows, up to a few; it scrolls then. */
QSize SetupTree::sizeHint() const {
    int rows = 0;
    for (const auto &setup : m_setups)
        rows += 1 + int(setup.operations.size());
    const int height = rows > 0 ? sizeHintForRow(0) : 0;
    return {scaled(180), std::min(rows, 14) * height + 2 * frameWidth() + scaled(4)};
}

void SetupTree::move(int by) {
    const auto *item = currentItem();
    if (!item || !item->parent())
        return;
    const int to = item->parent()->indexOfChild(const_cast<QTreeWidgetItem *>(item)) + by;
    if (to >= 0 && to < item->parent()->childCount())
        emit moveWanted(idOf(item), to);
}

void SetupTree::remove() {
    if (const auto *item = currentItem(); item && item->parent())
        emit deleteOperationWanted(idOf(item));
    else if (item && topLevelItemCount() > 1)
        emit deleteSetupWanted(idOf(item));
}

void SetupTree::keyPressEvent(QKeyEvent *event) {
    const bool isAlt = event->modifiers().testFlag(Qt::AltModifier);
    if (isAlt && (event->key() == Qt::Key_Up || event->key() == Qt::Key_Down))
        move(event->key() == Qt::Key_Up ? -1 : 1);
    else if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) && currentItem() && currentItem()->parent())
        emit openWanted(idOf(currentItem()));
    else if (event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace)
        remove();
    else
        QTreeWidget::keyPressEvent(event);
}

void SetupTree::contextMenuEvent(QContextMenuEvent *event) {
    const auto *item = event->reason() == QContextMenuEvent::Mouse ? itemAt(viewport()->mapFrom(this, event->pos())) : currentItem();
    if (!item)
        return;
    setCurrentItem(const_cast<QTreeWidgetItem *>(item));
    auto *menu = new QMenu(this);
    menu->setObjectName(u"setupMenu"_s);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    if (const auto *setup = item->parent()) {
        const int at = setup->indexOfChild(const_cast<QTreeWidgetItem *>(item));
        const bool isOn = item->data(0, IS_ON).toBool();
        menu->addAction(tr("Change cut…"), this, [this, id = idOf(item)] { emit openWanted(id); });
        menu->addAction(tr("Move up"), this, [this] { move(-1); })->setEnabled(at > 0);
        menu->addAction(tr("Move down"), this, [this] { move(1); })->setEnabled(at + 1 < setup->childCount());
        menu->addAction(isOn ? tr("Turn off") : tr("Turn on"), this, [this, id = idOf(item), isOn] { emit onWanted(id, !isOn); });
    } else {
        menu->addAction(tr("Change setup…"), this, [this, id = idOf(item)] { emit changeSetupWanted(id); });
        menu->addAction(tr("Export side as DXF…"), this, [this, id = idOf(item)] { emit exportWanted(id, u"dxf"_s); });
        menu->addAction(tr("Export side as SVG…"), this, [this, id = idOf(item)] { emit exportWanted(id, u"svg"_s); });
    }
    auto *removing = menu->addAction(tr("Delete"), this, &SetupTree::remove);
    if (!item->parent() && topLevelItemCount() < 2) {
        removing->setEnabled(false);
        removing->setToolTip(tr("A job has at least one setup"));
        menu->setToolTipsVisible(true);
    }
    menu->popup(event->globalPos());
}
