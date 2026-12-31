/**
 * @file
 * A tutorial that a member goes through in the window (R-APP-021, FL-HELP-02).
 */
#pragma once

#include "tutorial_controls.h"
#include "tutorial_offer.h"
#include "tutorial_panel.h"
#include "tutorial_pointer.h"
#include "workspace_mode.h"

#include <QJsonArray>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QTimer>

#include <functional>
#include <optional>

class QAction;

/**
 * Shows the steps of a tutorial over a project that was made for it. The core says after every change which steps are done, whatever way
 * the member took; the mode only points, and nothing of the window is locked. It remembers how far the member came at every step, with the
 * file of the project, so that the tutorial goes on later.
 */
class TutorialMode : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    explicit TutorialMode(const ModeHost &host);
    ~TutorialMode() override;

    /** Gives it what saves the project and says where; empty when it could not. Without it nothing is kept for later. */
    void setSave(std::function<QString()> save) { m_save = std::move(save); }

    /** Begins a tutorial in the project that is open, which is new. */
    void begin(const TutorialOffer &offer);
    /** Goes on where it was left, with what Settings::tutorial() has; its project is open. */
    void resume(const TutorialOffer &offer, const QJsonObject &progress);

    /** Whether one is going on, or its last page shows. */
    bool isOn() const { return m_offer.has_value(); }
    /** Whether all steps are done. */
    bool isFinished() const { return isOn() && m_current == 0; }
    /** The number of the step to do, from 1; 0 at the end. */
    int step() const { return m_current; }
    /** What to do now. */
    const TutorialAction &action() const { return m_action; }
    const TutorialControls &controls() const { return *m_controls; }
    TutorialPanel &panel() const { return *m_panel; }
    TutorialPointer &pointer() const { return *m_pointer; }

    QList<ModeMenuItem> menuItems() const override { return {{QStringLiteral("helpMenu"), m_goTo}}; }

public slots:
    /** Leaves it without a question; the project stays open as any other. */
    void leave();
    /** Takes back what was changed since the last step was done. */
    void undoToStep();
    /** Does the step for the member. */
    void skip();
    /** Shows with a hand what to do now. */
    void showMe();
    /** Puts the keys on the marked control. */
    void goToControl();

signals:
    /** The member wants to begin a project of their own. */
    void ownWanted();
    /** The member wants another tutorial, by its ID. */
    void anotherWanted(const QString &id);

private:
    /** What the core says of the steps. */
    struct Progress {
        QJsonArray steps;
        int current = 0, holds = 0, undo = 0;
    };
    std::optional<Progress> read() const;
    void start(const TutorialOffer &offer, const QJsonObject &progress);
    void refresh();
    void look();
    void put();
    void show();
    void keep(bool saves);
    void end();
    void back();
    void on();
    QJsonArray actions() const;

    ModeHost m_host;
    QPointer<TutorialPanel> m_panel;
    std::unique_ptr<TutorialControls> m_controls;
    QPointer<TutorialPointer> m_pointer;
    QAction *m_goTo;
    std::function<QString()> m_save;
    std::optional<TutorialOffer> m_offer;
    QJsonArray m_steps;
    int m_current = 0, m_holds = 0;
    int m_mark = 0;       ///< How many steps undo could take back when the member last came nearer to the end.
    int m_backAt = 0;     ///< The step one looks back at; 0 for none.
    bool m_isOff = false; ///< Something beside the step was changed since then.
    bool m_isNew = false; ///< The step has just begun, and its tool may still be hidden by what the last one left selected.
    bool m_isBusy = false; ///< The mode changes the project itself.
    QString m_before;     ///< The step that was done last.
    QStringList m_made;
    QSet<int> m_skipped;
    TutorialAction m_action;
    QTimer m_look;
    QTimer m_soon; ///< Until the change that the document has just had is looked at.
};
