/**
 * @file
 * The panel Motion: the quick tests, playing, and what the collision check found (SCR-MOTION-01).
 */
#pragma once

#include "motion_studies.h"
#include "widget_forwards.h"

#include <QJsonObject>
#include <QWidget>

class MotionPlayer;
class MotionTable;
class Project;
class QMenu;

/** What can be tested, how it is played, and the results as rows that lead to their moment. */
class MotionPanel : public QWidget {
    Q_OBJECT
public:
    MotionPanel(Project &project, MotionPlayer &player, QWidget *parent = nullptr);

    /** Shows the chosen study and what came of it. */
    void showStudies(const MotionStudies &studies);
    /** Says why something typed was not taken; empty for nothing. */
    void refuse(const QString &why);

signals:
    /** A quick test, as the command `add_study` takes it. */
    void testWanted(const QJsonObject &asked);
    void studyWanted(const QString &study);
    void removeWanted();
    void runWanted();
    void stopWanted();
    /** Every contact and not only the first ones. */
    void allWanted();
    /** One of `collisions` and `references` was switched, or the table has other rows. */
    void changeWanted(const QJsonObject &change);
    /** A row was clicked: the model goes to its moment. */
    void foundWanted(const MotionCollisions::Found &found, bool isContact);
    /** A row of parts that overlap before anything moves. */
    void overlapWanted(const FitPlace &place);
    void jointWanted();
    /** The colours of the theme are others: what it shows is to be shown again. */
    void coloursChanged();

protected:
    void changeEvent(QEvent *event) override;

private:
    void listStudies(const MotionStudies &studies);
    void listMotors(const MotionStudies &studies);
    void showResults(const MotionStudies &studies);
    void showPresses(const ButtonPresses &presses, bool isOld);
    void showCollisions(const MotionResult &result);
    void addRow(const QString &words, const QColor &colour = {});
    QPushButton *addButton(const QString &words);
    void clearRows();
    void showPlaying();

    Project &m_project;
    MotionPlayer &m_player;
    QWidget *m_kept; ///< The row of the studies that are stored.
    QComboBox *m_studies;
    QLabel *m_empty;
    QPushButton *m_joint, *m_travel, *m_turn, *m_press, *m_custom;
    QMenu *m_motors;
    QWidget *m_playing;
    QPushButton *m_play, *m_pause;
    QComboBox *m_speed;
    QWidget *m_flags;
    QCheckBox *m_collisions, *m_references;
    QLabel *m_problem, *m_old, *m_headline;
    QPushButton *m_run, *m_stop, *m_all;
    QWidget *m_results;
    QVBoxLayout *m_rows;
    MotionTable *m_table;
};
