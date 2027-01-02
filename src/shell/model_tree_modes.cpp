/**
 * @file
 * The part of ModelTree for what the library put in: the chip with its mode, its travel, and the entries of its menu.
 */
#include "enclosure_panel.h"
#include "link_chip.h"
#include "model_tree.h"
#include "model_tree_rows.h"
#include "screen_part.h"
#include "sketch_links.h"

#include <QAction>
#include <QMenu>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>

using namespace tree_rows;

namespace {

QString modeName(const QString &mode, const ModelTree::Inserted &inserted) {
    if (mode == QLatin1String("reference"))
        return ModelTree::tr("Reference");
    if (mode == QLatin1String("mount"))
        return inserted.hasStandoffs ? ModelTree::tr("Part + standoffs") : ModelTree::tr("Part + mount");
    return mode == QLatin1String("footprint") ? ModelTree::tr("Footprint") : ModelTree::tr("Part");
}

/** What a mode means for the parts list and for exports, in the words of a menu entry (R-LIB-013 C4). */
QString modeEntry(const QString &mode, const ModelTree::Inserted &inserted) {
    if (mode == QLatin1String("reference"))
        return ModelTree::tr("Reference · not in the parts list, not exported");
    if (mode == QLatin1String("footprint"))
        return ModelTree::tr("Footprint · cuts its holes, in the parts list, not exported");
    if (mode == QLatin1String("mount"))
        return inserted.hasStandoffs ? ModelTree::tr("Part + standoffs · adds standoffs that hold it, in the parts list, not exported")
                                     : ModelTree::tr("Part + mount · cuts its holes and adds what holds it, in the parts list, not exported");
    return inserted.isBought ? ModelTree::tr("Part · in the parts list, not exported") : ModelTree::tr("Part · in the parts list and exported");
}

} // namespace

void ModelTree::showTravel(const QHash<QString, Travel> &travel) {
    if (travel == m_travel)
        return;
    m_travel = travel;
    markRows();
}

/** Puts the mode of an inserted library part into a chip at the end of its row, and "free" beside the name when it is joined to nothing (SCR-LIB-02 E8, S5). */
void ModelTree::markInserted(QTreeWidgetItem &row) {
    const auto id = row.data(0, FEATURE).toString();
    if (const auto link = linkOf(m_project, id))
        return m_tree->setItemWidget(&row, CHIP, m_links->chip(id, link));
    const auto inserted = m_inserted.constFind(id);
    if (inserted == m_inserted.constEnd()) {
        if (m_tree->itemWidget(&row, CHIP))
            m_tree->removeItemWidget(&row, CHIP);
        return;
    }
    const auto name = row.data(0, NAME).toString();
    row.setText(0, inserted->isFree ? tr("%1 · free").arg(name) : name);
    showChip(row, *inserted);
    if (const auto travel = m_travel.constFind(id); travel != m_travel.constEnd() && !travel->inside.isEmpty()) {
        const auto text = tr("In the travel box: %1").arg(travel->inside.join(QStringLiteral(", ")));
        row.setToolTip(0, text.toHtmlEscaped());
        row.setData(0, Qt::AccessibleDescriptionRole, text);
    }
    if (!inserted->newer.isEmpty())
        row.setToolTip(0, tr("Version %1 is in the library: Update in the menu of this row").arg(inserted->newer));
}

/** The chip with the mode, whose click opens the modes with what each one means. */
void ModelTree::showChip(QTreeWidgetItem &row, const Inserted &inserted) {
    auto *chip = qobject_cast<QToolButton *>(m_tree->itemWidget(&row, CHIP));
    if (!chip) {
        chip = new QToolButton;
        nameScreenPart(*chip, QLatin1StringView("SCR-LIB-02.E8"), tr("Insert as"));
        chip->setFocusPolicy(Qt::NoFocus); // the keys stay with the rows, whose menu has the same entries
        auto letters = chip->font();
        letters.setPointSizeF(letters.pointSizeF() * 0.85);
        chip->setFont(letters);
        connect(chip, &QToolButton::clicked, this, [this, chip, id = row.data(0, FEATURE).toString()] {
            auto *menu = modeMenu(id);
            menu->setAttribute(Qt::WA_DeleteOnClose);
            menu->popup(chip->mapToGlobal(chip->rect().bottomLeft()));
        });
        m_tree->setItemWidget(&row, CHIP, chip);
    }
    chip->setText(modeName(inserted.mode, inserted));
    chip->setAccessibleName(tr("Insert as: %1").arg(modeName(inserted.mode, inserted)));
    chip->setToolTip(tr("%1. Click to change it.").arg(modeEntry(inserted.mode, inserted)));
}

/** One entry for each mode that the part can have, the present one checked. */
void ModelTree::addModes(QMenu &menu, const QString &id, const Inserted &inserted) {
    for (const auto *mode : {"reference", "part", "footprint", "mount"}) {
        const auto chosen = QString::fromLatin1(mode);
        if (inserted.isMachine && chosen != QLatin1String("reference"))
            continue; // a machine is a Reference only (R-LIB-012 C1)
        if (chosen == QLatin1String("mount") && !inserted.hasMount)
            continue;
        auto *action = menu.addAction(modeEntry(chosen, inserted), this, [this, id, chosen, now = inserted.mode] {
            if (chosen != now)
                emit modeWanted(id, chosen);
        });
        action->setObjectName(QStringLiteral("insertAs-") + chosen);
        action->setCheckable(true);
        action->setChecked(chosen == inserted.mode);
    }
}

/** Travel envelope, and what is in it, for a machine (SCR-LIB-02 E9, R-LIB-012 C3, C4). */
void ModelTree::addTravel(QMenu &menu, const QString &id) {
    const auto travel = m_travel.constFind(id);
    if (travel == m_travel.constEnd())
        return;
    auto *envelope = menu.addAction(tr("Travel envelope"));
    envelope->setObjectName(QStringLiteral("travelEnvelope"));
    envelope->setCheckable(true);
    envelope->setChecked(travel->isShown);
    connect(envelope, &QAction::toggled, this, [this, id](bool shown) { emit travelWanted(id, shown); });
    if (!travel->inside.isEmpty())
        menu.addAction(tr("In the travel box: %1").arg(QString(travel->inside.join(QStringLiteral(", "))).replace(u'&', QStringLiteral("&&"))))->setEnabled(false);
}

/** Enclosure from board, for a row of a board, a module or a mounting plate (DLG-ELEC-03 I1). */
void ModelTree::addEnclosure(QMenu &menu, const QString &id) {
    const auto board = boardNear(m_project, caseBoards(m_project), id);
    if (!board.isEmpty())
        menu.addAction(tr("Enclosure from board"), this, [this, board] { QTimer::singleShot(0, this, [this, board] { emit enclosureWanted(board); }); })
            ->setObjectName(QStringLiteral("enclosureFromBoard"));
}

QMenu *ModelTree::modeMenu(const QString &id) {
    auto *menu = new QMenu(this);
    menu->setObjectName(QStringLiteral("modeMenu"));
    if (const auto inserted = m_inserted.constFind(id); inserted != m_inserted.constEnd())
        addModes(*menu, id, *inserted);
    addTravel(*menu, id);
    return menu;
}

/** Insert as: changes the mode of an inserted library part, with its cut and its line in the parts list (R-LIB-004 C3). */
void ModelTree::addModeMenu(QMenu &menu, const QString &id) {
    const auto inserted = m_inserted.constFind(id);
    if (inserted == m_inserted.constEnd())
        return;
    auto *modes = menu.addMenu(tr("Insert as"));
    modes->setObjectName(QStringLiteral("insertAs"));
    addModes(*modes, id, *inserted);
    addTravel(menu, id);
    // Never on its own: a newer version is offered, and the part keeps the one it has until it is chosen (R-LIB-007 C6).
    if (!inserted->newer.isEmpty())
        menu.addAction(tr("Update to version %1").arg(inserted->newer), this, [this, id] { emit updateWanted(id); })
            ->setObjectName(QStringLiteral("updatePart"));
}
