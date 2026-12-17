/**
 * @file
 * The library rail of the left side (SCR-SHELL-02.E6).
 */
#pragma once

#include <QListWidget>

class Project;
class ProjectTypes;

/** Lists the shelves of the project type, or of the chosen tool set. Nothing is on a shelf yet, so none can be chosen. */
class LibraryRail : public QListWidget {
    Q_OBJECT
public:
    /** Everything given must live longer. */
    LibraryRail(const Project &project, const ProjectTypes &types, QWidget *parent = nullptr);

    /** Lists the shelves of this tool set, or of the type of the project when it is none. */
    void showShelves(const QString &toolSet);

private:
    const Project &m_project;
    const ProjectTypes &m_types;
};
