/**
 * @file
 * What the design check found about emergency stops, batteries, cables and the modules in their case (SCR-ELEC-09).
 */
#pragma once

#include <QJsonObject>
#include <QWidget>

class BatteryPoints;
class Project;
class WrappedLabel;
class QListWidget;
class QPushButton;

/** The rows of the view `design_check`, errors first, the points to confirm for each battery, and what the check does not look at. */
class ModuleCheckPanel : public QWidget {
    Q_OBJECT
public:
    ModuleCheckPanel(Project &project, QWidget *parent);

    /** How far the check is. */
    enum class State { running, failed, done, outOfDate };
    void showState(State state);
    /** Shows an answer of the view. */
    void showRows(const QJsonObject &answer);

    QListWidget &rows() const { return *m_rows; }
    QPushButton &runAgain() const { return *m_again; }
    WrappedLabel &result() const { return *m_result; }

signals:
    void runWanted();
    void closeWanted();
    /** A row was chosen, as the view gives it. */
    void chosen(const QJsonObject &row);
    /** The points of a battery that are ticked now. */
    void confirmed(const QString &battery, const QStringList &points);

private:
    Project &m_project;
    QListWidget *m_rows;
    WrappedLabel *m_result, *m_limits;
    BatteryPoints *m_points;
    QPushButton *m_again;
    QString m_found; ///< What the last check says in one line.
};
