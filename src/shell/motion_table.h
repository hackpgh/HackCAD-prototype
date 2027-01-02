/**
 * @file
 * The table of a motion study that a member makes: the values of each joint over time (SCR-MOTION-01 E7).
 */
#pragma once

#include "motion_studies.h"

#include <QWidget>

#include <optional>

class Project;
class QMenu;
class QPushButton;
class QTableWidget;
class QToolButton;

/** A row for each time and a column for each joint. An empty cell has no value of its own there; a row without a time goes. */
class MotionTable : public QWidget {
    Q_OBJECT
public:
    explicit MotionTable(Project &project, QWidget *parent = nullptr);

    /** Shows the table of a custom study; the joints that it can have are `ways`. */
    void showStudy(const MotionStudy &study, const QList<MotionChoice> &ways);

    /** The rows of a new study, which moves a joint to the end of its range within a second. */
    static QJsonArray start(const MotionChoice &way);

signals:
    /** The table asks for other rows, as the command takes them. */
    void rowsWanted(const QJsonArray &rows);
    /** A cell has no value that can be read. */
    void refused(const QString &why);

private:
    /** A joint and its values by the number of the time. */
    struct Column {
        MotionChoice way;
        QList<std::optional<double>> values;
    };
    void fill();
    void read(int row, int column, const QString &typed);
    void addTime();
    void addJoint(const MotionChoice &way);
    void send();

    Project &m_project;
    QTableWidget *m_table;
    QPushButton *m_addTime;
    QToolButton *m_addJoint;
    QMenu *m_joints;
    QList<double> m_times;
    QList<Column> m_columns;
    bool m_isFilling = false;
};
