/**
 * @file
 * The fonts for text on a part and in a sketch: the built-in one and those of this computer, and the outlines of their characters
 * (R-SKT-042 C1, C2, C8, C9).
 */
#pragma once

#include <QFont>
#include <QJsonArray>
#include <QString>
#include <QStringList>

#include <optional>

class QComboBox;

namespace font_letters {

/** The name of the font that comes with HackCAD and looks the same on every computer: "Inter Bold". */
QString builtIn();
/** The fonts to choose from: the built-in one first, then those of this computer by name, each with its bold where it has one. */
QStringList all();
/** Whether text can be written in this font here: the built-in one, or one of this computer. */
bool isInstalled(const QString &font);
/** A font to show words in; that of the window for one that is not here. */
QFont fontOf(const QString &font);
/**
 * The characters of the words with their outlines, for `letters` of the commands that write text; nothing for the built-in font, which
 * the core has itself, and for a font that is not here. One the font does not have is left out: the core takes it from the built-in font.
 */
std::optional<QJsonArray> lettersOf(const QString &font, const QString &words);

/** Fills a list with all(), each in itself, and keeps what was chosen. Fonts that come or go later are there the next time. */
void fill(QComboBox &list);
/** Chooses a font in a list; one that is not here is added at the end, so that it is named. */
void choose(QComboBox &list, const QString &font);

} // namespace font_letters
