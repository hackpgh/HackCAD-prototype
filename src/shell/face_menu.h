/**
 * @file
 * Edit on a face of the model (R-HIST-015, SCR-MODEL-02 I4, SCR-MODEL-04 I1): the steps behind the face, to open one of them again.
 */
#pragma once

#include "view_layer.h"
#include "workspace_mode.h"

#include "scene.h"

#include <QMenu>
#include <QObject>
#include <QPointer>

#include <vector>

class SketchMode;
class StepEdit;

/**
 * A right-click on a face, while no tool is on and no sketch is open, shows a menu with Edit ▸ and the steps behind that face, the
 * newest first and its sketch last: "Fillet 2 — r_top". Pointing at an entry lights the faces that step made (C2); a click opens the
 * step again, with the banner when it is not the last one (C1, R-HIST-013). "Export for cutting…" below opens DLG-EXPORT-02 for the
 * face (I1); a face without steps has only that.
 */
class FaceMenu : public QObject, public ViewLayer {
    Q_OBJECT
public:
    FaceMenu(const ModeHost &host, StepEdit &edit);
    ~FaceMenu() override;

    /** Shows the menu for what is under this place of the view; false when it is no face. */
    bool showAt(const QPoint &at);
    /** Shows the menu for this face of a body at this place. */
    bool showFor(const render::Item &face, const QPoint &at);
    /** The menu that is open, for tests; nullptr when none is. */
    QMenu *menu() const { return m_menu; }
    /** The faces that are lit for the entry that is pointed at. */
    const std::vector<render::Item> &lit() const { return m_lit; }

    void draw(render::View &view, const ViewColours &colours) override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void addTurning(const render::Item &face);
    void addEnclosure(const render::Item &face);
    void light(std::vector<render::Item> faces);

    Project &m_project;
    ToolRegister &m_tools;
    WorkspaceModes &m_modes;
    Viewport &m_viewport;
    const SketchMode &m_sketch;
    StepEdit &m_edit;
    QPointer<QMenu> m_menu;
    std::vector<render::Item> m_lit;
};
