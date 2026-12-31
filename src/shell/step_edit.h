/**
 * @file
 * Editing an earlier step (R-HIST-013, SCR-MODEL-04): the amber banner over the view and who opens the panel of which step.
 */
#pragma once

#include "workspace_mode.h"

#include <QFrame>
#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QString>

#include <functional>

class ShortLabel;
class QPushButton;
class SketchMode;
class UsedByStrip;

/**
 * SCR-MODEL-04.E1: "Editing step 3 of 9 · Sketch 1" on an amber frame, with Back to latest (E2), the first control after the toolbar
 * in the order of Tab (A1).
 */
class EditBanner : public QFrame {
    Q_OBJECT
public:
    explicit EditBanner(QWidget *parent = nullptr);
    /** Shows the step that is open: its place among all steps of its part, suppressed ones too, and its name. */
    void showStep(int number, int count, const QString &name);
    QString text() const;
    QPushButton &back() const { return *m_back; }
    /** Puts a control before Back to latest, which comes after it in the order of Tab too. */
    void addControl(QWidget &control);

signals:
    void backWanted();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    ShortLabel *m_text;
    QPushButton *m_back;
};

/**
 * Opens a step of the history again, from a double-click in the timeline or Edit on a face (SCR-MODEL-02 I3, I4): a sketch opens as a
 * sketch, another step in the panel of its tool with its settings. While any step but the last one of its part is open, the banner
 * stands over the view and the step is amber in the timeline (R-HIST-013 C1, C2, C5); Back to latest finishes it as OK or Finish
 * sketch would (C3). The tools say which types they open (ModelOperationMode::opens).
 */
class StepEdit : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    /** Opens the panel of this step with its settings; false when the tool cannot. */
    using Opener = std::function<bool(const QString &step)>;

    /** Joins the list of the host, after SketchPart. */
    explicit StepEdit(const ModeHost &host);
    ~StepEdit() override;

    /** The tool that opens steps of this type. */
    void offer(const QString &type, Opener opener);
    /** Opens the step: a sketch as a sketch, another in its panel, and a step that no panel opens is selected and shown. */
    void edit(const QString &step);
    /** Opens the step as edit() does, with the focus in the Condition row of its panel (R-PRM-013 C2). */
    void onlyWhen(const QString &step);
    /** The panel of this step is open: shows the banner unless it is the last step; `back` is what Back to latest does. */
    void opened(const QString &step, std::function<void()> back);
    /** The step that was open is closed. */
    void closed();
    /** The step that is open; empty when none is. */
    const QString &edited() const { return m_edited; }
    EditBanner &banner() const { return *m_banner; }
    UsedByStrip &usedBy() const { return *m_usedBy; }

private:
    void sketchChanged();
    void openBehind(const QString &step);

    Project &m_project;
    Timeline &m_timeline;
    SketchMode *m_sketch;
    std::function<void()> m_showModel;
    EditBanner *m_banner;
    UsedByStrip *m_usedBy;
    QString m_behind; ///< The sketch that a chip of the Used by strip left, which opens again when the step's panel closes (R-HIST-014 C2).
    bool m_wantsLatest = false; ///< Back to latest was asked for, until the step closes: then the bar goes to the end too.
    QHash<QString, Opener> m_openers;
    QString m_edited;
    QString m_lastSketch; ///< The sketch that was open at the last change of the sketch mode.
    std::function<void()> m_back;
};

/** What a field of a panel shows for a setting of a step: the formula that was typed, else the value in the units of the project. */
QString settingText(const Project &project, const QJsonObject &settings, const QJsonObject &formulas, const QString &key);
