/**
 * @file
 * What the tools of the Model tab that add one step have in common: Extrude and Push-pull, Revolve, Sweep and Loft.
 */
#pragma once

#include "scene.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include <QJsonObject>
#include <QObject>
#include <QString>

#include <functional>
#include <optional>

class PreviewGhost;
class Project;
class QWidget;
class Selection;
class ToolRegister;
class Viewport;

/**
 * A tool of the Model tab with a panel in the properties, which adds one step (A-UI-1 P2, P8). It turns the tool on and off, opens the
 * properties over a narrow window while something is picked and closes only what it opened, shows a ghost of the step from the first
 * valid input and renews it with every change (R-FEAT-009 C1), ignores Enter while the ghost is red (C6), sends the command and waits for the rebuild:
 * a step the core takes but cannot build is taken back and its reason stands in the panel; a step that could be built is said to
 * screen readers, ends the tool and is selected. What a tool picks in the 3D view, its panel and its command are its own.
 */
class ModelOperationMode : public QObject, public WorkspaceMode, public ViewLayer {
    Q_OBJECT
public:
    ~ModelOperationMode() override;

    /** Whether the tool is on. */
    bool isOn() const { return m_on; }
    /** What it said last to screen readers, as "Extrude 2 added, 12 mm" or "Revolve 1 added". */
    const QString &said() const { return m_said; }

    std::optional<QString> properties() const override;
    void projectStarted() override;
    void workspaceLeft() override;

protected:
    explicit ModelOperationMode(const ModeHost &host);

    /**
     * Puts the panel into the properties, hidden, makes the tool with this ID work and puts the mode into the view. The constructor of
     * a tool calls it once its panel is built, then connects the panel and joins the list.
     */
    void setUp(const QString &tool, QWidget &panel, const ModeHost &host);
    /** Makes one more tool ID start and end this mode, as Chamfer does Fillet's: begin() tells them apart by the active tool. */
    void alsoBuild(const QString &tool);
    /** The part a body belongs to: the one with the step that started it; empty when there is none. */
    QString partOf(const QString &body) const;
    /** Whether a step may be added now: the tool is on, and no step it added waits for its rebuild. */
    bool mayAdd() const { return m_on && m_waiting.isEmpty(); }
    /** The command of the step: its type and its arguments. */
    struct Command {
        QString type;
        QJsonObject args;
    };
    /**
     * Adds the step, Enter or OK (I4): reads the fields and sends command(); a refusal of the core, or the reason of a red ghost, stands
     * in the panel. The rest follows the rebuild.
     */
    void commit();
    /** Asks for a ghost of the step as the values are now, or takes it away while there is no step to add. Call it on every change. */
    void preview();
    /** Adds the ghost to the picture. */
    void drawGhost(render::View &view, const ViewColours &colours) const;
    /** The ghost of the step. */
    const PreviewGhost &ghost() const { return *m_preview; }
    /** The name of a flat face as the commands take it, `{feature, path}`; nothing, with `why`, when it is not flat or has no name. */
    std::optional<QJsonObject> faceName(const render::Item &face, QString *why) const;
    /** The step was added and built, just before the tool ends: what a tool still has to send about it. */
    virtual void added(const QString &step) { static_cast<void>(step); }
    /** Opens the properties over a narrow window when something is picked; true when it did, so that the fields take the keys. */
    bool openOver(bool picked);

    /** Puts what was typed in the fields to use; false, with the focus on the field, when one has no value. */
    virtual bool readFields() = 0;
    /**
     * The step as the panel and the picks are now, with what is being typed (R-FEAT-009 C1); nothing while there is none, and then
     * `why` says what is missing when it is not null.
     */
    virtual std::optional<Command> command(QString *why) const = 0;
    /** The tool was turned on: clears the panel and what was picked, reads the sketches and shows. */
    virtual void begin() = 0;
    /** The tool was turned off and its panel hidden: forgets what was picked and what it draws. */
    virtual void forget() = 0;
    /** Says in the panel what is picked, and draws it. */
    virtual void show() = 0;
    /** Reads the sketches of the project again; called while the tool is on and the features changed. */
    virtual void readSketches() = 0;
    /** Puts the reason why the step cannot be added under the fields of the panel; empty takes it away. */
    virtual void refuse(const QString &reason) = 0;
    /** The step that was added could not be built and is taken back: says why. */
    virtual void notBuilt(const QString &reason) { refuse(reason); }
    /** What screen readers hear when the step with this name was added. */
    virtual QString saying(const QString &name) const = 0;

    Project &m_project;
    Selection &m_selection;
    ToolRegister &m_tools;
    Viewport &m_viewport;

private:
    void start();
    void end();
    void rebuilt();
    void finish(const QString &step);

    QWidget *m_panel = nullptr;
    PreviewGhost *m_preview;
    bool m_on = false;
    bool m_opened = false; ///< Whether it opened the properties over the view, which it then closes again.
    QString m_waiting;     ///< The step that was added, until the rebuild tells whether it could be built.
    QString m_said;
    std::function<bool(bool)> m_openProperties;
};
