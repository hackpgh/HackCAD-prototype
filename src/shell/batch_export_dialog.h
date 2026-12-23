/**
 * @file
 * The batch export of the variants, DLG-PARAM-04 (R-PRM-016).
 */
#pragma once

#include "batch_export.h"
#include "export_dialog.h"
#include "latest_job.h"

#include <QDialog>
#include <QHash>
#include <QJsonArray>
#include <QList>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <memory>

class Project;
class QCheckBox;
class QGridLayout;
class QLabel;
class QLineEdit;
class QListWidget;
class QProgressBar;
class QPushButton;
class QRadioButton;
class Settings;

/**
 * A file for each variant of the table, named from its values (C2), and for each part that is not varied when it is included (C4):
 * the format (E1), the name with the parameters to put into it (E2, E3), the parts to include (E4), the names of the files as they are
 * typed (E5), the folder (E6) and Export (E7). A name that cannot work stops it with the reason (C6, S1, S2); files that exist are
 * replaced only after a question (S3). Each variant is built and written in turn while the window goes on (S4), and the project stays
 * as it was (C3).
 */
class BatchExportDialog : public QDialog {
    Q_OBJECT
public:
    BatchExportDialog(Project &project, Settings &settings, ExportDialog::Work work = ExportDialog::systemWork(), QWidget *parent = nullptr);
    ~BatchExportDialog() override;

    /** Whether a batch has ended since Export. */
    bool isFinished() const { return m_finished; }
    /** What it said when it ended (S5). */
    const QString &outcome() const { return m_outcome; }
    /** The files that were left out, each as "Thick: the reason". */
    const QStringList &failed() const { return m_failed; }
    /** Whether a file of E5 is red, for its name is that of another (S2). */
    bool isRed(int file) const { return m_red.value(file); }
    /** Stops before this file, as Cancel would then; for tests. */
    void stopAfter(int files) { m_stopAfter = files; }

public slots:
    /** Esc and Cancel: stops a batch that runs, keeping what was written, and stays; else closes. */
    void reject() override;

private:
    QWidget *makeFormat(QGridLayout &form);
    QWidget *makeName(QGridLayout &form);
    void makeIncludes(QGridLayout &form);
    QWidget *makeFolder(QGridLayout &form);
    QWidget *makeQuestion();
    QWidget *makeEnd();
    QString extension() const;
    void showFiles();
    void exportFiles();
    void start(ExportOptions::Existing existing);
    void showProgress();
    void ended(const BatchEnd &end);
    void say(const QString &text);

    Project &m_project;
    Settings &m_settings;
    ExportDialog::Work m_work;
    QJsonArray m_files; ///< Of the view `batch_files`.
    QStringList m_parts; ///< That vary.
    QList<bool> m_red;
    QHash<QString, QPair<QCheckBox *, QLineEdit *>> m_includes; ///< By part.
    bool m_waits = false; ///< Export waits for the rebuild.
    ExportOptions::Existing m_existing = ExportOptions::Existing::Ask;
    bool m_finished = false;
    QString m_outcome;
    QStringList m_failed;
    int m_stopAfter = -1;
    std::shared_ptr<BatchProgress> m_progress;
    QTimer m_look;

    QRadioButton *m_3mf, *m_stl;
    QLineEdit *m_name, *m_folder;
    QLabel *m_ending, *m_message, *m_question, *m_working, *m_result;
    QListWidget *m_list;
    QWidget *m_asking, *m_end;
    QProgressBar *m_bar;
    QPushButton *m_showFolder, *m_cancel, *m_export;
    LatestJob<BatchJob, BatchEnd> m_job; // last: it ends before what it works with goes
};
