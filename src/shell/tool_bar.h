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
class ToolButton;

/**
 * Buttons in a row. Those that do not fit are in a menu "More ▾" at the end, in the same order. They may be in sections with
 * titles; then the menu has a menu for each section.
 */
class ToolStrip : public QWidget {
    Q_OBJECT
public:
    /** Tools that belong together; without a title they just follow the others. */
    struct Section {
        QString title;
        QList<QAction *> actions;
        bool operator==(const Section &) const = default;
    };

    /** An empty row. */
    explicit ToolStrip(QWidget *parent = nullptr);

    /**
     * Shows these actions; `active` stays visible, however narrow the row is. Those that are `marked` look as those that
     * are disabled: their names are in the grey of less important text, and nothing happens under the pointer. */
    void setTools(const QList<Section> &sections, QAction *active, const QList<QAction *> &marked = {});

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void arrange();
    void colourMenus();
    int widthOf(qsizetype index) const;
    int titleWidth(qsizetype index) const;
    QLabel *titleBefore(qsizetype index) const;

    QList<Section> m_sections;
    QList<QAction *> m_actions; ///< Of all sections.
    QList<QLabel *> m_titles;   ///< One for each section.
    QList<QMenu *> m_menus;
    QAction *m_active = nullptr;
    QList<ToolButton *> m_buttons;
    ToolButton *m_more;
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
    /** Shows all tools of the app by craft, or those of the project. */
    void setAll(bool all);
    /** The chosen tool set; empty for "Model". */
    const QString &set() const { return m_set; }

signals:
    /** set() is different. */
    void setChanged();

protected:
    void changeEvent(QEvent *event) override;

private:
    void useFont();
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
    bool m_hasTools = true, m_all = false;
};
