/**
 * @file
 * The line of tools below the workspace tabs.
 */
#pragma once

#include "tool_register.h"
#include "window_watch.h"

#include <QFontMetrics>
#include <QList>
#include <QPointer>
#include <QString>
#include <QTimer>
#include <QWidget>

class QButtonGroup;
class PictureToggle;
class QToolButton;
class ToolCard;
class QHBoxLayout;
class QLabel;
class QMenu;
class GroupHeader;
class ToolButton;

/**
 * Buttons in a row. Those that do not fit are in a menu "More ▾" at the end, in the same order. They may be in sections with
 * titles; then each section has a header that shrinks and opens it, and the menu has a menu for each section. Headers are
 * always in the row, with shorter texts when it is very narrow.
 */
class ToolStrip : public QWidget {
    Q_OBJECT
public:
    /** Tools that belong together; without a title they just follow the others. One that is shrunk shows only its header. */
    struct Section {
        QString title;
        QList<QAction *> actions;
        bool shrunk = false;
    };

    /**
     * The property of an action with a menu whose button still does what the action does on a click: the menu opens from a small
     * arrow beside it, or when the button is held. Without it, a click opens the menu.
     */
    static constexpr const char *CLICK_TOO = "clickToo";

    /** An empty row. */
    explicit ToolStrip(QWidget *parent = nullptr);

    /**
     * Shows these actions; `active` stays visible, however narrow the row is. Those that are `marked` look as those that
     * are disabled: their names are in the grey of less important text, and nothing happens under the pointer. */
    void setTools(const QList<Section> &sections, QAction *active, const QList<QAction *> &marked = {});

    /** Shows the tools as cards with pictures, SCR-SHELL-05.E3, or by their names, E4. */
    void setCards(bool cards);
    /** Whether the tools show as cards. */
    bool hasCards() const { return m_cards; }
    /** The card of the tool the pointer rests on while the tools show by their names; null before the first. */
    ToolCard *hoverCard() const { return m_card; }
    /** The tools that are in the row, not in "More ▾". */
    QList<QAction *> shownActions() const;

    /** How long the pointer rests on a button before its card shows, in ms. */
    static constexpr int REST_MS = 500;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    /** Somebody wants to open or shrink a section; with `alone` it should be the only open one. */
    void toggled(const QString &title, bool alone);
    /** Other tools may be in the row. */
    void arranged();

protected:
    bool eventFilter(QObject *object, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    /** A button of the row. */
    struct Tool {
        QAction *action;
        ToolButton *button;
        qsizetype section;
    };

    void makeButtons();
    void arrange();
    void fillMenu(qsizetype fit);
    void colourMenus();
    bool isOpen(const Tool &tool) const { return !m_sections[tool.section].shrunk; }
    int widthOfTools(qsizetype fit) const;
    int widthOfHeaders(int open, int shrunk) const;
    int rowHeight() const;
    void hideCard();

    QList<Section> m_sections;
    QList<Tool> m_tools;            ///< Of all sections.
    QList<GroupHeader *> m_headers; ///< One for each section; null for one without a title or tools.
    QList<ToolButton *> m_buttons;  ///< Those of m_tools, and hidden ones from when there were more.
    QList<QMenu *> m_menus;
    QList<int> m_lines; ///< Where a line separates two sections.
    QAction *m_active = nullptr;
    ToolButton *m_more;
    QMenu *m_menu;
    bool m_cards = false;
    ToolCard *m_card = nullptr;
    QPointer<ToolButton> m_resting; ///< The button the pointer is on.
    QTimer m_rest;
};

/** How high a toolbar is with these letters. */
int toolBarHeight(const QFontMetrics &letters);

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
    /** Shrinks these groups of "Show all tools" to their headers, and opens the others. Unknown names do nothing. */
    void setShrunk(const QStringList &groups);
    /** The chosen tool set; empty for "Model". */
    const QString &set() const { return m_set; }

    /** Below this height of the window, at 100 %, the tools show by their names whatever is chosen, as the steps of the timeline. */
    static constexpr int LOW_WINDOW = 640;
    /** Shows the tools as cards with pictures where the window is high enough, or by their names; the member's setting. */
    void setPictures(bool shown);
    /** Whether the tools show as cards now. */
    bool hasCards() const;
    /** The tools in the row that can be used in this version of the app; those that come later are not counted. */
    QStringList shownTools() const;

signals:
    /** set() is different. */
    void setChanged();
    /** The member wants these groups shrunk instead of those of setShrunk(). Names that no group has stay in the list. */
    void shrunkWanted(const QStringList &groups);
    /** The member wants the tools as cards, or by their names, with the toggle SCR-SHELL-05.E5. */
    void picturesWanted(bool shown);
    /** shownTools() or hasCards() may be different. */
    void toolsShown();

protected:
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *object, QEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void useFont();
    void fitRoom();
    void fitToggle();
    void showSets();
    void showTools();
    void choose(const QString &set);
    void toggle(const QString &group, bool alone);
    void makeRoomFor(const QString &group, QStringList &wanted);

    Project &m_project;
    const ProjectTypes &m_types;
    ToolRegister &m_tools;
    QString m_set;
    QStringList m_shownSets, m_shrunk;
    QWidget *m_switcher;
    QHBoxLayout *m_segments;
    QButtonGroup *m_group;
    ToolStrip *m_strip;
    QLabel *m_none;
    PictureToggle *m_toggle;
    WindowWatch m_window; ///< The window whose height decides whether there is room for the pictures.
    bool m_hasTools = true, m_all = false, m_pictures = false, m_roomy = true;
};
