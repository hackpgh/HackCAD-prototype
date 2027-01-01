/**
 * @file
 * The job of the CAM tab in the properties panel (SCR-CAM-01 E2, E3, S1).
 */
#pragma once

#include "cam_job.h"

#include <QList>
#include <QString>
#include <QWidget>

class BoardSource;
class QComboBox;
class QLabel;
class QPushButton;
class SetupTree;

/**
 * The line of the job with its machine and its blank, what is wrong with it, its setups, its tools with their numbers, and buttons for a new job and to delete this
 * one; a list to choose from while there are several jobs. Without a job it says what one is for and offers Job setup.
 */
class JobOverview : public QWidget {
    Q_OBJECT
public:
    explicit JobOverview(QWidget *parent = nullptr);

    /** Shows the jobs and of them this one; an empty list shows what a job is for. */
    void showJobs(const QList<CamJob> &jobs, const QString &shown);
    /** Says that the job changed after its last simulation, with a button to simulate it again. */
    void showSimulationOld(bool isOld);
    SetupTree &setups() const { return *m_setups; }
    /** The board of the project that the job comes from. */
    BoardSource &source() const { return *m_source; }

signals:
    void setupWanted();
    void newWanted();
    void deleteWanted();
    /** A new cut is to be planned in the chosen setup. */
    void cutWanted();
    /** The shapes of the model that the chosen setup reaches and nothing cuts are to get their cuts. */
    void modelWanted();
    void simulateWanted();
    /** The tools are to be numbered from T1 on. */
    void renumberWanted();
    /** Another job is to be shown. */
    void jobChosen(const QString &job);

private:
    void showChosen();

    QWidget *m_empty, *m_job;
    QComboBox *m_jobs;
    QLabel *m_line, *m_note, *m_next, *m_tools, *m_gap, *m_posted;
    QLabel *m_notes; ///< Of the setup: what has to be cut first, and what does not hold any more.
    QLabel *m_cut, *m_trouble; ///< Of the operation that is chosen: what it does, and what to look at.
    QLabel *m_changed; ///< Since the last simulation.
    QPushButton *m_renumber, *m_fromModel, *m_simulate;
    CamJob m_shown;
    SetupTree *m_setups;
    BoardSource *m_source;
};
