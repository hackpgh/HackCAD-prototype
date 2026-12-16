/**
 * @file
 * What the window says of a rebuild: that one runs, and what it could not build.
 */
#pragma once

#include "rebuild_state.h"
#include "workspace_mode.h"

#include <QFrame>
#include <QObject>
#include <QPointer>
#include <QWidget>

class QLabel;
class QTimer;

/** Says which step could not be built, over the view with the last good model, SCR-MODEL-01.E5. */
class LastGoodBanner : public QFrame {
    Q_OBJECT
public:
    /** A hidden banner. */
    explicit LastGoodBanner(QWidget *parent = nullptr);

signals:
    /** "Fix…" was pressed. */
    void fixWanted();

public:
    /** Shows what a rebuild left to say, or hides when nothing failed. */
    void showState(const RebuildState &state);

protected:
    void changeEvent(QEvent *event) override;

private:
    void drawSign();

    QLabel *m_sign, *m_title, *m_reason;
};

/**
 * The thin line under the toolbar that tells how far a rebuild is, SCR-MODEL-01.S2. It comes when one takes longer than 300 ms, lies
 * over the last rows of the toolbar, so that nothing moves when it comes and goes, and passes clicks on.
 */
class RebuildLine : public QWidget {
    Q_OBJECT
public:
    /** A hidden line in `window`, right above `below`, as wide as the window. */
    RebuildLine(Project &project, QWidget &window, QWidget &below);

protected:
    bool eventFilter(QObject *object, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    void follow();
    void place();

    Project &m_project;
    QWidget &m_below;
    QTimer *m_delay;
};

/** Builds both, and marks the steps in the model tree and in the History line; "1 step to check" goes into the status bar. */
class RebuildMode : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    /** Builds the banner and the line and joins the list of the host. */
    explicit RebuildMode(const ModeHost &host);
    ~RebuildMode() override;

    /** How the steps stand. */
    const RebuildState &state() const { return m_state; }

    std::optional<ModeStatus> status() const override;
    void useStatus() override { emit fixWanted(); }

signals:
    /** state() is different. */
    void stateChanged();
    /** Somebody wants to do something about the first of the steps that need it. */
    void fixWanted();

private:
    void read();

    Project &m_project;
    ModelTree &m_tree;
    Timeline &m_timeline;
    RebuildState m_state;
    QPointer<LastGoodBanner> m_banner;
    QPointer<RebuildLine> m_line;
};
