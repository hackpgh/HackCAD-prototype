/**
 * @file
 * Where a tutorial is started and gone on with: the card of the start screen and Help ▸ Tutorials (FL-HELP-02 N1, SCR-HELP-04 I1, S4).
 */
#pragma once

#include "tutorial_offer.h"

#include <QList>
#include <QObject>

class Project;
class ProjectFiles;
class QMenu;
class Settings;
class StartScreen;
class TutorialMode;
class WorkspaceModes;

/** Opens the project of a tutorial, always a new one or the one it was left in, and hands it to the TutorialMode of the window. */
class TutorialStart : public QObject {
    Q_OBJECT
public:
    TutorialStart(Project &project, Settings &settings, ProjectFiles &files, StartScreen &start, WorkspaceModes &modes, QMenu &help,
                  QObject *parent);

    /** Goes on with the tutorial when it was left part-way, unless `fresh`; else begins it. Asks first about a project with changes. */
    void open(const QString &id, bool fresh = false);

private:
    void show();

    Project &m_project;
    Settings &m_settings;
    ProjectFiles &m_files;
    StartScreen &m_start;
    TutorialMode &m_mode;
    QList<TutorialOffer> m_offers;
    QMenu *m_menu;
};
