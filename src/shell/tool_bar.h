/**
 * @file
 * The line of tools below the workspace tabs.
 */
#pragma once

#include "tool_register.h"

#include <QList>
#include <QString>
#include <QWidget>

class QButtonGroup;
class QHBoxLayout;
class QLabel;
class QMenu;
class QToolButton;

/** Buttons in a row. Those that do not fit are in a menu "More ▾" at the end, in the same order. */
class ToolStrip : public QWidget {
    Q_OBJECT
public:
    /** An empty row. */
    explicit ToolStrip(QWidget *parent = nullptr);

    /** Shows these actions; `active` stays visible, however narrow the row is. */
    void setTools(const QList<QAction *> &actions, QAction *active);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void arrange();

    QList<QAction *> m_actions;
    QAction *m_active = nullptr;
    QList<QToolButton *> m_buttons;
    QToolButton *m_more;
    QMenu *m_menu;
};

/** The context toolbar, SCR-SHELL-05: the switcher of the tool sets, and the tools that can use the selection. */
class ToolBar : public QWidget {
    Q_OBJECT
public:
    /** A toolbar for a project; everything given must live longer. */
    ToolBar(Project &project, const ProjectTypes &types, ToolRegister &tools, QWidget *parent = nullptr);

    /** Shows the tools, or for a workspace that has none yet its name. */
    void setWorkspace(const QString &name, bool hasTools);
    /** The chosen tool set; empty for "Model". */
    const QString &set() const { return m_set; }

signals:
    /** set() is different. */
    void setChanged();

private:
    void showSets();
    void showTools();
    void choose(const QString &set);

    Project &m_project;
    const ProjectTypes &m_types;
    ToolRegister &m_tools;
    QString m_set;
    QStringList m_shownSets;
    QWidget *m_switcher;
    QHBoxLayout *m_segments;
    QButtonGroup *m_group;
    ToolStrip *m_strip;
    QLabel *m_none;
    bool m_hasTools = true;
};
