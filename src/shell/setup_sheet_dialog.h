/**
 * @file
 * The window with the setup sheet of a machining job, SCR-CAM-04.
 */
#pragma once

#include "cam_job.h"

#include <QDialog>
#include <QString>

class PagePreview;
class QComboBox;
class QLabel;

/** Shows the pages of the setup sheet on the paper that is chosen. It has no Print yet: a sheet is printed with the files that it belongs to. */
class SetupSheetDialog : public QDialog {
    Q_OBJECT
public:
    /** @param project its name */
    SetupSheetDialog(const CamJob &job, const QString &project, QWidget *parent = nullptr);

private:
    void showPages();

    const CamJob m_job;
    const QString m_project;
    PagePreview *m_preview;
    QComboBox *m_paper;
    QLabel *m_count;
};
