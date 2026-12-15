/**
 * @file
 * What the window shows while no project is open.
 */
#pragma once

#include "project.h"
#include "project_types.h"
#include "settings.h"
#include "steady_scroll_area.h"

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
class TypeCard;

/** The start screen, SCR-SHELL-01. It asks what to make and lists the last projects; others create and open them. */
class StartScreen : public SteadyScrollArea {
    Q_OBJECT
public:
    /** A start screen for the types and the last projects, which must both live longer. */
    StartScreen(ProjectTypes &types, Settings &settings, QWidget *parent = nullptr);

    /** What was chosen. Its type is empty when none was. */
    Project::Start choice() const;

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

protected:
    void resizeEvent(QResizeEvent *event) override;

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
    void showRecent();
    void showSamples();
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
};

/** When something was, as short as it can be said: "Today 14:05", "Yesterday", "12 Dec", or with the year when it was another one. */
QString whenItWas(const QDateTime &time, const QDateTime &now);
/** A folder without what is the same for all of a member's files: "Documents/HackCAD" for one below `home`. */
QString folderName(const QString &folder, const QString &home);
