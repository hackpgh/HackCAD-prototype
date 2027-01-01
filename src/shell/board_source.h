/**
 * @file
 * The board of the project that a milling job comes from (SCR-CAM-05 E1, S2, S3, R-CAM-038).
 */
#pragma once

#include "widget_forwards.h"

#include <QString>
#include <QWidget>

class WrappedLabel;
struct CamJob;

/**
 * Says from which board a job comes and whether it is as that board is now, with the buttons that make it right. Hidden for a job that
 * comes from files or from something else. It changes nothing itself.
 */
class BoardSource : public QWidget {
    Q_OBJECT
public:
    explicit BoardSource(QWidget *parent = nullptr);

    void showJob(const CamJob &job);
    /** The ID of the board; empty when it was deleted. */
    const QString &layout() const { return m_layout; }
    /** As if somebody had clicked Update job. */
    void bringUp();
    /** Opens the list of the other boards, or only goes to the line that says that there is none. */
    void chooseOther();

signals:
    void updateWanted(const QString &job);
    /** The board is to be shown. */
    void boardWanted(const QString &layout);
    /** The job is to mill this board from now on. */
    void otherWanted(const QString &job, const QString &layout);

private:
    QString m_job, m_layout;
    WrappedLabel *m_line, *m_state, *m_changes;
    QPushButton *m_update, *m_go;
    QComboBox *m_other;
};
