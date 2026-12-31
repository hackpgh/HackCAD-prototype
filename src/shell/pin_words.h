/**
 * @file
 * The words and the colours that the wiring list, the pin map and the boards share (SCR-ELEC-01, SCR-ELEC-06, SCR-ELEC-07).
 */
#pragma once

#include <QJsonArray>
#include <QString>

class Project;
class QColor;

namespace pin_words {

/** What a pin can do, as a row of the pin map says it: "digital, analog, I²C" (SCR-ELEC-07 E1). */
QString abilitiesText(const QJsonArray &can);

/** The colour of a wire by the name that the core gives it (R-ELEC-006 C5); grey for one it does not know. */
QColor wireColour(const QString &name);

/** What a wire of a colour is called in a list: "Red wire"; "Wire" for a colour it does not know. */
QString wireName(const QString &colour);

/** The length of a wire for somebody who cuts it, in the system of the project: "750 mm", "2.90 m", "14.5 in". */
QString lengthText(const Project &project, double length);

} // namespace pin_words
