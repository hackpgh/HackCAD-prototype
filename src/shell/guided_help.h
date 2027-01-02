/**
 * @file
 * What guided mode says about the active tool: its steps, and a hint that gets shorter as the member learns it (A-HELP-1).
 */
#pragma once

#include "tool_steps.h"

#include <QObject>
#include <QString>

#include <functional>

class Project;
class QBoxLayout;
class Settings;
class StepCard;
class ToolRegister;
class ToolUseCounter;
class WorkspaceMode;
class WorkspaceModes;
class QWidget;

/** Keeps the step card in the properties, and decides in which form the hint of a tool shows (FL-HELP-01). It sends no command. */
class GuidedHelp : public QObject {
    Q_OBJECT
public:
    /**
     * Puts the card into the layout of the properties, at `place`.
     * @param changed called when a step was ticked, so that the window asks for the hint again; everything given must live longer
     */
    GuidedHelp(Project &project, Settings &settings, ToolRegister &tools, const WorkspaceModes &modes, QWidget &properties, QBoxLayout &layout,
               int place, std::function<void()> changed, QObject *parent);

    /** Reads the state of the active tool, and shows its steps. */
    void refresh();
    /** What the hint bar says for this hint, full, short or nothing; `isNeeded` for one that the mode needs also with guided mode off. */
    QString hintOf(const WorkspaceMode &mode, const QString &hint, bool isNeeded, const QString &key) const;

private:
    bool isChangingStep() const;

    Settings &m_settings;
    const ToolRegister &m_tools;
    const WorkspaceModes &m_modes;
    ToolUseCounter *m_uses;
    StepTracker *m_steps;
    StepCard *m_card;
};

/** What is left of a hint after so many uses: the full one, the short one, or none (R-TYPE-014 C2). */
enum class HintForm { Full, Short, None };
HintForm hintFormAfter(int uses);
