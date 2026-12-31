/**
 * @file
 * Design check of the electronics in the view: emergency stops (R-ELEC-035), batteries (R-ELEC-036), cables (R-ELEC-037), and the room
 * around modules with the holes for their ports (R-ELEC-023 C6 and C7).
 */
#pragma once

#include "apart_reader.h"
#include "module_check_panel.h"
#include "workspace_mode.h"

#include <QObject>

class BoardMode;
class Selection;

/** Takes the tool "design_check" while no board is open and the project has something that it looks at. It checks beside the window. */
class ModuleCheckMode : public QObject, public PanelMode {
    Q_OBJECT
public:
    ModuleCheckMode(const ModeHost &host, const BoardMode &boards);

    ModuleCheckPanel &panel() const { return *m_panel; }
    /** Whether a check runs. */
    bool isChecking() const { return m_reader.isRunning(); }
    bool isInUse() const override { return m_isOpen; }
    std::optional<QString> hint() const override;
    std::optional<QString> name() const override;
    std::optional<QString> properties() const override;
    void escape() override;

private:
    void open();
    void close();
    void check();
    void take(const QJsonObject &answer);
    void show(const QJsonObject &row);

    ModeHost m_host;
    ModuleCheckPanel *m_panel;
    bool m_isOpen = false, m_opened = false; ///< It opened the properties over a narrow window.
    bool m_changed = false;                  ///< Something changed while it checked, or since.
    ApartReader m_reader;                    ///< Last, so that it ends first.
};
