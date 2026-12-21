/**
 * @file
 * Opening, saving and closing projects, with the questions that keep work from getting lost.
 */
#pragma once

#include "project.h"
#include "project_types.h"
#include "settings.h"

#include <QObject>
#include <QString>

#include <functional>

/**
 * Everything that puts another project in the place of the open one, or closes it, goes through here: unsaved work is
 * asked about first, and the open project stays until the other one is there. The core deletes the recovery data of
 * a project only when it was saved or closed, so it lasts through every refusal, failure and Cancel.
 */
class ProjectFiles : public QObject {
    Q_OBJECT
public:
    /** Works for a window, over which the questions appear. Everything given must live longer. */
    ProjectFiles(Project &project, Settings &settings, const ProjectTypes &types, QWidget &window);

    /** Asks for the file to save to, starting with a suggestion; an empty answer is Cancel. Tests put their own answer here. */
    std::function<QString(const QString &suggested)> askWhereToSave;
    /** Asks for the file to open, starting in a folder; an empty answer is Cancel. */
    std::function<QString(const QString &folder)> askWhatToOpen;

    /**
     * Asks whether to save unsaved work, and does so. True when the project may go: it was saved, had no changes, or the
     * member does not want them.
     */
    bool mayClose();

public slots:
    /** Saves the project, and asks where when it has no file or that cannot be written. False when it was not saved. */
    bool save();
    /** Saves the project to a file that the member chooses. */
    bool saveAs();
    /** Asks for a file and opens it. */
    bool chooseAndOpen();
    /** Closes the project, after which the start screen shows. */
    bool close();

public:
    /** Where files that belong to a project go unless the member says otherwise: beside it, else where the last project was. */
    static QString folderOf(const Project &project, const Settings &settings);
    /** Makes a new project. */
    bool create(const Project::Start &start);
    /** Opens a file. */
    bool open(const QString &path);
    /** Says when the project has a type that this computer lacks, once the types are read. */
    void noticeType();

signals:
    /** A file was not opened, and this is why. Empty when the next try begins. */
    void openingFailed(const QString &message);

private:
    enum class Answer { First, Second, Cancel };
    Answer ask(const char *name, const QString &text, const QString &more, const QString &first, const QString &second = {});

    Project &m_project;
    Settings &m_settings;
    const ProjectTypes &m_types;
    QWidget &m_window;
    bool m_asking = false, m_typeToNotice = false;
};
