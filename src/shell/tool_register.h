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
#include <QString>
#include <QStringList>

#include <functional>

class QAction;

/**
 * The one place that knows the tools and which selections they can use. The toolbar, the menus and later the command search show the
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
        Face = FlatFace | RoundFace,
    };
    Q_DECLARE_FLAGS(Uses, Use)

    /** The tools of these types, for the selection in a project. All must live longer. */
    ToolRegister(Project &project, const ProjectTypes &types, Selection &selection, QObject *parent = nullptr);

    /** Adds a tool that is in no project type; it belongs to the group "Model" and comes last. */
    void add(const QString &id, const QString &name, Uses uses);
    /** Makes a tool work: `start` runs when it is chosen, `end` when it ends without a result, as with Esc. */
    void build(const QString &id, std::function<void()> start, std::function<void()> end);

    /** All tools of a group, in the order of the project type: a tool set, or "Model" when that is empty. */
    QStringList tools(const QString &set) const;
    /** Those of them that can use the selection, and the active one. */
    QStringList usableTools(const QString &set) const;
    /** The action that starts a tool, for any button or menu; null for an unknown one. */
    QAction *action(const QString &id) const;
    /** Why a tool cannot use the selection, as "Select an edge first"; empty when it can. */
    QString whyNot(const QString &id) const;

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

private:
    struct Tool {
        QString name;
        Uses uses;
        QAction *action = nullptr;
        std::function<void()> start, end;
    };

    void readTypes();
    void readSelection();
    void showTool(const QString &id);
    void toggle(const QString &id, bool on);
    bool canUse(const Tool &tool) const;

    Project &m_project;
    const ProjectTypes &m_types;
    QHash<QString, Tool> m_tools;
    QStringList m_added;
    Uses m_selected = Nothing; ///< Everything that is selected, or Nothing.
    QString m_active;
};

Q_DECLARE_OPERATORS_FOR_FLAGS(ToolRegister::Uses)
