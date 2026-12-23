/**
 * @file
 * Filaments and slots on the Print tab: the bodies in their print colours, and dragging a filament onto a body or a face (R-PRT-004,
 * R-PRT-005, SCR-PRINT-01.E2, E3, I2, I3, S5).
 */
#pragma once

#include "filament_panel.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include <QObject>
#include <QPoint>
#include <QPointer>
#include <QString>
#include <QTimer>

#include "renderer.h"

#include <optional>

class Project;
class ProjectTypes;
class Selection;
class Viewport;
class WorkspaceSwitch;

/**
 * On the Print tab of a project based on 3D printing, the view shows every body in the colour of its slot and every face with a slot of
 * its own in that one (R-PRT-004 C2), and the properties panel shows the filaments and the bodies (FilamentPanel). A filament dragged from
 * there onto a body puts the body on its slot; with Shift, onto a face, the face. The target is outlined while dragging. A right-click on
 * a body in the view opens the menu of the slots. Each choice is one command of the core, which undo takes back.
 */
class PrintColours : public QObject, public ViewLayer, public WorkspaceMode {
    Q_OBJECT
public:
    explicit PrintColours(const ModeHost &host);

    void draw(render::View &view, const ViewColours &colours) override;
    std::optional<QString> hint() const override;
    void projectStarted() override;

    FilamentPanel &panel() const { return *m_panel; }
    /** Whether the Print tab of a project based on 3D printing is shown, where this works. */
    bool isWorking() const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void refresh();
    void show();
    /** What a drop at a point of the view would colour: a body, or with Shift a face. */
    std::optional<render::Item> targetAt(const QPoint &at, bool face) const;
    void putOnSlot(const render::Item &target, int slot);
    void chooseFilament(int slot, const QString &material, const QString &colour);

    Project &m_project;
    Selection &m_selection;
    Viewport &m_viewport;
    const ProjectTypes &m_types;
    WorkspaceSwitch &m_workspaces;
    QPointer<FilamentPanel> m_panel;
    std::optional<render::Item> m_target; ///< Outlined while a filament is dragged over it.
    QTimer m_later{this};                 ///< Asks the core once for a row of changes.
};
