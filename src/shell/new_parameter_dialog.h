/**
 * @file
 * The small questions about new parameters.
 */
#pragma once

#include "parameters.h"

#include <QDialog>
#include <QRect>

#include <memory>
#include <optional>

class Project;
class QWidget;

/** The names that nobody has made yet in a formula that somebody typed. */
struct NewNames {
    QList<NewParameter> names;   ///< As kindsOfUnknown() gives them.
    QString formula, kind, owner; ///< The formula, and what its field takes, as for readFormula().
    QString former;              ///< The value that the field had, to begin with; empty for none.
};

/**
 * Asks "‹name› is new. Value?" for each name, under a field, DLG-PARAM-01.
 * @param beside the question stands under it
 * @return the parameters with their values; nothing when somebody cancelled, and then nothing is made
 */
std::optional<QList<NewParameter>> askForNames(Project &project, const NewNames &asked, QWidget &beside);

/** The dialog of askForNames(), not shown yet, for the tests that look at all screens. */
std::unique_ptr<QDialog> namesDialog(Project &project, const NewNames &asked, QWidget &beside);

/** A size that somebody wants to make a parameter of. */
struct SizeToName {
    QString label; ///< What people call it, such as "corner radius"; the name is made from it.
    QString formula;
    QString shown; ///< The size as the question shows it: atRest().
    QString kind;
    qsizetype count = 1; ///< How many sizes will use it.
};

/** The answer of askForName(). */
struct GivenName {
    QString name;
    bool isThere = false; ///< Use the parameter that has this name already.
};

/**
 * Asks for the name of a parameter that is made of a size, DLG-PARAM-01.E3.
 * @param beside the question stands under it
 * @return nothing when somebody cancelled
 */
std::optional<GivenName> askForName(Project &project, const SizeToName &size, QWidget &beside);
/** The same for a size that has no field: the question belongs to the window of `parent` and stands under a place on the screen. */
std::optional<GivenName> askForName(Project &project, const SizeToName &size, QWidget &parent, const QRect &place);
/** The dialog of askForName(), not shown yet, for the tests that look at all screens. */
std::unique_ptr<QDialog> nameDialog(Project &project, const SizeToName &size, QWidget &parent);
