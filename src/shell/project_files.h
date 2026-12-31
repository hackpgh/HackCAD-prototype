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
    /**
     * The file to propose for something of a project, such as `Shelf - Side.dxf`, without what a file name cannot have.
     * @param last the folder that was used last, taken if it is still there
     * @param part what of the project it is; empty for all of it
     * @param ending of the file, without its point
     */
    static QString suggestedPath(const Project &project, const Settings &settings, const QString &last, const QString &part, const QString &ending);
    /** The path that was chosen, with this ending when it has none; empty stays empty. */
    static QString withEnding(const QString &path, const QString &ending);
    /** Makes a new project, from a template or a built-in sample when `starter` names one (R-APP-015 C4). */
    bool create(const Project::Start &start, const QString &starter = {});
    /** Opens a file. */
    bool open(const QString &path);
    /** Opens a sample as a new project without a file, which the list of the last projects does not get (R-LIB-011 C5). */
    bool openSample(const QString &path, const QString &name);
    /** Saves a project that has no file yet beside the last one, under its name or the first free one like it: "Shelf 2". */
    bool saveNew();
    /** Asks where a project of the list went, corrects the list and opens it (R-APP-015 C2). */
    bool locate(const QString &missing);
    /** Says when the project has a type that this computer lacks, once the types are read. */
    void noticeType();

signals:
    /** A file was not opened, and this is why. Empty when the next try begins. */
    void openingFailed(const QString &message);
    /** The project was saved to this file. */
    void saved(const QString &path);

private:
    enum class Answer { First, Second, Cancel };
    Answer ask(const char *name, const QString &text, const QString &more, const QString &first, const QString &second = {});
    bool saveTo(const QString &path);

    Project &m_project;
    Settings &m_settings;
    const ProjectTypes &m_types;
    QWidget &m_window;
    bool m_asking = false, m_typeToNotice = false;
};
