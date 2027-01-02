/**
 * @file
 * What the hint bar and the properties panel say when no other mode has a say: the active tool, or the selection of the model.
 */
#pragma once

#include "workspace_mode.h"

#include <QObject>
#include <QString>

#include <optional>

class Project;
class Selection;
class ToolRegister;

/**
 * The last word of the window (SCR-SHELL-02.E9, E10): the active tool and what it needs, or how to select, in the hint bar; the
 * features that are selected and the standard text in the properties. It joins last and stays last, so that every other mode, also
 * one that joins later, wins over it. A mode of a tool (Extrude, Hole and the like) speaks for its tool before this one does.
 */
class ModelSelectionMode : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    /** Joins the list of the host, at its end. */
    explicit ModelSelectionMode(const ModeHost &host);

    std::optional<QString> hint() const override;
    bool hintFades() const override; ///< What it says about a tool.
    std::optional<QString> name() const override;
    std::optional<QString> properties() const override;

private:
    const Project &m_project;
    const Selection &m_selection;
    const ToolRegister &m_tools;
    const WorkspaceModes &m_modes;
};
