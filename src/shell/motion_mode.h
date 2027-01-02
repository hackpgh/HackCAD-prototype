/**
 * @file
 * Motion in Assembly: quick tests, playback with a plot, and collisions while parts move (R-MOT-008, R-MOT-009, R-MOT-010, SCR-MOTION-01).
 */
#pragma once

#include "fit_places.h"
#include "motion_card.h"
#include "motion_run.h"
#include "view_layer.h"
#include "viewport.h"
#include "workspace_mode.h"

#include <QHash>
#include <QObject>
#include <QPointer>

#include <functional>
#include <optional>

class AssemblyWork;
class MateKeeping;
class MotionPanel;
class MotionPlayer;
class MotionStudies;
class Project;

/**
 * Shows a moment of a motion study in the view. Nothing of it is written into the project: the parts are only drawn elsewhere, and stand
 * where they stood as soon as the run is out of date, at its start, or when the panel closes.
 */
class MotionMode : public QObject, public PanelMode, public ViewLayer {
    Q_OBJECT
public:
    /** Everything given must live longer. */
    MotionMode(const ModeHost &host, AssemblyWork &work, const MateKeeping &keeping, QObject *parent);
    ~MotionMode() override;

    void open();
    void close();
    bool isInUse() const override { return m_isOpen; }

    MotionStudies &studies() const { return *m_studies; }
    MotionPlayer &player() const { return *m_player; }
    MotionPanel &panel() const { return *m_panel; }
    MotionCard &card() const { return *m_card; }
    const FitMarks &marks() const { return m_marks; }
    /** Whether the parts are drawn somewhere else than where they stand. */
    bool showsMoment() const { return m_standsElse; }

    std::optional<QString> hint() const override;
    std::optional<QString> name() const override;
    std::optional<QString> properties() const override;
    void escape() override;
    void projectStarted() override { close(); }

    void draw(render::View &view, const ViewColours &colours) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool key(QKeyEvent &event) override;

signals:
    void openChanged();
    /** A joint is missing and is to be made. */
    void jointWanted();

private:
    /** Two parts that a row of the results names, where they stood. */
    struct Shown {
        FitPlace place;
        QHash<QString, render::Placement> stand;
        bool isContact = true;
    };
    void showResult();
    void showMoment();
    void setStop();
    void showFound(const MotionCollisions::Found &found, bool isContact);
    void showContact();
    void change(const QJsonObject &change);
    const MotionRun *shownRun() const;

    AssemblyWork &m_work;
    Viewport &m_view;
    MotionStudies *m_studies;
    MotionPlayer *m_player;
    MotionPanel *m_panel;
    QPointer<MotionCard> m_card; ///< Goes with the window.
    FitMarks m_marks;
    std::function<bool(bool)> m_openProperties;
    std::optional<Viewport::Place> m_before;
    std::optional<Shown> m_found;
    QString m_playedKey; ///< The run that the player goes through.
    bool m_isOpen = false, m_opened = false, m_standsElse = false, m_isGoing = false;
};
