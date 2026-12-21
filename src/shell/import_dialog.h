/**
 * @file
 * Bring a file in, DLG-EXPORT-04 (R-XCH-006, R-XCH-008).
 */
#pragma once

#include "import_reader.h"
#include "latest_job.h"

#include <QDialog>
#include <QSize>
#include <QString>
#include <QTimer>

#include <atomic>
#include <functional>
#include <memory>

class ExportPreview;
class Project;
class QComboBox;
class QHBoxLayout;
class QLabel;
class QProgressBar;
class QPushButton;
class QRadioButton;
class QWidget;
class ShortLabel;
class SteadyScrollArea;

/**
 * Reads a file beside the window (S1), shows what is in it, how large it is and what it looks like (E1, E4), asks how to bring it in
 * (E2) and, for a mesh whose file does not say it, in which unit its numbers are (E3), and adds it to the project as one step to undo.
 * Until Import is pressed nothing of the project changes; Cancel also ends a reading that runs.
 */
class ImportDialog : public QDialog {
    Q_OBJECT
public:
    /** Reads a file, on another thread; the progress may stop it. */
    using Read = std::function<ImportRead(const QString &path, const ImportProgress &progress)>;
    /** With readImport() and this app. */
    static Read systemRead();

    /** Begins to read the file at once. The project must live longer. */
    ImportDialog(Project &project, const QString &path, Read read = systemRead(), QWidget *parent = nullptr);

public slots:
    /** Import: adds what was read to the project; stays with the reason when the project does not take it. */
    void accept() override;
    void reject() override;

private:
    struct Reading {
        QString path;
        std::shared_ptr<std::atomic<double>> done;
    };

    QSize wantedSize() const;
    void makeRoom();
    QWidget *makeChoices();
    QHBoxLayout *makeButtons();
    void wasRead(ImportRead read);
    double unit() const;
    void showSize();
    void refuse(const QString &problem);
    void addNote(const QString &name, const QString &text, bool isWarning);
    void say(const QString &text);

    Project &m_project;
    const QString m_name; ///< Of the file, without its folder.
    ImportRead m_read;
    QString m_shownSize;

    QWidget *m_content, *m_units, *m_choices, *m_notes;
    SteadyScrollArea *m_scroll;
    ShortLabel *m_what;
    QLabel *m_size, *m_oddSize, *m_noFaces, *m_wait;
    QRadioButton *m_asPart, *m_asReference;
    QComboBox *m_unit;
    QProgressBar *m_progress;
    ExportPreview *m_preview;
    QPushButton *m_cancel, *m_import;
    QTimer m_look{this}; ///< Looks at the progress while the file is read.
    LatestJob<Reading, ImportRead> m_reading; // last: it ends before what it works with goes
};
