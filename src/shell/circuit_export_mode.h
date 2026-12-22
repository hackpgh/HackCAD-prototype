/**
 * @file
 * Export circuit (SCR-ELEC-01 E15, R-ELEC-002): saves the netlist and the proto-board layouts as a `.json` file for HackBench.
 */
#pragma once

#include "workspace_mode.h"

#include <QList>
#include <QObject>
#include <QString>

#include <functional>
#include <utility>

class QAction;

/**
 * "Export circuit…" in the File menu and "Export circuit" in the search, in an electronics project. Until the breadboard view has its
 * menu (S14a-5), the File menu holds it. It is grey, and says why, while the circuit has no parts.
 */
class CircuitExportMode : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    explicit CircuitExportMode(const ModeHost &host);

    QList<SearchEntry> searchEntries() const override;
    bool useEntry(const QString &id) override;
    QList<ModeMenuItem> menuItems() const override;

    /** What asks where to save the file, from now on; for tests. An empty path is Cancel. */
    void setAsk(std::function<QString()> ask) { m_ask = std::move(ask); }
    /** Asks where, and writes the file there; false when it was cancelled or failed, and then problem() says why it failed. */
    bool exportNow();
    /** Why the last export failed; empty when it did not. */
    const QString &problem() const { return m_problem; }

private:
    void follow();
    QString askFile() const;

    Project &m_project;
    Settings &m_settings;
    Viewport &m_viewport; ///< Its window holds the dialogs.
    std::function<QString()> m_ask;
    QAction *m_action;
    bool m_electronics = false;
    QString m_reason; ///< Why it cannot be used now; empty when it can.
    QString m_problem;
};
