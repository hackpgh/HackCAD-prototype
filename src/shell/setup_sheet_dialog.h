/**
 * @file
 * The window with the setup sheet of a machining job, SCR-CAM-04.
 */
#pragma once

#include "cam_job.h"
#include "cam_post.h"
#include "post_dialog.h"
#include "setup_sheet.h"
#include "widget_forwards.h"

#include <QDialog>
#include <QList>
#include <QString>

class PagePreview;
class Project;

/**
 * Checks the job when it opens, as Post G-code does, and shows the pages on the paper that is chosen. Print is there only when the job
 * can be posted (R-CAM-028 C6).
 */
class SetupSheetDialog : public QDialog {
    Q_OBJECT
public:
    /** What the sheet is of. */
    struct Subject {
        CamJob job;
        QString project;   ///< Its name.
        PostedFiles saved; ///< What was posted last; without a key for nothing.
        CamPost::Question question; ///< The job, the machines and the simulation.
    };
    SetupSheetDialog(Project &project, Subject subject, QWidget *parent = nullptr);

    bool isBusy() const { return m_post.isRunning(); }
    /** The pages as they are printed. */
    QList<PaperPage> pages() const;

private:
    void ask(bool isDryRun);
    void showPages();
    SetupSheet::Run run() const;

    const Subject m_subject;
    PostReport m_report;
    PagePreview *m_preview;
    QComboBox *m_paper;
    QLabel *m_count, *m_state;
    QPushButton *m_print;
    CamPost m_post; ///< Last, as it delivers to what is above.
};
