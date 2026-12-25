/**
 * @file
 * Publish as sample project (DLG-LIB-02, R-LIB-011 C1 to C3): the open project goes to the space's gallery or the member's own,
 * with a title, a description, what it includes and a picture; the project itself does not change.
 */
#pragma once

#include "latest_job.h"

#include <QDialog>
#include <QImage>
#include <QJsonObject>
#include <QString>

#include <functional>

class Project;
class ProjectFiles;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class Settings;

/**
 * Title and description, filled from the project (E1); the gallery (E2); what goes along, of what the project has (E3); the picture
 * from the 3D view (E4); and Publish (E5). A project with unsaved changes is saved first (S1); linked files are copied in (S2).
 */
class SamplePublishDialog : public QDialog {
    Q_OBJECT
public:
    /**
     * For the open project, which with the files and the settings must live longer. `spaceReached` says whether the space's gallery
     * can be chosen; `picture` gives a picture of the 3D view, a null one when it can't.
     */
    SamplePublishDialog(Project &project, ProjectFiles &files, const Settings &settings, bool spaceReached,
                        std::function<QImage()> picture, QWidget *parent = nullptr);

    /** Whether the sample is still being written; that goes on when the dialog is closed. */
    bool isPublishing() const { return m_publishing.isRunning(); }

signals:
    /** The project was published: `shown`, or `waiting` for the admin's approval. */
    void published(const QString &state);

private:
    /** What is published: the saved project, where to and with what, and its picture. */
    struct Publishing {
        QString file;
        QJsonObject what;
        QImage picture;
    };
    /** `shown` or `waiting`, or else the reason why it was refused. */
    struct Outcome {
        QString state, reason;
    };

    static Outcome write(const Publishing &publishing);
    void showState();
    void publish();
    void finish(const Outcome &outcome);
    QImage pictureOf() const;

    Project &m_project;
    ProjectFiles &m_files;
    const Settings &m_settings;
    std::function<QImage()> m_picture;
    QLineEdit *m_title;
    QPlainTextEdit *m_description;
    QComboBox *m_gallery;
    QCheckBox *m_plates = nullptr, *m_pinMap = nullptr;
    QLabel *m_preview, *m_problem;
    QWidget *m_saveFirst;
    QPushButton *m_cancel, *m_publish;
    LatestJob<Publishing, Outcome> m_publishing; // last, so that it ends first
};
