/**
 * @file
 * What the app says about its tools, apart from their names.
 */
#pragma once

#include "tool_register.h"

#include <QKeySequence>
#include <QString>
#include <QStringList>

/** Words, the key and the picture of a tool. */
struct ToolWords {
    QString line;            ///< What it does, in a few words.
    QStringList otherNames;  ///< What people also call it, in other programs or crafts.
    QKeySequence key;        ///< The key that starts it; none for most.
    QString picture;         ///< A name of drawPicture(); empty when the design has none.
    ToolRegister::Uses uses; ///< What it can work on, and Nothing when it can start without a selection.
    ToolRegister::Uses asks; ///< What it asks for when it starts without a selection; none when it needs nothing.
    QString onFlatFaces;     ///< What it is called while only flat faces are selected; empty when it keeps its name.
};

/** The words of a tool; an unknown one has none, and can start without a selection or with a body. */
ToolWords wordsOf(const QString &tool);
