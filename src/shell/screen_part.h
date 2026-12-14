/**
 * @file
 * The names that tie the app's controls to the clauses of the design.
 */
#pragma once

#include <QString>
#include <QWidget>

/**
 * Marks the control, or the container, that a clause of a screen describes: "SCR-SHELL-02.E13" becomes its object name,
 * by which the tests find it (R-APP-915 C3). Screen readers say the other name, which is translated.
 */
inline void nameScreenPart(QWidget &part, QLatin1StringView clause, const QString &spokenName) {
    part.setObjectName(clause);
    part.setAccessibleName(spokenName);
}
