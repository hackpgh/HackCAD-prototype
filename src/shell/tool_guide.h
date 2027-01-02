/**
 * @file
 * The help of each tool as data: its steps and the short form of its hint (A-HELP-1 K1). Which step is done, StepTracker finds out;
 * how it looks, StepCard does.
 */
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

/** One step of a tool: what to do, and how the tool shows that it is done (R-TYPE-013 C1). */
struct GuideStep {
    QString text; ///< At most 60 characters, without a stop.
    QString pick; ///< What WorkspaceMode::hasPicked() is asked; empty when the step is only about fields.
    QStringList rows; ///< The object names of the rows it is about, such as "SCR-MODEL-05.E2"; one that the member has set does.
};

/** The help of a tool. */
struct ToolGuide {
    QList<GuideStep> steps; ///< In their order; empty for a tool of one step.
    QString brief;          ///< The short hint of a tool of one step.
    QString end;            ///< The short hint when all steps are done.
};

/** The help of the tool with this ID, in the language of the window; empty for a tool without an entry. */
ToolGuide guideOf(const QString &tool);

/** The IDs of all tools with an entry. */
QStringList toolsWithGuide();
