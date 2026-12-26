/**
 * @file
 * Import in the window: its place in the menu and the search, files dropped on the view, and what references can do (R-XCH-006, -008).
 */
#pragma once

#include "import_dialog.h"
#include "imported_bodies.h"
#include "workspace_mode.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

#include <functional>
#include <utility>

class QAction;
class QMimeData;

/**
 * "Import…" in the File menu and "Import" in the search ask for a file and open DLG-EXPORT-04 for it; files dropped on the view open it
 * one after the other. In the tree a reference has a padlock, and Move… (DLG-EXPORT-05) and Hide in its menu.
 */
class ImportMode : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    /** Joins the list of the host; after StepEdit, which opens its steps. */
    explicit ImportMode(const ModeHost &host);

    QList<SearchEntry> searchEntries() const override;
    bool useEntry(const QString &id) override;
    QList<ModeMenuItem> menuItems() const override;
    bool eventFilter(QObject *watched, QEvent *event) override;

    /** What asks for the file, from now on, and what reads it; for tests. */
    void setWork(std::function<QString()> ask, ImportDialog::Read read) {
        m_ask = std::move(ask);
        m_read = std::move(read);
    }
    /** Asks for a file, and brings it in. */
    void open();
    /** Opens the dialog for this file. */
    void bringIn(const QString &path);
    /** What came from files. */
    ImportedBodies &bodies() { return m_bodies; }

private:
    QString askFile() const;
    QStringList filesIn(const QMimeData &data) const;
    void bringInNext();
    void showInTree();
    void showChosenReferences();
    bool move(const QString &step);

    Project &m_project;
    Settings &m_settings;
    Viewport &m_viewport;
    ModelTree &m_tree;
    std::function<void()> m_showModel;
    std::function<QString()> m_ask;
    ImportDialog::Read m_read = ImportDialog::systemRead();
    QAction *m_action;
    QStringList m_dropped; ///< Files that wait for their dialog.
    ImportedBodies m_bodies;
};
