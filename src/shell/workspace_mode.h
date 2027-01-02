/**
 * @file
 * What a mode of the workspace tells the window about itself (A-UI-1).
 */
#pragma once

#include "search_index.h"

#include <QList>
#include <QString>
#include <QStringList>

#include <functional>
#include <optional>
#include <vector>

class Project;
class LibraryRail;
class ModelTree;
class ProjectTypes;
class QAction;
class QBoxLayout;
class QObject;
class QWidget;
class Selection;
class Settings;
class Timeline;
class ToolRegister;
class Viewport;
class WorkspaceModes;
class WorkspaceSwitch;

/** A menu item that a mode adds, to the menu with this object name of the menu bar, such as "editMenu". */
struct ModeMenuItem {
    QString menu;
    QAction *action;
};

/** What a mode says in the status bar. */
struct ModeStatus {
    QString text;
    QString use; ///< What a click on it does, for its tooltip; empty when it does nothing.
};

/**
 * A mode of the workspace, such as the open sketch: it says what the hint bar and the properties panel show while it works, which
 * bar it has, which keys it wants and what it adds to the search and the menus. The frame and the window ask every registered mode
 * and know none of them by name. Every function has an answer for "nothing to say", so a mode overrides only what it has.
 *
 * A mode joins the list of its window where it is built (see workspace_modes.cpp) and leaves it when it is deleted, whichever of
 * the two is deleted first. The answers must be cheap: they are asked on every change. A mode that is a QObject lists QObject
 * first, so that what it owns is still there when it leaves the list.
 */
class WorkspaceMode {
public:
    WorkspaceMode() = default;
    WorkspaceMode(const WorkspaceMode &) = delete;
    WorkspaceMode &operator=(const WorkspaceMode &) = delete;
    /** Leaves the list. */
    virtual ~WorkspaceMode();

    /** What the hint bar says, when this mode has a say; the first registered mode that has one wins over the tool and the selection. */
    virtual std::optional<QString> hint() const { return {}; }
    /** Whether the hint is for everybody, also when the guided setting is off. Asked of all modes. */
    virtual bool hintIsNeeded() const { return false; }
    /**
     * Whether the hint tells how the active tool is used, so that it gets shorter and goes as the member learns the tool (R-TYPE-014).
     * False for everything else that a mode says there, such as why something cannot be done, which always stays.
     */
    virtual bool hintFades() const { return false; }
    /**
     * Whether what a step of the active tool asks to click is picked now, by its name in tool_guide.cpp; nothing when this mode has no
     * such pick, or is not on: another tool may have a pick of the same name.
     */
    virtual std::optional<bool> hasPicked(const QString & /*what*/) const { return {}; }
    /** Whether the active tool changes a step that is there already, which needs no list of steps. */
    virtual bool isChangingStep() const { return false; }
    /** A picture that belongs to the hint, always the same one, or null: it stands before the hint while that of this mode is shown (SCR-HELP-01.S5). */
    virtual QWidget *besideHint() const { return nullptr; }
    /**
     * Up to three answers that the hint bar offers as buttons beside the hint, such as "Yes", "No" and "Always" (SCR-HELP-01.E2);
     * none when empty. The first mode that has some wins. They show also when the guided setting is off.
     */
    virtual QStringList choices() const { return {}; }
    /** The button of choices() with this index was clicked. */
    virtual void choose(int /*choice*/) {}
    /** What the status bar says about the work of this mode; the first registered mode that says something wins. */
    virtual std::optional<ModeStatus> status() const { return {}; }
    /** The text of status() was clicked. Asked only when it has a use. */
    virtual void useStatus() {}
    /**
     * A part of the status bar that the mode keeps up itself, after the message, such as the check of the printer bed; the same one
     * every time, or null. The window puts it there once and it goes with the status bar; the mode shows and hides it.
     */
    virtual QWidget *statusPart() const { return nullptr; }
    /** What the properties panel names, instead of the selection (a tool still wins over it). */
    virtual std::optional<QString> name() const { return {}; }
    /** What the properties panel says under the name, instead of the standard text. */
    virtual std::optional<QString> properties() const { return {}; }
    /** The bar of the mode, always the same one, or null. It is in the window from the start and shown while the mode is open. */
    virtual QWidget *bar() const { return nullptr; }
    /** Whether the mode is open, so that its bar takes the place of the toolbar. */
    virtual bool isOpen() const { return false; }
    /** A widget that lies over the 3D view while it is shown, which then takes the place of the view in the order of F6. */
    virtual QWidget *overView() const { return nullptr; }
    /** Whether Esc is for this mode now, which enables the key; the last of its steps (after the view modes and the panels). */
    virtual bool wantsEscape() const { return false; }
    /** One step of Esc, for the first registered mode that wants it. */
    virtual void escape() {}
    /** Entries of the command search that are no tools of the project; their IDs say whose they are. */
    virtual QList<SearchEntry> searchEntries() const { return {}; }
    /** Does what a chosen entry of searchEntries() says. False when the entry is not of this mode. */
    virtual bool useEntry(const QString &) { return false; }
    /** Items that this mode adds to the menus, the same ones every time. */
    virtual QList<ModeMenuItem> menuItems() const { return {}; }
    /** A project begins in the window. */
    virtual void projectStarted() {}
    /** Another workspace is chosen. */
    virtual void workspaceLeft() {}

protected:
    /** Puts the mode on the list; the last thing a constructor does. */
    void join(WorkspaceModes &modes);
    /** Puts the mode at the end of the list, where it stays when others join later: for the answers when no other mode has one. */
    void joinLast(WorkspaceModes &modes);
    /** Says that one of the answers has changed. */
    void announce();

private:
    friend class WorkspaceModes;
    WorkspaceModes *m_modes = nullptr;
    bool m_isLast = false; ///< Joined with joinLast().
};

/** What a mode that has a bar of its own and is open or closed declares of WorkspaceMode: the bar, Esc and what it adds to the search. */
#define WORKSPACE_MODE_BAR_OVERRIDES                                                                                                          \
    QWidget *bar() const override;                                                                                                            \
    bool isOpen() const override;                                                                                                             \
    bool wantsEscape() const override;                                                                                                        \
    void escape() override;                                                                                                                   \
    QList<SearchEntry> searchEntries() const override;                                                                                        \
    bool useEntry(const QString &) override;

/** A mode that works in a panel of its own: while that is open its hint is for everybody, and Esc is for it. */
class PanelMode : public WorkspaceMode {
public:
    /** Whether its panel is open. */
    virtual bool isInUse() const = 0;
    bool hintIsNeeded() const override { return isInUse(); }
    bool wantsEscape() const override { return isInUse(); }
};

/**
 * The modes of one window, in the order they joined. A window deletes the modes that are its children before
 * the list; a mode with another owner goes on without the list.
 */
class WorkspaceModes {
public:
    WorkspaceModes() = default;
    WorkspaceModes(const WorkspaceModes &) = delete;
    WorkspaceModes &operator=(const WorkspaceModes &) = delete;
    /** Lets every mode go on without a list. */
    ~WorkspaceModes();

    /** The modes, in the order that decides which one wins: as they joined, those that joined last at the end. */
    const std::vector<WorkspaceMode *> &all() const { return m_modes; }
    /** The first mode of this type, or null. */
    template <typename Mode> Mode *find() const {
        for (auto *mode : m_modes)
            if (auto *found = dynamic_cast<Mode *>(mode))
                return found;
        return nullptr;
    }
    /** Called when a mode joins or leaves, or announces a change; the window shows what the modes say then. */
    void onChange(std::function<void()> changed) { m_changed = std::move(changed); }

private:
    friend class WorkspaceMode;
    void add(WorkspaceMode &mode);
    void remove(WorkspaceMode &mode);
    void changed() const {
        if (m_changed)
            m_changed();
    }

    std::vector<WorkspaceMode *> m_modes;
    std::function<void()> m_changed;
};

/**
 * The places of the window that a mode builds into, and what it works with. The frame deletes its modes first, so everything here lives
 * longer than they do.
 */
struct ModeHost {
    Project &project;
    Settings &settings;
    Selection &selection;
    ToolRegister &tools;
    Viewport &viewport;
    ModelTree &tree;
    Timeline &timeline;
    WorkspaceModes &modes;
    QObject &owner; ///< The modes are its children.
    std::function<void(QWidget *)> addBar; ///< Puts the bar of a mode under the toolbar; the frame shows one of them.
    QBoxLayout &aboveView; ///< Banners over the view, at the top.
    QBoxLayout &hintRow; ///< After the hint.
    QBoxLayout &properties; ///< In the properties panel, above the free space.
    std::function<void()> showModel; ///< Goes to the Model workspace, where all modes work so far.
    /**
     * Opens (true) or closes the properties panel over the view, when the window is so narrow that it has rails instead of side
     * panels; says whether that changed anything. A tool whose fields are in the properties opens it, and closes only what it opened.
     */
    std::function<bool(bool)> openProperties;
    /** Calls the function each time the window becomes narrow or wide, which closes the panels over the view. */
    std::function<void(std::function<void()>)> onNarrowChanged;
    const ProjectTypes &types;    ///< The project types, of which the one the project is based on decides what it has.
    WorkspaceSwitch &workspaces; ///< The tabs: which workspace is shown, and when that changes.
    LibraryRail &library;        ///< The library beside the view, whose parts are dragged into it.
};

/** Builds the modes of the window; the one place that lists them (workspace_modes.cpp). */
void buildModes(const ModeHost &host);
