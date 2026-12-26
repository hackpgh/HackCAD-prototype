/**
 * @file
 * The export into a folder for each process, SCR-WOOD-09.E4 (R-FAB-003).
 */
#pragma once

#include "export_dialog.h"
#include "latest_job.h"
#include "process_export.h"

#include <QDialog>
#include <QJsonArray>
#include <QList>
#include <QSize>
#include <QString>
#include <QStringList>

#include <atomic>
#include <memory>

class Project;
class QAbstractButton;
class QLabel;
class QLineEdit;
class QPushButton;
class QVBoxLayout;
class Selection;
class Settings;
class SteadyScrollArea;

/**
 * "Export", "By process": a row for each group with how many bodies it has, their names and its files, before anything is written (C6);
 * a click on a row selects its bodies in the model behind. A group that has nothing to write is grey with the reason (S3), and the
 * others are written all the same (C4). "Export all" writes a folder for each process into one with the name of the project (I3), and
 * asks first when that is there already (C5). The files are planned and written beside the window.
 */
class ProcessExportDialog : public QDialog {
    Q_OBJECT
public:
    ProcessExportDialog(Project &project, Settings &settings, Selection &selection, ExportDialog::Work work = ExportDialog::systemWork(),
                        QWidget *parent = nullptr);
    ~ProcessExportDialog() override;

    /** Whether the groups are shown. */
    bool isPlanned() const { return m_planned; }
    /** Whether an export has ended since Export all. */
    bool isFinished() const { return m_finished; }
    /** What it said when it ended. */
    const QString &outcome() const { return m_outcome; }
    /** Why the group of this row has nothing to write; empty when it has. */
    QString reasonOf(int row) const { return m_reasons.value(row); }

public slots:
    /** Esc and Cancel: stops an export that runs, and stays; else closes. */
    void reject() override;

private:
    QWidget *makeFolder();
    QWidget *makeQuestion();
    QWidget *makeEnd();
    void take();
    void showGroups(const QJsonArray &groups);
    QAbstractButton *makeRow(const QJsonObject &group, const QString &reason);
    void write(bool replaces);
    void ended(const ProcessExportJob &job, const ProcessExportEnd &end);
    void showState();
    void select(const QStringList &bodies);
    QString folder() const;
    QSize wantedSize() const;
    void say(const QString &text);

    Project &m_project;
    Settings &m_settings;
    Selection &m_selection;
    ExportDialog::Work m_work;
    std::shared_ptr<hc_process_export> m_taken;
    std::shared_ptr<std::atomic<bool>> m_stop; ///< Of the export that writes; null when none does.
    bool m_planned = false, m_finished = false, m_canWrite = false;
    QString m_outcome;
    QStringList m_reasons; ///< By row.

    QWidget *m_content, *m_asking, *m_end;
    QVBoxLayout *m_rows;
    QLineEdit *m_folder;
    QLabel *m_nothing, *m_message, *m_question, *m_working, *m_result;
    QPushButton *m_showFolder, *m_cancel, *m_export;
    SteadyScrollArea *m_scroll;
    LatestJob<ProcessExportJob, ProcessExportEnd> m_job; // last: it ends before what it works with goes
};
