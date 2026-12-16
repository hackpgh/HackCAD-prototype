/**
 * @file
 * A small dialog with one value.
 */
#pragma once

#include "parameters.h"

#include <QRect>
#include <QString>

#include <functional>
#include <optional>

class Project;
class QDialog;
class QWidget;
class ValueField;

/** A value that somebody wants to change where there is no field for it. */
struct ValueToChange {
    QString title; ///< What it is, such as "Width" or "wall".
    QString note;  ///< A line that says what changes with it; may be empty.
    QString formula, kind;
    QString owner, field; ///< As for ValueField::setOwner().
    /** Puts a formula to use, with the parameters that have to be made for it; gives the reason when it cannot. */
    std::function<QString(const QString &formula, const QList<NewParameter> &create)> apply;
};

/**
 * Shows a value in a ValueField, and changes it when somebody presses Enter or OK. The dialog stays and says why when the value
 * cannot be used; Esc leaves all as it was.
 * @param parent the dialog belongs to its window
 * @param place where the value is on the screen: the dialog stands under it
 */
void askForValue(Project &project, const ValueToChange &value, QWidget &parent, const QRect &place);

/** The parameter with this ID as a value to change; nothing when it is gone. */
std::optional<ValueToChange> parameterToChange(Project &project, const QString &id);
/** The same for a parameter that a formula of `owner` uses under this name: all its uses change. */
void changeParameter(Project &project, const QString &name, const QString &owner, QWidget &beside);
/** The same for the parameter with this ID. */
void changeParameter(Project &project, const QString &id, QWidget &parent, const QRect &place);

/** Makes Esc in a field close the dialog that it is in, unless names are offered, so that nobody has to press it twice. */
void closeOnEscape(QDialog &dialog, ValueField &field);
