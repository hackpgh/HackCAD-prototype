/**
 * @file
 * What the tools have in common that ask a view of the project what their step would do, beside the window: Joinery, Cabinet, Drawers and
 * Panel from boards.
 */
#pragma once

#include "apart_reader.h"
#include "model_operation_mode.h"

#include <QJsonObject>
#include <QString>

class ToolPanel;

/**
 * A tool of the Model tab whose panel and ghost show the answer of a view (Project::queryApart()) that knows the step before it is made.
 * It asks again on every change, and once more when the project refused to answer as it was rebuilding. OK or Enter that comes before
 * the answer waits for it. Enter in the 3D view does what it does in the panel, so that values that are right need no other touch.
 */
class PreviewedMode : public ModelOperationMode {
    Q_OBJECT
public:
    /** The last answer of the view; empty while there is nothing to ask. */
    const QJsonObject &answer() const { return m_answer; }
    /** Whether the answer is for what the panel shows now. */
    bool isCurrent() const { return isOn() && !m_reader.isRunning() && !m_retry; }

    bool key(QKeyEvent &event) override;

protected:
    /** A tool that asks the view with this name. */
    PreviewedMode(const ModeHost &host, const QString &view);

    /** Lets OK, Cancel and every change of the panel work; call it after setUp() with the same panel. */
    void listen(ToolPanel &panel);
    /** Asks again too when something else changes the project, such as its stock. */
    void followProject();
    /** Asks what the step would do; call it on every change that the panel does not tell of. */
    void ask();
    /** Forgets the answer and the question; call it from begin() and forget(). */
    void forgetAnswer();

    /** What the view is asked; empty while something is missing. */
    virtual QJsonObject wish() const = 0;
    /** Shows an answer, which answer() has too; an empty one when there was nothing to ask. */
    virtual void take(const QJsonObject &answer) = 0;
    /** Takes the body that clickBody() hit. */
    virtual void useBody(const QString & /*body*/) {}
    /** What click() does in a tool that works on bodies: the one at `at` is used, and the tool shows what it has now. */
    bool clickBody(const QPointF &at);

private:
    void receive(const QJsonObject &answer);

    ToolPanel *m_asked = nullptr;
    QJsonObject m_answer;
    bool m_retry = false;   ///< The core refused to read, as it was rebuilding.
    bool m_commits = false; ///< Enter came before the answer.
    ApartReader m_reader;   ///< Last: it stops before the rest goes.
};

/** The overrides every PreviewedMode declares in its private part. */
#define PREVIEWED_MODE_OVERRIDES                                                                                                              \
    MODEL_OPERATION_STEP_OVERRIDES                                                                                                            \
    bool load(const QJsonObject &step) override;                                                                                              \
    QJsonObject wish() const override;                                                                                                        \
    void take(const QJsonObject &answer) override;
