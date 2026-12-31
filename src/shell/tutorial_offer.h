/**
 * @file
 * The built-in tutorials as the start screen and the Help menu offer them (R-APP-022).
 */
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

class Project;

/** One tutorial; its words are in the member's language. */
struct TutorialOffer {
    QString id;
    QString type;     ///< The built-in project type that it is for.
    QStringList toolSets; ///< Those that its project has besides the ones of the type.
    QString name;     ///< Such as "Phone stand".
    QString make;     ///< Such as "Make a phone stand".
    QString finished; ///< Such as "You made a phone stand".
    QString picture;  ///< As drawPicture() knows it.
    int minutes = 0;
    int steps = 0;
};

/** All tutorials of the core. No project has to be open. */
QList<TutorialOffer> tutorialOffers(const Project &project);
