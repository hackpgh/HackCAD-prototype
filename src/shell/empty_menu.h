/**
 * @file
 * Empties a menu that one of its own entries may be rebuilding.
 */
#pragma once

#include <QAction>
#include <QMenu>

/** Takes all entries out and deletes them with the next events, not at once as QMenu::clear() does: Qt still uses one that was just clicked. */
inline void emptyMenu(QMenu &menu) {
    for (auto *old : menu.actions()) {
        menu.removeAction(old);
        old->deleteLater();
    }
}
