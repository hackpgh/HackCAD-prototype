/**
 * @file
 * The card with the curves of a motion study, under the view (SCR-MOTION-01 E3, E4, E8).
 */
#pragma once

#include "motion_run.h"
#include "widget_forwards.h"

#include <QWidget>

class MotionGraph;
class MotionPlayer;
class MotionScrubber;
class MotionStudies;
class QMenu;

/** Which joints are plotted, their lowest and highest values, the curves and the scrubber. */
class MotionCard : public QWidget {
    Q_OBJECT
public:
    explicit MotionCard(MotionPlayer &player, QWidget *parent = nullptr);

    /** Shows the curves of the chosen study, or hides the card when it has none. */
    void showStudies(const MotionStudies &studies);
    const MotionGraph &graph() const { return *m_graph; }
    MotionScrubber &scrubber() const { return *m_scrubber; }
    /** Its words wrap, but where the height depends on the width a layout gives all of the hint, and never the least height. */
    bool hasHeightForWidth() const override { return false; }

signals:
    /** Other joints are to be plotted. */
    void curvesWanted(const QList<MotionWay> &ways);
    void runWanted();

private:
    void listJoints(const MotionStudies &studies, const QList<const MotionRun::Track *> &shown);

    QMenu *m_joints;
    QToolButton *m_choose;
    QPushButton *m_again;
    QLabel *m_ranges;
    MotionGraph *m_graph;
    MotionScrubber *m_scrubber;
};
