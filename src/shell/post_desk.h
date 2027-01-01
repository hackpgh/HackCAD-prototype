/**
 * @file
 * Posting in the CAM tab: the dialog with the files, what was posted, and the setup sheet (DLG-CAM-03, SCR-CAM-04).
 */
#pragma once

#include "cam_job.h"
#include "post_dialog.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QString>

#include <functional>

class CamSimulation;
class SetupSheetDialog;
struct ModeHost;

/** Opens the dialogs for a job and remembers which files were posted of it, for a project with a file also after HackCAD was closed. */
class PostDesk : public QObject {
    Q_OBJECT
public:
    /** `machines` gives the profiles that the member has, as the core takes them. */
    PostDesk(const ModeHost &host, std::function<QJsonArray()> machines, CamSimulation &run, QObject *parent);
    ~PostDesk() override;

    /** Opens Post G-code. @param machine the profile of the job, empty when it is not there */
    void open(const CamJob &job, const QJsonObject &machine);
    void showSheet(const CamJob &job);
    /** The machines are other ones: a dialog that is open checks again. */
    void check();
    void projectStarted();
    /** These files were just posted of a job; the core says when they no longer match (R-CAM-008 C9). */
    void remember(const QString &job, const PostedFiles &files);

    /** By job, the key of what was posted and of what was simulated, as the view `jobs` takes them. */
    QJsonObject posted() const;
    QJsonObject simulated() const;

    bool isRunning() const;
    /** What is open; null for nothing. */
    PostDialog *dialog() const { return m_dialog; }
    SetupSheetDialog *sheet() const;
    /** Asks this instead of the system; for tests. */
    void setWork(PostDialog::Work work) { m_work = std::move(work); }
    /** Where files of a job go unless the member says otherwise. */
    QString folder() const;

signals:
    /** The member goes to put this right. */
    void fixWanted(const PostReason &reason);
    /** Files were saved. */
    void changed();

private:
    CamPost::Question question(const QString &job) const;

    const ModeHost &m_host; ///< Of the mode this belongs to.
    std::function<QJsonArray()> m_machines;
    CamSimulation &m_run;
    PostDialog::Work m_work = PostDialog::systemWork();
    QHash<QString, PostedFiles> m_posted; ///< By job.
    QPointer<PostDialog> m_dialog;
    QPointer<SetupSheetDialog> m_sheet;
};
