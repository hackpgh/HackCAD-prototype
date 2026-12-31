/**
 * @file
 * What the tools of the Assembly workspace that open a panel and pick in the view have in common: Gear pair, Belt drive and the motor at
 * the end of a rail.
 */
#pragma once

#include "ghosts.h"
#include "operation_panel_parts.h"
#include "panel_status.h"
#include "placement.h"
#include "tool_panel.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include <QColor>
#include <QJsonObject>
#include <QObject>
#include <QPointF>
#include <QString>

#include <functional>
#include <optional>

class AssemblyWork;
class Project;
class Viewport;

/** A panel of such a tool. */
class AssemblyToolPanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    using ToolPanel::ToolPanel;

    /** Puts the focus where somebody starts. */
    virtual void enter() = 0;
    /** Gives the parts their names of the design while the panel is open. */
    void nameParts(bool isNamed);

protected:
    operation_panel::NamedParts m_parts;
};

/**
 * Shows its panel in the properties and takes the clicks in the view while the panel is open. Nothing in the project changes before OK. It
 * works in the sub-assembly that was open when it began, and closes when another one is opened.
 */
class AssemblyTool : public QObject, public PanelMode, public ViewLayer {
    Q_OBJECT
public:
    /** Closes the panel without a change. */
    void close();
    /** Makes what the panel shows, and closes; false when it cannot be, which the panel then says. */
    virtual bool accept() = 0;
    bool isInUse() const override { return m_isInUse; }

    std::optional<QString> properties() const override;
    void escape() override { close(); }
    bool box(const render::Rectangle &, bool) override { return isShown(); }
    bool key(QKeyEvent &event) override;

signals:
    /** The panel opened or closed. */
    void openChanged();

protected:
    /** Puts the panel into the host; `work` must live longer. */
    AssemblyTool(const ModeHost &host, AssemblyWork &work, AssemblyToolPanel *panel, QObject *parent);

    /** The panel that it was made with. */
    AssemblyToolPanel &shownPanel() const { return m_shown; }
    /** Opens the panel, which is filled already. */
    void begin();
    /** Lets the core work out what is asked for now. */
    virtual void tryIt() = 0;
    /** The project changed under the panel, as by undo. */
    virtual void follow() = 0;
    /** Forgets what was picked, as the panel closes. */
    virtual void forget() = 0;
    /** Whether the core can be asked now; bodiesChanged() comes after a rebuild, and asks then. */
    bool canAsk() const;
    /** Runs the command of OK, without following the changes that it makes; the panel says why it cannot be. */
    bool run(const QString &type, const QJsonObject &args);
    /** `args` with the open sub-assembly as `into`; without it in the assembly itself. */
    QJsonObject inOpen(QJsonObject args) const;
    /** The axes of the open sub-assembly in the project. */
    render::Placement frame() const;
    /** Where a point of the view is on the level z = `height` of some axes. */
    std::optional<QPointF> onLevel(const QPointF &at, const render::Placement &axes, double height) const;
    /** Draws lines over everything else. */
    static void drawOver(render::View &view, const render::Lines &lines, const QColor &colour);

    Project &m_project;
    AssemblyWork &m_work;
    Viewport &m_view;

private:
    AssemblyToolPanel &m_shown;
    std::function<bool(bool)> m_openProperties;
    bool m_isInUse = false;
    bool m_opened = false; ///< Whether it opened the properties over a narrow window.
    QString m_place;       ///< The sub-assembly that was open.
};
