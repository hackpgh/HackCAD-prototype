/**
 * @file
 * The tools, and what each of them can work on.
 */
#pragma once

#include "project.h"
#include "project_types.h"
#include "selection.h"

#include <QFlags>
#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>

#include <functional>

class QAction;

/**
 * The one place that knows the tools and which selections they can use. The toolbar, the menus and the command search show the
 * same actions, so a tool is enabled, named and explained alike everywhere.
 *
 * Every tool of the project types is listed, also those that no issue has built yet: these are disabled and say so. The
 * issue that builds one calls build().
 */
class ToolRegister : public QObject {
    Q_OBJECT
public:
    /** What a tool can work on. */
    enum Use {
        Nothing = 1, ///< It can start without a selection.
        FlatFace = 2,
        RoundFace = 4,
        Edge = 8,
        Vertex = 16,
        Body = 32,
        Sketch = 64, ///< A finished sketch, selected in the tree, the Sketches tab or the view (R-SKT-047).
        Face = FlatFace | RoundFace,
    };
    Q_DECLARE_FLAGS(Uses, Use)

    /** Keeps every tool from starting, for a reason that people are told; with an empty one they can start again. */
    void hold(const QString &why);
    /** Keeps one tool from starting, for a reason that people are told; with an empty one it can start again. */
    void holdOne(const QString &id, const QString &why);
    /** Why no tool can start now; empty when they can. */
    const QString &held() const { return m_held; }
    /** Lets a tool start also while the others are held, as Measure does in an open sketch (R-VIEW-012 C1), but without its key then. hold() still ends it. */
    void keepFree(const QString &id) { m_free.insert(id); }
    /** Lets a tool start in every workspace. All others are tools of Model, and modelWanted() comes before they start. */
    void worksAnywhere(const QString &id) { m_anywhere.insert(id); }

    /** Tools of one craft. */
    struct Group {
        QString name;
        QStringList tools;
    };

    /** The tools of these types, for the selection in a project. All must live longer. */
    ToolRegister(Project &project, const ProjectTypes &types, Selection &selection, QObject *parent = nullptr);

    /** Adds a tool that is in no project type; it belongs to the group "Model" and comes last. */
    void add(const QString &id, const QString &name, Uses uses);
    /**
     * Makes a tool work: `start` runs when it is chosen, `end` when it ends without a result, as with Esc. When they
     * use an `owner`, the tool is no longer built once that is deleted.
     */
    void build(const QString &id, std::function<void()> start, std::function<void()> end, const QObject *owner = nullptr);

    /** All tools of a group: a tool set in its order, or for "Model", when that is empty, the common tools and then the type's own. */
    QStringList tools(const QString &set) const;
    /** Those of them that can use the selection, and the active one. */
    QStringList usableTools(const QString &set) const;
    /** All tools of all types and tool sets, each once: the common tools and those of several crafts first, then those of each craft. */
    QList<Group> groups() const;
    /** The action that starts a tool, for any button or menu; null for an unknown one. */
    QAction *action(const QString &id) const;
    /** What a tool is called, whatever is selected; empty for an unknown one. */
    QString name(const QString &id) const { return m_tools.value(id).name; }
    /** Why a tool cannot use the selection, as "Select an edge first"; empty when it can. */
    QString whyNot(const QString &id) const;
    /** What has to be selected before the tool can do anything, as "Select an edge first"; empty when it needs nothing more. */
    QString needs(const QString &id) const;
    /** Whether somebody has built the tool. */
    bool isBuilt(const QString &id) const;
    /** Starts a tool that is built. A selection that it cannot use is dropped. */
    void start(const QString &id);

    /** The tool that is being used; empty when there is none. */
    const QString &active() const { return m_active; }

public slots:
    /** Ends the active tool without a result, as Esc does. */
    void endActive();

signals:
    /** Other tools can be used, or their names are different. */
    void changed();
    /** active() is different. */
    void activeChanged();
    /** A tool of Model is about to start, from wherever it was asked for. The window goes there first, as elsewhere a click is for something else. */
    void modelWanted();

private:
    struct Tool {
        QString name;
        Uses uses, asks; ///< As in ToolWords.
        QAction *action = nullptr;
        std::function<void()> start, end;
    };

    void forget(const QString &id);
    void readTypes();
    void readSelection();
    void showTool(const QString &id);
    QAction *makeAction(const QString &id);
    void toggle(const QString &id, bool on);
    bool canUse(const Tool &tool) const;
    /** Why the tool with this ID cannot start because the tools are held; empty when they are not, or it is kept free. */
    QString heldFor(const QString &id) const { return m_free.contains(id) || m_held.isEmpty() ? m_heldOnes.value(id) : m_held; }

    Project &m_project;
    const ProjectTypes &m_types;
    Selection &m_selection;
    QHash<QString, Tool> m_tools;
    QStringList m_added;
    QString m_held;
    QHash<QString, QString> m_heldOnes; ///< Why single tools cannot start.
    QSet<QString> m_free; ///< Tools that hold() does not keep from starting.
    QSet<QString> m_anywhere; ///< Tools that are not of Model alone.
    Uses m_selected = Nothing; ///< Everything that is selected, or Nothing.
    QString m_active;
};

Q_DECLARE_OPERATORS_FOR_FLAGS(ToolRegister::Uses)
