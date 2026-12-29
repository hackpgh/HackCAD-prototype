/**
 * @file
 * Make it move: from a part in Model straight to its joint (SCR-ASM-01.E7, R-ASM-006 C8).
 */
#pragma once

#include <QObject>
#include <QPointer>
#include <QPushButton>
#include <QString>

class AssemblyWork;
class MateMode;
class ModelTree;
class Project;
class Selection;
class SketchMode;
class ToolRegister;
class WorkspaceSwitch;
struct ModeHost;

/**
 * The button under the process of a chosen part, and the same in its menu. It goes to Assembly and opens the panel "Joint" with the part
 * as the one that moves. An assembly with nothing in it gets every part first, each where it stands in Model.
 */
class MakeItMove : public QObject {
    Q_OBJECT
public:
    /** Puts the button into the properties of the host. */
    MakeItMove(const ModeHost &host, AssemblyWork &work, MateMode &mates, QObject *parent);

    /** Does it for a part, or for the part of a body; false when it has no body yet or the core refuses. */
    bool start(const QString &id);
    /** The button. */
    QPushButton &button() const { return *m_button; }

private:
    void refresh();
    QString partOf(const QString &id) const;
    QString chosen() const;

    Project &m_project;
    Selection &m_selection;
    ToolRegister &m_tools;
    ModelTree &m_tree;
    WorkspaceSwitch &m_workspaces;
    SketchMode *m_sketch;
    AssemblyWork &m_work;
    MateMode &m_mates;
    QPointer<QPushButton> m_button;
};
