/**
 * @file
 * What the app says about its tools, apart from their names.
 */
#pragma once

#include "tool_register.h"

#include <QKeySequence>
#include <QString>
#include <QList>
#include <QStringList>

#include <utility>

/** Words, the key and the picture of a tool. */
struct ToolWords {
    QString line;            ///< What it does, in a sentence; the command search shows it.
    QString brief;           ///< What it does in three to five words, on its card in the toolbar (R-TYPE-012 C4).
    QStringList otherNames;  ///< What people also call it, in other programs or crafts.
    QKeySequence key;        ///< The key that starts it; none for most.
    QString picture;         ///< A name of drawPicture(); empty when the design has none.
    ToolRegister::Uses uses; ///< What it can work on, and Nothing when it can start without a selection.
    ToolRegister::Uses asks; ///< What it asks for when it starts without a selection; none when it needs nothing.
    QString onFlatFaces;     ///< What it is called while only flat faces are selected; empty when it keeps its name.
};

/** The words of a tool; an unknown one has none, and can start without a selection or with a body. */
ToolWords wordsOf(const QString &tool);

/**
 * What is missing from the words of these tools, by id, for the toolbar (R-TYPE-012 C4): a picture, and a description of three to
 * five words. One line for each mistake, such as "hole: no picture"; empty when they are complete.
 */
QStringList wordProblems(const QList<std::pair<QString, ToolWords>> &tools);

/** The ids of every tool that has words, in their order in the source. */
QStringList toolsWithWords();

/**
 * The keys that start more than one of these tools (R-APP-025 C4): one line for each, the key and then the tools by id, such as
 * "F: edges, chamfer"; empty when every key starts one tool.
 */
QStringList keyClashes(const QList<std::pair<QString, ToolWords>> &tools);
