/**
 * @file
 * What the simulation of a machining job found, in the properties panel (SCR-CAM-03 E3 to E6).
 */
#pragma once

#include "simulated_job.h"

#include <QList>
#include <QString>
#include <QWidget>

class QLabel;
class QProgressBar;
class QPushButton;
class QVBoxLayout;

/** The result in one line, the findings, how long the setups take, the finished sizes, and what the simulation does not know. */
class SimulationPanel : public QWidget {
    Q_OBJECT
public:
    explicit SimulationPanel(QWidget *parent = nullptr);

    /** How far the simulation of the shown job is. */
    struct State {
        bool isRunning = false;
        double progress = 0;
        QString reason;         ///< Why the last run gave nothing.
        QString cannot;         ///< Why the job cannot be simulated at all; empty when it can.
        QString cannotPost;     ///< Why it could not be posted even without a problem.
        bool isOutOfDate = false;
        const SimulatedJob *result = nullptr; ///< Null when there is none.
    };
    void show(const State &state);
    void showProgress(double done);
    /** Marks the finding that the view shows, by its place in the list; -1 for none. */
    void choose(int finding);

    /** The line under the heading, such as "3 problems. Posting is blocked." */
    QString line() const;
    const QList<QPushButton *> &findings() const { return m_cards; }

signals:
    void simulateWanted();
    void cancelWanted();
    void closeWanted();
    void postWanted();
    void findingWanted(int finding);

protected:
    void changeEvent(QEvent *event) override;

private:
    /** A heading with what is below it, hidden together. */
    struct Group {
        QWidget *box;
        QVBoxLayout *rows;
    };
    Group addGroup(QVBoxLayout &column, const QString &heading, QLatin1StringView clause = {});
    static void empty(Group &group);
    void showResult(const SimulatedJob &job);
    void colour();

    QLabel *m_line, *m_note;
    QProgressBar *m_progress;
    QPushButton *m_run, *m_cancel, *m_post, *m_close;
    QWidget *m_all; ///< Everything that a result has.
    Group m_findings, m_times, m_sizes, m_unknown, m_notes;
    QList<QPushButton *> m_cards;
    QList<QLabel *> m_wrong; ///< Words in the colour of what is wrong.
    SimulatedJob m_result;
    enum class Tone { quiet, right, wrong } m_tone = Tone::quiet;
};
