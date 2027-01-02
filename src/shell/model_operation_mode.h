/**
 * @file
 * What the tools of the Model tab that add one step have in common: Extrude and Push-pull, Revolve, Sweep and Loft.
 */
#pragma once

#include "condition_row.h"
#include "scene.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include <QJsonObject>
#include <QObject>
#include <QString>

#include <functional>
#include <optional>

class ConditionRow;
class PreviewGhost;
namespace render {
class Body;
class Drawing;
}
class Project;
class QWidget;
class QLabel;
class QMessageBox;
class QTimer;
class Selection;
class StepEdit;
class ToolRegister;
class Viewport;

/**
 * A tool of the Model tab with a panel in the properties, which adds one step (A-UI-1 P2, P8). It turns the tool on and off, opens the
 * properties over a narrow window while something is picked and closes only what it opened, shows a ghost of the step from the first
 * valid input and renews it with every change (R-FEAT-009 C1), ignores Enter while the ghost is red (C6), sends the command and waits for the rebuild:
 * a step the core takes but cannot build is taken back and its reason stands in the panel; a step that could be built is said to
 * screen readers, ends the tool and is selected. What a tool picks in the 3D view, its panel and its command are its own. Every panel
 * ends with the Condition row (R-PRM-013 C1): a new step gets its condition in the same step of undo; for a step opened again the
 * condition changes the model at once, as the preview (C3), and Cancel takes it back.
 */
class ModelOperationMode : public QObject, public WorkspaceMode, public ViewLayer {
    Q_OBJECT
public:
    ~ModelOperationMode() override;

    /** Whether the tool is on. */
    bool isOn() const { return m_on; }
    /** What it said last to screen readers, as "Extrude 2 added, 12 mm" or "Revolve 1 added". */
    const QString &said() const { return m_said; }
    /**
     * Opens the panel again for a step of this type that the tool with this ID added, with its settings (R-HIST-013); false when the
     * panel cannot show them. OK or Back to latest then gives the step what the panel shows, as one change.
     */
    bool editStep(const QString &step, const QString &type, const QString &tool);
    /** The step whose panel is open again; empty while the tool adds one. */
    const QString &edited() const { return m_edited; }
    /** While a step that was opened again cannot be built: the question whether to keep the changes (R-HIST-013 C4). */
    QMessageBox *question() const { return m_question; }

    std::optional<QString> properties() const override;
    bool hintFades() const override { return isOn(); }
    std::optional<bool> hasPicked(const QString &what) const final { return isOn() ? hasOwnPick(what) : std::nullopt; }
    bool isChangingStep() const override { return isOn() && !m_edited.isEmpty(); }
    void projectStarted() override;
    void workspaceLeft() override;

protected:
    explicit ModelOperationMode(const ModeHost &host);

    /** hasPicked() while the tool is on. "picked" is all that it waits for; a tool whose picks are several steps answers for each. */
    virtual std::optional<bool> hasOwnPick(const QString &what) const;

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
    /** The part whose configurations the Condition row offers; for a tool whose command does not name its part. */
    void setConditionPart(const QString &part);
    /** Whether the step would be on with the condition that is chosen now (R-PRM-013 C3). */
    bool conditionIsMet() const;
    /** Adds the ghost to the picture. */
    void drawGhost(render::View &view, const ViewColours &colours) const;
    /**
     * Adds what a tool outlined in the view: the picks in the accent colour, and where the ghost failed in red, `failedWidth` pixels wide.
     * Nothing is added for a drawing with no lines.
     */
    void drawOutlines(render::View &view, const ViewColours &colours, render::Drawing &picked, render::Drawing &failed, double failedWidth) const;
    /**
     * What a tool does last when it shows: opens the properties over a narrow window when something is picked and lets `enter` put the
     * focus in its panel then, renews the ghost, tells screen readers and paints the view again.
     */
    void present(bool picked, const std::function<void()> &enter);
    /**
     * What a tool that outlines picks begins with: adds the ghost to the picture and returns the body of the scene it works on; nothing
     * while the tool is off or the body is not in the scene.
     */
    const render::Body *drawGhostOn(render::View &view, const ViewColours &colours, const QString &body) const;
    /** Draws the face that a step lies on, when there is one, as the only thing selected, and the ghost; false, with nothing drawn, while the tool is off. */
    bool drawOnFace(render::View &view, const ViewColours &colours, const std::optional<render::Item> &face) const;
    /** Whether the step lacks something: `missing` is not empty. Then `why`, when it is not null, says what. For command(). */
    static bool lacks(const QString &missing, QString *why);
    /** The ghost of the step. */
    const PreviewGhost &ghost() const { return *m_preview; }
    /** The name of a face as the commands take it, `{feature, path}`; nothing, with `why`, when it has no name, or is not flat and `flat`. */
    std::optional<QJsonObject> faceName(const render::Item &face, QString *why, bool flat = true) const;
    /** The face that a step lies on: its name, and on one that is not flat the place that was clicked. */
    struct Under {
        QJsonObject name;
        std::optional<render::Vec3> at;
    };
    /** The face that was clicked at this place, for a step that lies on it; nothing, with the reason in the panel, when it has no name. */
    std::optional<Under> faceUnder(const render::Item &face, const render::Vec3 &at);
    /** The step was added and built, just before the tool ends: what a tool still has to send about it. */
    virtual void added(const QString &step) { static_cast<void>(step); }
    /** Says that this tool opens steps of the type again, with editStep(), from the timeline or a face (StepEdit). */
    void opens(const QString &type, const QString &tool);
    /**
     * Puts the settings of a step that is opened again into the panel and what is picked: `step` is the view step_settings, with
     * type, part, settings and formulas. False when the panel cannot show them; the default.
     */
    virtual bool load(const QJsonObject &step) {
        static_cast<void>(step);
        return false;
    }
    /**
     * Opens the properties over a narrow window when something is picked. True when the first field of the panel is to take the keys:
     * it was opened now, or a pick left them in the view. Not while they are in this panel or in a field elsewhere.
     */
    bool openOver(bool picked);
    /** Takes the body that clickBody() hit. */
    virtual void useBody(const QString & /*body*/) {}
    /** What click() does in a tool that works on bodies: the one at `at` is used, and the tool shows what it has now. */
    bool clickBody(const QPointF &at);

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
    /** Reads the sketches of the project again; called while the tool is on and the features changed. Does nothing unless a tool reads sketches. */
    virtual void readSketches() {}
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
    void change();
    std::optional<Command> wanted();
    bool run(const QString &type, const QJsonObject &args, const QString &group = {});
    void conditionChanged();
    bool conditionDiffers() const;
    void waitFor(const QString &step);
    void stopWaiting();
    bool keysAreFree() const;
    void notChanged(const QString &step, const QString &reason);

    QWidget *m_panel = nullptr;
    PreviewGhost *m_preview;
    bool m_on = false;
    bool m_opened = false; ///< Whether it opened the properties over the view, which it then closes again.
    QString m_waiting;     ///< The step that was added, until the rebuild tells whether it could be built.
    QString m_said;
    std::function<bool(bool)> m_openProperties;
    StepEdit *m_hub;
    QString m_edited, m_editType; ///< The step opened again, and its type.
    QJsonObject m_loaded;         ///< What the panel showed of it when it opened: no change, no command.
    QMessageBox *m_question = nullptr;
    ConditionRow *m_condition = nullptr;
    QLabel *m_building = nullptr; ///< Says that the step is being built when that takes a while.
    QTimer *m_slow;               ///< Until it says so.
    QString m_conditionGroup; ///< One step of undo for the condition and the settings of a step opened again.
    std::optional<ConditionChoice> m_loadedCondition; ///< The condition of the step opened again when it opened.
    bool m_conditionSent = false, m_conditionKept = false;
};

/**
 * The overrides every tool that picks a body or a face in the 3D view declares in its public part: its hint, the ghost it draws and the
 * click it takes. A tool writes the macro once, so that its header lists only what is its own.
 */
#define MODEL_OPERATION_PUBLIC_OVERRIDES                                                                                                      \
    std::optional<QString> hint() const override;                                                                                             \
    bool hintIsNeeded() const override;                                                                                                       \
    void draw(render::View &view, const ViewColours &colours) override;                                                                       \
    bool click(const QPointF &at) override;

/** What a tool with several picks, or with messages in place of a hint, declares for its steps. */
#define MODEL_OPERATION_GUIDE_OVERRIDES                                                                                                       \
    bool hintFades() const override;                                                                                                          \
    std::optional<bool> hasOwnPick(const QString &what) const override;

/** The overrides every such tool declares in its private part: what ModelOperationMode asks of a tool that adds one step. */
#define MODEL_OPERATION_STEP_OVERRIDES                                                                                                        \
    void begin() override;                                                                                                                    \
    void forget() override;                                                                                                                   \
    void show() override;                                                                                                                     \
    void refuse(const QString &reason) override;                                                                                              \
    QString saying(const QString &name) const override;                                                                                       \
    bool readFields() override;                                                                                                               \
    std::optional<Command> command(QString *why) const override;
