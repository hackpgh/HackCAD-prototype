/**
 * @file
 * What the design check found about the modules in their case (SCR-ELEC-09).
 */
#pragma once

#include <QJsonObject>
#include <QWidget>

class Project;
class WrappedLabel;
class QListWidget;
class QPushButton;

/** The rows of the view `design_check`: for each module the room around it, and for each port the hole in front of it. */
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

private:
    QString words(const QJsonObject &row) const;

    Project &m_project;
    QListWidget *m_rows;
    WrappedLabel *m_result;
    QPushButton *m_again;
    QString m_found; ///< What the last check says in one line.
};
