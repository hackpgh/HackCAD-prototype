/**
 * @file
 * What the command search finds, and in which order.
 */
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

/** Something that can be found. */
struct SearchEntry {
    enum Kind { Tool, Library, Setting, Help };
    Kind kind = Tool;
    QString id, name;
    QString line;           ///< What it is, in a few words.
    QStringList otherNames; ///< Searched for, and never shown.
    QString key;            ///< The key that does the same, as people see it.
    QString place;          ///< Where it belongs, when that is not here.
    QString picture;        ///< A name of drawPicture().
    QString reason;         ///< Why it cannot be used now; empty when it can.
    bool isHere = true;     ///< Whether the project has it; what others have comes after it.
};

/**
 * The entries that have all words of a text, the best first: those that are called so, then those of which the name begins with
 * it, then the others. Among equals those that can be used now come first, and then those that the project has. Entries of one
 * kind stay together; the kind with the best entry is the first.
 */
QList<SearchEntry> search(const QList<SearchEntry> &entries, const QString &text);
