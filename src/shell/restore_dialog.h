/**
 * @file
 * What the app asks at the first start after a crash.
 */
#pragma once

#include "project.h"

#include <QDialog>

class QLabel;
class QPushButton;

/** The dialog "Restore your work", DLG-SHELL-02, for one project. */
class RestoreDialog : public QDialog {
    Q_OBJECT
public:
    /** What became of the project that was left behind. */
    enum class Answer {
        Later,     ///< Its data is kept, and the question comes again at the next start.
        Opened,    ///< It is open, restored or as it was last saved.
        Discarded, ///< It was never saved, and its data is gone.
    };

    /** Asks about a project, which would be opened in the place of `project`. */
    RestoreDialog(Project &project, Project::Recoverable found, QWidget *parent = nullptr);

    /** The answer, once the dialog is closed. */
    Answer answer() const { return m_answer; }

private:
    void restore();
    void openSaved();
    void showResult(const QString &text);
    QString name() const;

    Project &m_project;
    Project::Recoverable m_found;
    Answer m_answer = Answer::Later;
    QLabel *m_text, *m_details;
    QPushButton *m_restore, *m_saved, *m_later;
};

/**
 * Asks about the projects that a crash left behind, the last one changed first, until one is open or the member wants to
 * decide later. Call it before any project can be opened.
 */
void offerRecovery(Project &project, QWidget *parent);
