/**
 * @file
 * Post G-code, DLG-CAM-03 (R-CAM-023, R-CAM-024, R-CAM-027): the files for the machine, or everything that is in the way of them.
 */
#pragma once

#include "cam_job.h"
#include "cam_post.h"
#include "posted_files.h"
#include "widget_forwards.h"

#include <QDialog>
#include <QList>
#include <QSize>
#include <QString>
#include <QStringList>

#include <functional>

class QPlainTextEdit;
class Settings;

/**
 * Checks the job when it opens and before it saves, and never without. While something is in the way it lists all of it, each with a
 * button that leads to where it is put right, and has no Save files (E5, S1). Dry run is on until the member said that one went well on
 * this machine; to switch it off before that takes a click on a button that says what it does (I2).
 */
class PostDialog : public QDialog {
    Q_OBJECT
public:
    enum class Existing { Replace, Rename, Cancel };
    /** What the dialog has others do; tests put their own here. */
    struct Work {
        /** The folder to save to, begun at one; empty is Cancel. */
        std::function<QString(QWidget &over, const QString &folder)> askFolder;
        /** "Cut for real on your first run?": true only for Cut for real. `untested` is what nobody tested of the machine, if anything. */
        std::function<bool(QWidget &over, const QString &untested)> askCut;
        /** What to do with files that are there already (I3). */
        std::function<Existing(QWidget &over, const QStringList &names)> askExisting;
        std::function<void(const QString &folder)> openFolder;
    };
    static Work systemWork();

    /** What the dialog is about. */
    struct Subject {
        CamJob job;
        QString project; ///< Its name.
        QString folder;  ///< Where the files go unless the member says otherwise.
        QString way;     ///< How the machine takes its files, such as "one file for each setup".
        PostedFiles before; ///< What was posted last; without a key for nothing.
        /** The job as it is now, with the machines and the simulation. */
        std::function<CamPost::Question()> question;
    };

    /** @param settings keep what the member said of a dry run; they must live longer, as the project */
    PostDialog(Project &project, Settings &settings, Subject subject, Work work = systemWork(), QWidget *parent = nullptr);

    /** Checks the job again. */
    void check() { ask(false); }
    bool isBusy() const { return m_post.isRunning(); }
    const PostReport &report() const { return m_report; }
    const QString &folder() const { return m_folder; }
    void reject() override;

signals:
    /** The member goes to put this right; the dialog is closed. */
    void fixWanted(const PostReason &reason);
    void posted(const PostedFiles &files);
    void sheetWanted();

private:
    QWidget *makeContent();
    QWidget *makeFiles();
    QWidget *makeRun();
    QLayout *makeButtons();
    void showButtons();
    void ask(bool isSaving, const QString &existing = QStringLiteral("ask"));
    void take(const PostReport &report);
    void refresh();
    void askExisting();
    void showReasons();
    void showFiles();
    void showHeading();
    void showRun();
    void announce();
    void setDryRun(bool isOn);
    void changeFolder();
    bool isConfirmed() const;
    QList<PostedFile> left() const;
    void showLeft();

    Settings &m_settings;
    const Subject m_subject;
    const Work m_work;
    QString m_folder;
    PostReport m_report;
    bool m_isDryRun = true;
    bool m_isChosen = false;  ///< The member set the switch, which then stays as it is.
    QString m_agreed;         ///< The machine, by its trialKey, for which Cut for real was clicked.
    bool m_isSaving = false;
    bool m_isOld = false;     ///< The files posted before no longer match.
    PostedFiles m_before;     ///< What was posted before what is shown.
    std::function<QSize()> m_wantedSize;
    bool m_isAnnounced = false;

    QLabel *m_state = nullptr, *m_old = nullptr, *m_stale = nullptr, *m_beside = nullptr, *m_what = nullptr, *m_untested = nullptr, *m_first = nullptr, *m_why = nullptr, *m_headingOf = nullptr, *m_notes = nullptr, *m_folderText = nullptr;
    QWidget *m_reasonPart = nullptr, *m_filePart = nullptr, *m_folderPart = nullptr;
    QVBoxLayout *m_reasons = nullptr;
    QListWidget *m_files = nullptr;
    QPlainTextEdit *m_heading = nullptr;
    QCheckBox *m_dryRun = nullptr, *m_wentWell = nullptr;
    QPushButton *m_change = nullptr, *m_save = nullptr, *m_open = nullptr, *m_sheet = nullptr, *m_close = nullptr;
    CamPost m_post; ///< Last, as it delivers to what is above.
};
