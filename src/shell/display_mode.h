/**
 * @file
 * How the bodies are drawn in the 3D view: shaded, shaded with edges, wireframe or x-ray (R-VIEW-007).
 */
#pragma once

#include "renderer.h"
#include "workspace_mode.h"

#include <QObject>

#include <array>

class QAction;
class QMenu;
class Viewport;
class WorkspaceSwitch;

/**
 * SCR-SHELL-06.E3: the menu under the last button of the row in the view, and the same choice in the View menu. Each workspace keeps
 * its own while the project is open; a project begins shaded with edges. Nothing of it is saved.
 */
class DisplayMode : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    explicit DisplayMode(const ModeHost &host);

    /** The menu that the button opens. */
    QMenu &menu() const { return *m_menu; }
    /** The action that chooses a display. */
    QAction &actionOf(render::Display display) const { return *m_actions.at(std::size_t(display)); }

    void projectStarted() override;

private:
    void open();
    void use(render::Display display);
    void show();

    Viewport &m_view;
    WorkspaceSwitch &m_workspaces;
    QMenu *m_menu;
    std::array<QAction *, 4> m_actions{};
    std::array<render::Display, 5> m_displays; ///< Of each workspace.
};
