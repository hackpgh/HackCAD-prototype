/**
 * @file
 * Export the bodies as files, DLG-EXPORT-01 (R-XCH-001 to R-XCH-005, R-XCH-007).
 */
#pragma once

#include "export_job.h"
#include "latest_job.h"
#include "settings.h"

#include <QDialog>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <atomic>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>

class ExportChoices;
class ExportPreview;
class Project;
class QColor;
class QCheckBox;
class QGridLayout;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QVBoxLayout;
class ShortLabel;
class SteadyScrollArea;

/**
 * Asks which bodies to export (E1), in which format (E2), how finely (E3), into one file or one each (E4), in which unit (E5) and where
 * (E7), and shows their triangles and how large the files get (E6); "Save and open" starts the slicer of E8 with the files once they are
 * written (I5), and says where they are when it cannot (S6). The triangles are made beside the window and kept while the dialog is
 * open, so that a quality that was seen before is there at once; the files are written beside the window too, all of them or none.
 *
 * What only the member can settle stands above the buttons: a body that is not closed (S3), one that is larger than the printer's bed
 * (S2), a folder that cannot be written to (S7). "Show me" and "Split for printing" close the dialog; who opened it then asks
 * openBody() and splitBody().
 */
class ExportDialog : public QDialog {
    Q_OBJECT
public:
    /** A body that can be exported, and whether it is from the start. */
    struct Choice {
        QString id, name;
        bool chosen = true;
    };
    /** What the dialog has others do; tests put their own here. */
    struct Work {
        std::function<ExportReport(const std::shared_ptr<hc_export> &, const std::atomic<bool> &)> make = makeExport;
        std::function<ExportEnd(hc_export &, const ExportOptions &, const ExportProgress &)> write = writeExport;
        std::function<QString(QWidget &over, const QString &folder)> askFolder; ///< Empty is Cancel.
        std::function<void(const QString &folder)> showFolder;
        std::function<QString(const Settings &, const QString &slicer)> findSlicer; ///< Its program; empty when it is not there.
        std::function<bool(const QString &program, const QStringList &files)> openFiles; ///< False when it does not start.
        std::function<QString(QWidget &over, const QString &slicer)> askProgram; ///< Empty is Cancel.
    };
    /** The folder dialog and the file manager of the system. */
    static Work systemWork();

    /**
     * @param project whose bodies are exported; it must live longer, as the settings
     * @param isEverything no body was selected, so that the choices are all bodies in the view
     */
    ExportDialog(Project &project, Settings &settings, const QList<Choice> &bodies, bool isEverything, Work work = systemWork(),
                 QWidget *parent = nullptr);

    /** The body whose open edges the member wants to see. */
    const std::optional<ExportBody> &openBody() const { return m_openBody; }
    /** The body that the member wants to split; empty when none. */
    const QString &splitBody() const { return m_splitBody; }
    /** Makes DXF and SVG ready, for a face or a sketch that is selected. */
    void offerCutting();
    /** Chooses a format, such as `3mf` from the Print tab. */
    void chooseFormat(const QString &format);
    /** `dxf` or `svg`, which continue in DLG-EXPORT-02, or `pdf`, in DLG-EXPORT-03, when the member chose one of them; else empty. */
    const QString &otherFormat() const { return m_otherFormat; }

public slots:
    /** Esc and Cancel: stops an export that runs and stays, else closes. */
    void reject() override;

private:
    /** A file: its name, and how far it is written. */
    struct FileRow {
        QLineEdit *name;
        QProgressBar *progress;
    };
    /** What a job works on. */
    struct Making {
        QString key;
        std::shared_ptr<hc_export> taken;
    };
    /** What the thread that writes and the window share. */
    struct Progress {
        std::atomic<std::size_t> file = 0;
        std::atomic<double> done = 0;
        std::atomic<bool> stop = false;
    };
    struct Writing {
        std::shared_ptr<hc_export> made;
        ExportOptions options;
        std::shared_ptr<Progress> progress;
    };

    QSize wantedSize() const;
    void makeRoom();
    QWidget *makeForm();
    QWidget *makePreview();
    QWidget *makeBodyList();
    QHBoxLayout *makeButtons();

    QWidget *makePlace(const std::optional<Settings::Export> &last);

    QStringList chosenBodies() const;
    ExportOptions options() const;
    void choicesChanged();
    void showWhat();
    QString keyOf(const QStringList &bodies) const;
    void make();
    void showReport();
    void showFiles();
    void showRows(const QList<ExportFile> &files);
    void showNotes();
    void showBodyNotes(const ExportReport &report);
    void showFileNotes();
    QString countText() const;
    QPushButton *addNote(const QString &name, const QString &text, const QColor &colour, const QString &button = {});
    void showButtons();
    void chooseFolder();
    void exportFiles();
    void write(ExportOptions::Existing existing);
    void showProgress();
    void wrote(const Writing &writing, const ExportEnd &end);
    void openSlicer();
    void chooseProgram();
    void say(const QString &text);

    Project &m_project;
    Settings &m_settings;
    const Work m_work;
    QList<Choice> m_choices;
    QString m_otherFormat;
    bool m_offersCutting = false; ///< DXF and SVG are ready.
    bool m_isEverything;
    QHash<QString, ExportReport> m_reports; ///< Of the bodies and qualities that were seen, by both.
    QString m_shown;                        ///< The key of the report on the screen; empty when none is.
    QString m_waitsFor;                     ///< Why the triangles cannot be made now; the end of a rebuild tries again.
    QList<ExportFile> m_files;              ///< Those that Export writes.
    QHash<QString, QString> m_names;        ///< The names that the member typed, by the bodies in the file.
    QList<QJsonObject> m_fileNotes;         ///< What the core says about the files, such as a body on no plate.
    ExportEnd m_end;                        ///< Of the last export, until something else is chosen.
    QString m_endFolder;
    bool m_hasEnd = false;
    bool m_opens = false;      ///< "Save and open" was clicked: the slicer starts once the files are written.
    QString m_slicerMissing;   ///< The slicer that was not found or did not start, after the last export (S6).
    bool m_slicerFailed = false; ///< It was found and did not start.
    QString m_said; ///< The count that was announced last.
    std::optional<ExportBody> m_openBody;
    QString m_splitBody;

    QWidget *m_content, *m_bodyList, *m_formParts;
    SteadyScrollArea *m_scroll;
    ShortLabel *m_what;
    QPushButton *m_change;
    QList<QCheckBox *> m_bodyBoxes;
    ExportChoices *m_wanted; ///< The format, the quality, the files and the units.
    QLabel *m_count;
    QLineEdit *m_folder;
    QGridLayout *m_fileRows;
    QList<FileRow> m_rows;
    ExportPreview *m_preview;
    QVBoxLayout *m_notes;
    QPushButton *m_cancel, *m_open, *m_export;
    QTimer m_look{this}; ///< Looks at the progress while files are written.
    std::shared_ptr<Progress> m_progress;
    LatestJob<Making, ExportReport> m_making;
    LatestJob<Writing, ExportEnd> m_writing; // last: these end before what they work with goes
};
