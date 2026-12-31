/**
 * @file
 * What the window shows while no project is open.
 */
#pragma once

#include "project.h"
#include "project_types.h"
#include "settings.h"
#include "start_recent.h"
#include "steady_scroll_area.h"
#include "tutorial_offer.h"

#include <QList>
#include <QString>

class QButtonGroup;
class QBoxLayout;
class QGridLayout;
class QGroupBox;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QRadioButton;
class QVBoxLayout;
class SampleGallery;
class Picture;
class TypeCard;

/** The start screen, SCR-SHELL-01. It asks what to make and lists the last projects; others create and open them. */
class StartScreen : public SteadyScrollArea {
    Q_OBJECT
public:
    /** A start screen for the types and the last projects, which must both live longer. */
    StartScreen(ProjectTypes &types, Settings &settings, QWidget *parent = nullptr);

    /** What was chosen. Its type is empty when none was. */
    Project::Start choice() const;
    /** What is known of the files of the last projects. */
    RecentLooks &recentLooks() { return m_looks; }
    /** The samples (E9). */
    SampleGallery &gallery() const { return *m_gallery; }
    /** The tutorials, of which the card shows the one of the chosen type (E10). */
    void setTutorials(const QList<TutorialOffer> &tutorials);
    /** Whether the files of the last projects or the samples are still being read. */
    bool isReading() const;

public slots:
    /** Begins again with no type chosen and no name, as after a project was closed. */
    void reset();
    /** Says above the last projects why one of them could not be opened; empty to say nothing. */
    void showProblem(const QString &message);

signals:
    /** The member wants this project. */
    void createWanted(const Project::Start &start);
    /** The member wants to choose a file. */
    void openWanted();
    /** The member chose one of the last projects. */
    void recentWanted(const QString &path);
    /** The member wants a new project from a template, with what was chosen. */
    void templateWanted(const Project::Start &start, const QString &id);
    /** The member wants to find the file of a project that was moved. */
    void locateWanted(const QString &path);
    /** The member wants a tutorial, from its beginning when `fresh`, else from where it was left. */
    void tutorialWanted(const QString &id, bool fresh);
    /** The member wants a new project from a sample: a file, or the starter of a built-in one. */
    void sampleWanted(const QString &file, const QString &starter, const QString &title, const QString &type);

protected:
    bool event(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    QWidget *makeTypes();
    QLayout *makeChoices();
    QLayout *makeRecent();
    QLayout *makeTemplates();
    QLayout *makeTutorial();
    void arrange();
    void showTypes();
    void showType();
    void showToolSets();
    void showTemplates();
    void showTutorial();
    void showRecent();
    void showRows();
    void checkName();
    void create();

    ProjectTypes &m_types;
    Settings &m_settings;
    QString m_type;
    QStringList m_toolSets;
    bool m_unitsChosen = false;
    QList<TypeCard *> m_cards;
    QGridLayout *m_cardGrid;
    QBoxLayout *m_choiceRow, *m_columns; ///< Below each other when the letters are large for the window.
    QHBoxLayout *m_setRow, *m_templateRow;
    QVBoxLayout *m_recentList;
    QLineEdit *m_name;
    QLabel *m_nameProblem, *m_openProblem;
    QRadioButton *m_millimetres, *m_inches;
    QPushButton *m_create;
    QList<TutorialOffer> m_tutorials;
    QString m_tutorial; ///< The one on the card.
    Picture *m_tutorialPicture;
    QLabel *m_tutorialText;
    QPushButton *m_tutorialStart, *m_tutorialAgain;
    SampleGallery *m_gallery;
    RecentLooks m_looks;
};

/** When something was, as short as it can be said: "Today 14:05", "Yesterday", "12 Dec", or with the year when it was another one. */
QString whenItWas(const QDateTime &time, const QDateTime &now);
/** A folder without what is the same for all of a member's files: "Documents/HackCAD" for one below `home`. */
QString folderName(const QString &folder, const QString &home);
